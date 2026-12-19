#include "XWe/Animation/XWeActiveRagdoll.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace XWe::Animation { namespace {
Vec3 Add(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}Vec3 Sub(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}Vec3 Mul(Vec3 a,float s){return {a.x*s,a.y*s,a.z*s};}
float Dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}float Len(Vec3 a){return std::sqrt(Dot(a,a));}
Vec3 ClampLen(Vec3 v,float m){float l=Len(v);return l>m&&l>1e-6f?Mul(v,m/l):v;}float Clamp(float v,float a,float b){return std::max(a,std::min(v,b));}
std::size_t Ix(BodyId id){auto i=static_cast<std::size_t>(id);if(i>=static_cast<std::size_t>(BodyId::Count))throw std::out_of_range("BodyId");return i;}
}
XWeActiveRagdoll::XWeActiveRagdoll(){Reset();}
void XWeActiveRagdoll::Configure(const ActiveRagdollConfig&c){config_=c;}
void XWeActiveRagdoll::Reset(){jointCount_=0;for(auto&b:bodies_)b={};for(auto&d:drives_)d={};for(auto&f:force_)f={};for(auto&t:torque_)t={};reflex_.Reset();
 // Default humanoid proportions, with pelvis at origin and feet near ground.
 const Vec3 p[]={ {0,0.95f,0},{0,1.28f,0},{0,1.62f,0},{-0.22f,1.32f,0},{-0.42f,1.12f,0},{0.22f,1.32f,0},{0.42f,1.12f,0},{-0.12f,0.68f,0},{-0.12f,0.30f,0},{-0.12f,0.10f,0.08f},{0.12f,0.68f,0},{0.12f,0.30f,0},{0.12f,0.10f,0.08f}};
 const float m[]={10,18,5,3,2,3,2,7,4,2,7,4,2};for(std::size_t i=0;i<bodies_.size();++i){bodies_[i].position=p[i];bodies_[i].mass=m[i];bodies_[i].halfExtents=(i==0?Vec3{0.18f,0.12f,0.13f}:Vec3{0.10f,0.16f,0.10f});}
 auto link=[&](BodyId a,BodyId b,float k,float d,float f){RagdollJoint j;j.parent=a;j.child=b;j.restOffset=Sub(bodies_[Ix(b)].position,bodies_[Ix(a)].position);j.stiffness=k;j.damping=d;j.maxForce=f;Connect(j);};
 link(BodyId::Pelvis,BodyId::Torso,1200,65,3000);link(BodyId::Torso,BodyId::Head,550,25,900);link(BodyId::Torso,BodyId::UpperArmL,700,32,1300);link(BodyId::UpperArmL,BodyId::ForearmL,420,22,850);link(BodyId::Torso,BodyId::UpperArmR,700,32,1300);link(BodyId::UpperArmR,BodyId::ForearmR,420,22,850);link(BodyId::Pelvis,BodyId::ThighL,1100,55,2600);link(BodyId::ThighL,BodyId::ShinL,800,38,2200);link(BodyId::ShinL,BodyId::FootL,500,24,900);link(BodyId::Pelvis,BodyId::ThighR,1100,55,2600);link(BodyId::ThighR,BodyId::ShinR,800,38,2200);link(BodyId::ShinR,BodyId::FootR,500,24,900);
}
RagdollBody&XWeActiveRagdoll::Body(BodyId id){return bodies_[Ix(id)];}const RagdollBody&XWeActiveRagdoll::Body(BodyId id)const{return bodies_[Ix(id)];}
bool XWeActiveRagdoll::Connect(const RagdollJoint&j){if(jointCount_>=joints_.size()||Ix(j.parent)==Ix(j.child))return false;joints_[jointCount_++]=j;return true;}
void XWeActiveRagdoll::SetJointTarget(BodyId id,Vec3 e,float k,float d,float l){auto&i=drives_[Ix(id)];i.target=e;i.stiffness=std::max(0.0f,k);i.damping=std::max(0.0f,d);i.limit=std::max(0.0f,l);}
void XWeActiveRagdoll::ApplyImpulse(BodyId id,Vec3 impulse,Vec3 point){auto&b=bodies_[Ix(id)];if(!b.enabled)return;b.velocity=Add(b.velocity,Mul(impulse,1.0f/std::max(0.1f,b.mass)));Vec3 r=Sub(point,b.position);Vec3 h=b.halfExtents; Vec3 angularImpulse{r.y*impulse.z-r.z*impulse.y,r.z*impulse.x-r.x*impulse.z,r.x*impulse.y-r.y*impulse.x}; Vec3 inertia{std::max(0.02f,b.mass*(h.y*h.y+h.z*h.z)/3.0f),std::max(0.02f,b.mass*(h.x*h.x+h.z*h.z)/3.0f),std::max(0.02f,b.mass*(h.x*h.x+h.y*h.y)/3.0f)}; b.angularVelocity=Add(b.angularVelocity,Vec3{angularImpulse.x/inertia.x,angularImpulse.y/inertia.y,angularImpulse.z/inertia.z});Impact hit;hit.impulse=impulse;switch(id){
 case BodyId::Head: hit.affected=JointId::Head; break;
 case BodyId::UpperArmL: hit.affected=JointId::LeftShoulder; break;
 case BodyId::ForearmL: hit.affected=JointId::LeftElbow; break;
 case BodyId::UpperArmR: hit.affected=JointId::RightShoulder; break;
 case BodyId::ForearmR: hit.affected=JointId::RightElbow; break;
 case BodyId::ThighL: hit.affected=JointId::LeftHip; break;
 case BodyId::ShinL: hit.affected=JointId::LeftKnee; break;
 case BodyId::FootL: hit.affected=JointId::LeftAnkle; break;
 case BodyId::ThighR: hit.affected=JointId::RightHip; break;
 case BodyId::ShinR: hit.affected=JointId::RightKnee; break;
 case BodyId::FootR: hit.affected=JointId::RightAnkle; break;
 case BodyId::Pelvis: hit.affected=JointId::Pelvis; break;
 default: hit.affected=JointId::Chest; break;
 }reflex_.ApplyImpact(hit);}
void XWeActiveRagdoll::ApplyTorque(BodyId id,Vec3 t){auto i=Ix(id);torque_[i]=Add(torque_[i],t);}
void XWeActiveRagdoll::SetMode(EuphoriaMode m){reflex_.SetMode(m);}
void XWeActiveRagdoll::Step(float dt){dt=Clamp(dt,0.0f,1.0f/30.0f);if(dt<=0)return;for(auto&f:force_)f={};
 // Muscle-like PD drives are torque limited per body.
 for(std::size_t i=0;i<bodies_.size();++i){auto&b=bodies_[i];if(!b.enabled)continue;auto&d=drives_[i];Vec3 t=Add(Mul(Sub(d.target,b.rotation),d.stiffness),Mul(b.angularVelocity,-d.damping));const float blend = reflex_.Output().mode==EuphoriaMode::Limp ? 0.0f : reflex_.Output().poseBlend; torque_[i]=Add(torque_[i],Mul(ClampLen(t,d.limit),blend));}
 // Soft articulated constraints: damped spring forces maintain joint rest offsets.
 for(std::uint32_t n=0;n<jointCount_;++n){const auto&j=joints_[n];auto&p=bodies_[Ix(j.parent)];auto&c=bodies_[Ix(j.child)];if(!p.enabled||!c.enabled)continue;Vec3 error=Sub(Sub(c.position,p.position),j.restOffset);Vec3 rel=Sub(c.velocity,p.velocity);Vec3 f=ClampLen(Add(Mul(error,-j.stiffness),Mul(rel,-j.damping)),j.maxForce);force_[Ix(j.child)]=Add(force_[Ix(j.child)],f);force_[Ix(j.parent)]=Sub(force_[Ix(j.parent)],f);}
 for(std::size_t i=0;i<bodies_.size();++i){auto&b=bodies_[i];if(!b.enabled)continue;float inv=1.0f/std::max(0.1f,b.mass);b.velocity=Add(b.velocity,Mul(Add(config_.gravity,Mul(force_[i],inv)),dt));b.velocity=ClampLen(b.velocity,config_.maxLinearSpeed);b.position=Add(b.position,Mul(b.velocity,dt));
 // Approximate diagonal inertia from box dimensions, then integrate angular acceleration.
 Vec3 h=b.halfExtents;Vec3 inertia{std::max(0.02f,b.mass*(h.y*h.y+h.z*h.z)/3.0f),std::max(0.02f,b.mass*(h.x*h.x+h.z*h.z)/3.0f),std::max(0.02f,b.mass*(h.x*h.x+h.y*h.y)/3.0f)};
 b.angularVelocity=Add(b.angularVelocity,Mul(Vec3{torque_[i].x/inertia.x,torque_[i].y/inertia.y,torque_[i].z/inertia.z},dt));b.angularVelocity=ClampLen(b.angularVelocity,config_.maxAngularSpeed);b.rotation=Add(b.rotation,Mul(b.angularVelocity,dt));
 b.grounded=false;if(config_.groundCollision&&b.position.y-h.y<config_.groundHeight){b.position.y=config_.groundHeight+h.y;if(b.velocity.y<0)b.velocity.y=-b.velocity.y*config_.restitution;b.velocity.x*=1.0f-config_.friction*dt;b.velocity.z*=1.0f-config_.friction*dt;b.grounded=true;}
 }
 for(auto&t:torque_)t={};
 CharacterState cs;cs.mass=0;cs.position=CenterOfMass();cs.centerOfMass=cs.position;cs.velocity={};cs.grounded=false;for(auto&b:bodies_)if(b.enabled){cs.mass+=b.mass;cs.velocity=Add(cs.velocity,Mul(b.velocity,b.mass));cs.grounded=cs.grounded||b.grounded;}if(cs.mass>0)cs.velocity=Mul(cs.velocity,1.0f/cs.mass);cs.balance=1.0f;reflex_.SetCharacterState(cs);reflex_.Update(dt);
}
EuphoriaMode XWeActiveRagdoll::Mode()const noexcept{return reflex_.Output().mode;}
Vec3 XWeActiveRagdoll::CenterOfMass()const noexcept{Vec3 c{};float m=0;for(const auto&b:bodies_)if(b.enabled){c=Add(c,Mul(b.position,b.mass));m+=b.mass;}return m>0?Mul(c,1.0f/m):c;}
float XWeActiveRagdoll::TotalKineticEnergy()const noexcept{float e=0;for(const auto&b:bodies_)if(b.enabled)e+=0.5f*b.mass*Dot(b.velocity,b.velocity);return e;}
const XWeEuphoriaController&XWeActiveRagdoll::ReflexController()const noexcept{return reflex_;}
}

