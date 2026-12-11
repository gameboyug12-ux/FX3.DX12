#include "XWe/Animation/XWeHumanBiomechanics.hpp"
#include <algorithm>
#include <stdexcept>
namespace XWe::Animation { namespace {
constexpr std::size_t B(HumanBone v){return static_cast<std::size_t>(v);} constexpr std::size_t J(HumanJoint v){return static_cast<std::size_t>(v);} constexpr std::size_t M(MuscleGroup v){return static_cast<std::size_t>(v);} constexpr std::size_t T(TissueKind v){return static_cast<std::size_t>(v);}
float C(float v,float lo,float hi){return std::max(lo,std::min(v,hi));} Vec3 A(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};} Vec3 S(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};} Vec3 K(Vec3 a,float k){return {a.x*k,a.y*k,a.z*k};}
}
XWeHumanBiomechanics::XWeHumanBiomechanics(){Reset();}
void XWeHumanBiomechanics::Reset(){
 for(auto&b:bones_)b={};for(auto&j:joints_)j={};for(auto&m:muscles_)m={};for(auto&row:tissues_)for(auto&t:row)t={};targets_.fill({});for(auto&binding:physicsBindings_)binding={};for(auto&n:neural_)n={};for(auto&path:nervePaths_)path={};
 // Anatomical joint map: limits are radians; positive/negative are simplified local Euler bounds.
 auto joint=[&](HumanJoint id,HumanBone p,HumanBone c,Vec3 lo,Vec3 hi,float k,float d,float br){auto&j=joints_[J(id)];j.parent=p;j.child=c;j.minEuler=lo;j.maxEuler=hi;j.stiffness=k;j.damping=d;j.breakThreshold=br;j.integrity=1;j.enabled=true;};
 joint(HumanJoint::RootPelvis,HumanBone::Root,HumanBone::Pelvis,{-0.25f,-0.35f,-0.2f},{0.25f,0.35f,0.2f},1800,90,22000);
 joint(HumanJoint::Lumbar,HumanBone::Pelvis,HumanBone::SpineLower,{-0.35f,-0.25f,-0.2f},{0.35f,0.25f,0.2f},1300,70,16000);
 joint(HumanJoint::Thoracic,HumanBone::SpineLower,HumanBone::SpineUpper,{-0.45f,-0.45f,-0.3f},{0.45f,0.45f,0.3f},1100,60,14000);
 joint(HumanJoint::Cervical,HumanBone::SpineUpper,HumanBone::Neck,{-0.6f,-0.5f,-0.4f},{0.6f,0.5f,0.4f},650,35,4200);
 joint(HumanJoint::Neck,HumanBone::Neck,HumanBone::Head,{-0.65f,-0.75f,-0.5f},{0.65f,0.75f,0.5f},500,28,3000);
 joint(HumanJoint::ShoulderL,HumanBone::SpineUpper,HumanBone::UpperArmL,{-1.8f,-1.4f,-1.5f},{1.8f,1.4f,1.5f},700,35,5200);
 joint(HumanJoint::ElbowL,HumanBone::UpperArmL,HumanBone::ForearmL,{-0.1f,-0.05f,-2.45f},{0.1f,0.05f,0.15f},520,26,2800);
 joint(HumanJoint::WristL,HumanBone::ForearmL,HumanBone::HandL,{-0.65f,-0.55f,-0.5f},{0.65f,0.55f,0.5f},260,14,1100);
 joint(HumanJoint::ShoulderR,HumanBone::SpineUpper,HumanBone::UpperArmR,{-1.8f,-1.4f,-1.5f},{1.8f,1.4f,1.5f},700,35,5200);
 joint(HumanJoint::ElbowR,HumanBone::UpperArmR,HumanBone::ForearmR,{-0.1f,-0.05f,-2.45f},{0.1f,0.05f,0.15f},520,26,2800);
 joint(HumanJoint::WristR,HumanBone::ForearmR,HumanBone::HandR,{-0.65f,-0.55f,-0.5f},{0.65f,0.55f,0.5f},260,14,1100);
 joint(HumanJoint::HipL,HumanBone::Pelvis,HumanBone::ThighL,{-1.2f,-0.65f,-0.8f},{1.2f,0.65f,0.8f},1250,65,12500);
 joint(HumanJoint::KneeL,HumanBone::ThighL,HumanBone::ShinL,{-0.08f,-0.08f,-2.35f},{0.08f,0.08f,0.12f},900,45,8500);
 joint(HumanJoint::AnkleL,HumanBone::ShinL,HumanBone::FootL,{-0.55f,-0.35f,-0.45f},{0.55f,0.35f,0.45f},420,24,2800);
 joint(HumanJoint::HipR,HumanBone::Pelvis,HumanBone::ThighR,{-1.2f,-0.65f,-0.8f},{1.2f,0.65f,0.8f},1250,65,12500);
 joint(HumanJoint::KneeR,HumanBone::ThighR,HumanBone::ShinR,{-0.08f,-0.08f,-2.35f},{0.08f,0.08f,0.12f},900,45,8500);
 joint(HumanJoint::AnkleR,HumanBone::ShinR,HumanBone::FootR,{-0.55f,-0.35f,-0.45f},{0.55f,0.35f,0.45f},420,24,2800);
 auto set=[&](HumanBone id,HumanBone p,Vec3 pos,float len,float mass){auto&b=bones_[B(id)];b.parent=p;b.localPosition=pos;b.length=len;b.mass=mass;};
 set(HumanBone::Root,HumanBone::Root,{0,0,0},0,8);set(HumanBone::Pelvis,HumanBone::Root,{0,0.92f,0},0.22f,10);
 set(HumanBone::SpineLower,HumanBone::Pelvis,{0,0.17f,0},0.18f,5);set(HumanBone::SpineMid,HumanBone::SpineLower,{0,0.18f,0},0.18f,5);set(HumanBone::SpineUpper,HumanBone::SpineMid,{0,0.18f,0},0.19f,6);set(HumanBone::Neck,HumanBone::SpineUpper,{0,0.19f,0},0.10f,1);set(HumanBone::Head,HumanBone::Neck,{0,0.12f,0},0.22f,4);
 set(HumanBone::ClavicleL,HumanBone::SpineUpper,{-0.10f,0.13f,0},0.12f,0.8f);set(HumanBone::UpperArmL,HumanBone::ClavicleL,{-0.13f,0,0},0.29f,2);set(HumanBone::ForearmL,HumanBone::UpperArmL,{-0.29f,0,0},0.26f,1.5f);set(HumanBone::HandL,HumanBone::ForearmL,{-0.25f,0,0},0.10f,0.5f);set(HumanBone::FingerL,HumanBone::HandL,{-0.08f,0,0},0.08f,0.2f);
 set(HumanBone::ClavicleR,HumanBone::SpineUpper,{0.10f,0.13f,0},0.12f,0.8f);set(HumanBone::UpperArmR,HumanBone::ClavicleR,{0.13f,0,0},0.29f,2);set(HumanBone::ForearmR,HumanBone::UpperArmR,{0.29f,0,0},0.26f,1.5f);set(HumanBone::HandR,HumanBone::ForearmR,{0.25f,0,0},0.10f,0.5f);set(HumanBone::FingerR,HumanBone::HandR,{0.08f,0,0},0.08f,0.2f);
 set(HumanBone::HipL,HumanBone::Pelvis,{-0.11f,-0.08f,0},0.10f,1);set(HumanBone::ThighL,HumanBone::HipL,{0,-0.08f,0},0.42f,7);set(HumanBone::PatellaL,HumanBone::ThighL,{0,-0.40f,0.02f},0.06f,0.4f);set(HumanBone::ShinL,HumanBone::PatellaL,{0,-0.03f,0},0.40f,4);set(HumanBone::AnkleL,HumanBone::ShinL,{0,-0.38f,0},0.07f,0.5f);set(HumanBone::FootL,HumanBone::AnkleL,{0,-0.04f,0.08f},0.14f,1);set(HumanBone::ToeL,HumanBone::FootL,{0,-0.02f,0.13f},0.08f,0.2f);
 set(HumanBone::HipR,HumanBone::Pelvis,{0.11f,-0.08f,0},0.10f,1);set(HumanBone::ThighR,HumanBone::HipR,{0,-0.08f,0},0.42f,7);set(HumanBone::PatellaR,HumanBone::ThighR,{0,-0.40f,0.02f},0.06f,0.4f);set(HumanBone::ShinR,HumanBone::PatellaR,{0,-0.03f,0},0.40f,4);set(HumanBone::AnkleR,HumanBone::ShinR,{0,-0.38f,0},0.07f,0.5f);set(HumanBone::FootR,HumanBone::AnkleR,{0,-0.04f,0.08f},0.14f,1);set(HumanBone::ToeR,HumanBone::FootR,{0,-0.02f,0.13f},0.08f,0.2f);
 for(std::size_t i=0;i<tissues_.size();++i){tissues_[i][T(TissueKind::Organ)].critical=(i==B(HumanBone::Pelvis)||i==B(HumanBone::SpineLower)||i==B(HumanBone::SpineMid)||i==B(HumanBone::SpineUpper));tissues_[i][T(TissueKind::Nerve)].critical=(i==B(HumanBone::Neck)||i==B(HumanBone::SpineUpper));}
 vitality_=1;critical_=false;\n // Default peripheral motor/sensory routes from spinal cord to limb segments.\n auto nerve=[&](HumanBone target,HumanBone origin,float cv){auto&p=nervePaths_[B(target)];p.target=target;p.origin=origin;p.conductionVelocity=cv;p.integrity=1;p.motor=true;p.sensory=true;};\n for(auto b:{HumanBone::Head,HumanBone::Neck,HumanBone::SpineUpper,HumanBone::SpineMid,HumanBone::SpineLower,HumanBone::Pelvis})nerve(b,HumanBone::SpineUpper,65);\n for(auto b:{HumanBone::ClavicleL,HumanBone::UpperArmL,HumanBone::ForearmL,HumanBone::HandL,HumanBone::FingerL})nerve(b,HumanBone::SpineUpper,58);\n for(auto b:{HumanBone::ClavicleR,HumanBone::UpperArmR,HumanBone::ForearmR,HumanBone::HandR,HumanBone::FingerR})nerve(b,HumanBone::SpineUpper,58);\n for(auto b:{HumanBone::HipL,HumanBone::ThighL,HumanBone::PatellaL,HumanBone::ShinL,HumanBone::AnkleL,HumanBone::FootL,HumanBone::ToeL,HumanBone::HipR,HumanBone::ThighR,HumanBone::PatellaR,HumanBone::ShinR,HumanBone::AnkleR,HumanBone::FootR,HumanBone::ToeR})nerve(b,HumanBone::SpineLower,52);
}
void XWeHumanBiomechanics::Configure(const HumanSkeletonConfig&c){config_=c;config_.gravity=C(c.gravity,0,50);config_.healingMultiplier=C(c.healingMultiplier,0,20);}
BoneNode&XWeHumanBiomechanics::Bone(HumanBone id){if(B(id)>=bones_.size())throw std::out_of_range("HumanBone");return bones_[B(id)];}const BoneNode&XWeHumanBiomechanics::Bone(HumanBone id)const{if(B(id)>=bones_.size())throw std::out_of_range("HumanBone");return bones_[B(id)];}
JointBiomechanics&XWeHumanBiomechanics::Joint(HumanJoint id){if(J(id)>=joints_.size())throw std::out_of_range("HumanJoint");return joints_[J(id)];}const JointBiomechanics&XWeHumanBiomechanics::Joint(HumanJoint id)const{if(J(id)>=joints_.size())throw std::out_of_range("HumanJoint");return joints_[J(id)];}
MuscleUnit&XWeHumanBiomechanics::Muscle(MuscleGroup id){if(M(id)>=muscles_.size())throw std::out_of_range("MuscleGroup");return muscles_[M(id)];}const MuscleUnit&XWeHumanBiomechanics::Muscle(MuscleGroup id)const{if(M(id)>=muscles_.size())throw std::out_of_range("MuscleGroup");return muscles_[M(id)];}
TissueStatus&XWeHumanBiomechanics::Tissue(HumanBone b,TissueKind t){return tissues_[B(b)][T(t)];}const TissueStatus&XWeHumanBiomechanics::Tissue(HumanBone b,TissueKind t)const{return tissues_[B(b)][T(t)];}
TraumaResult XWeHumanBiomechanics::ApplyTrauma(HumanBone bone,TissueKind kind,float joules,float penetration){auto&t=Tissue(bone,kind);joules=std::max(0.0f,joules);penetration=C(penetration,0,1);const float resistance=(kind==TissueKind::Bone?0.018f:kind==TissueKind::Skin?0.008f:kind==TissueKind::Organ?0.004f:0.012f);const float absorbed=std::min(t.integrity,joules*resistance*(0.35f+penetration*1.65f));t.integrity=C(t.integrity-absorbed,0,1);TraumaResult out;out.absorbed=absorbed;out.remaining=joules*(1-absorbed*0.65f);out.fracture=kind==TissueKind::Bone&&t.integrity<0.42f;out.nerveDamage=kind==TissueKind::Nerve&&t.integrity<0.65f;if(kind==TissueKind::Nerve){auto&n=neural_[B(bone)];n.conduction=t.integrity;n.signal=t.integrity;n.severed=t.integrity<=0.05f;n.blocked=n.severed||t.integrity<0.12f;n.signal=n.blocked?0.0f:t.integrity;auto&path=nervePaths_[B(bone)];path.integrity=t.integrity;}out.criticalInjury=t.critical&&t.integrity<0.55f;if(out.criticalInjury){critical_=true;vitality_=C(vitality_-(1-t.integrity)*0.12f,0,1);}if(kind==TissueKind::Muscle)for(auto&m:muscles_)m.tear=C(m.tear+absorbed*0.15f,0,1);return out;}
void XWeHumanBiomechanics::ConfigureNervePath(const NervePath& path){auto&stored=nervePaths_[B(path.target)];stored=path;stored.integrity=C(path.integrity,0,1);auto&status=neural_[B(path.target)];status.conduction=stored.integrity;status.severed=stored.integrity<=0.05f;status.blocked=status.severed;status.signal=status.blocked?0.0f:status.conduction;}\nNeuralStatus XWeHumanBiomechanics::Nerve(HumanBone b)const{return neural_[B(b)];}\nbool XWeHumanBiomechanics::MotorControlAvailable(HumanBone b)const{return bones_[B(b)].present&&!neural_[B(b)].blocked&&neural_[B(b)].signal>0.05f&&Tissue(b,TissueKind::Nerve).integrity>0.05f;}\nvoid XWeHumanBiomechanics::SetMuscleActivation(MuscleGroup g,float a){Muscle(g).activation=C(a,0,1);}void XWeHumanBiomechanics::SetPoseTarget(HumanBone b,Vec3 e){targets_[B(b)]=e;}
bool XWeHumanBiomechanics::BindBoneToBody(HumanBone b,std::uint16_t index,float scale){auto&binding=physicsBindings_[B(b)];binding.bodyIndex=index;binding.massScale=C(scale,0.01f,100.0f);binding.bound=true;return true;}
void XWeHumanBiomechanics::UnbindBone(HumanBone b){physicsBindings_[B(b)]={};}
const BonePhysicsBinding&XWeHumanBiomechanics::PhysicsBinding(HumanBone b)const{return physicsBindings_[B(b)];}
MuscleMotorOutput XWeHumanBiomechanics::MotorOutput(HumanJoint id)const{
 const auto&j=Joint(id);MuscleMotorOutput out;out.joint=id;out.enabled=j.enabled&&j.integrity>0.05f&&MotorControlAvailable(j.child)&&MotorControlAvailable(j.parent);out.activation=0;
 auto include=[&](MuscleGroup g){const auto&m=Muscle(g);out.activation=std::max(out.activation,m.activation*m.strength*(1-m.tear));};
 switch(id){
 case HumanJoint::Lumbar:case HumanJoint::Thoracic:include(MuscleGroup::Core);include(MuscleGroup::Latissimus);include(MuscleGroup::Pectorals);break;
 case HumanJoint::Cervical:case HumanJoint::Neck:include(MuscleGroup::NeckFlexors);include(MuscleGroup::NeckExtensors);break;
 case HumanJoint::ShoulderL:include(MuscleGroup::DeltoidL);include(MuscleGroup::Pectorals);include(MuscleGroup::Latissimus);break;
 case HumanJoint::ElbowL:include(MuscleGroup::BicepsL);include(MuscleGroup::TricepsL);break;
 case HumanJoint::WristL:include(MuscleGroup::ForearmL);break;
 case HumanJoint::ShoulderR:include(MuscleGroup::DeltoidR);include(MuscleGroup::Pectorals);include(MuscleGroup::Latissimus);break;
 case HumanJoint::ElbowR:include(MuscleGroup::BicepsR);include(MuscleGroup::TricepsR);break;
 case HumanJoint::WristR:include(MuscleGroup::ForearmR);break;
 case HumanJoint::HipL:include(MuscleGroup::GlutealsL);include(MuscleGroup::HamstringsL);break;
 case HumanJoint::KneeL:include(MuscleGroup::QuadricepsL);include(MuscleGroup::HamstringsL);break;
 case HumanJoint::AnkleL:include(MuscleGroup::CalfL);break;
 case HumanJoint::HipR:include(MuscleGroup::GlutealsR);include(MuscleGroup::HamstringsR);break;
 case HumanJoint::KneeR:include(MuscleGroup::QuadricepsR);include(MuscleGroup::HamstringsR);break;
 case HumanJoint::AnkleR:include(MuscleGroup::CalfR);break;
 case HumanJoint::RootPelvis:include(MuscleGroup::Core);break;
 }
 const auto&child=bones_[B(j.child)];const Vec3 error=S(targets_[B(j.child)],child.localEuler);
 out.torque=K(error,j.stiffness*out.activation*j.integrity);if(!out.enabled){out.activation=0;out.torque={};}
 return out;
}
TraumaResult XWeHumanBiomechanics::PropagateFracture(HumanBone bone,float severity){
 severity=C(severity,0,1);auto&boneT=Tissue(bone,TissueKind::Bone);boneT.integrity=C(boneT.integrity-severity*0.75f,0,1);
 TraumaResult result;result.absorbed=severity*0.75f;result.remaining=severity*(1-result.absorbed);result.fracture=boneT.integrity<0.55f;
 if(result.fracture){for(auto&j:joints_)if(j.parent==bone||j.child==bone){j.integrity=C(j.integrity-severity*0.45f,0,1);if(j.integrity<0.2f)j.enabled=false;auto&lig=Tissue(j.child,TissueKind::Ligament);lig.integrity=C(lig.integrity-severity*0.2f,0,1);auto&ten=Tissue(j.child,TissueKind::Tendon);ten.integrity=C(ten.integrity-severity*0.15f,0,1);}if(boneT.critical){critical_=true;vitality_=C(vitality_-severity*0.2f,0,1);result.criticalInjury=true;}}
 return result;
}
void XWeHumanBiomechanics::Step(float dt){dt=C(dt,0,1.0f/30.0f);if(dt<=0)return;for(auto&m:muscles_){m.activation=C(m.activation,0,1);m.fatigue=C(m.fatigue+dt*m.activation*0.025f-dt*(1-m.activation)*0.012f,0,1);m.strength=(1-m.tear)*(1-m.fatigue*0.72f);}for(std::size_t i=0;i<bones_.size();++i){auto&b=bones_[i];if(!b.present)continue;Vec3 error=S(targets_[i],b.localEuler);b.angularVelocity=A(b.angularVelocity,K(error,dt*18));b.angularVelocity=K(b.angularVelocity,0.985f);b.localEuler=A(b.localEuler,K(b.angularVelocity,dt));}for(std::size_t i=0;i<bones_.size();++i){auto&b=bones_[i];if(i==0)b.worldPosition=b.localPosition;else b.worldPosition=A(bones_[B(b.parent)].worldPosition,b.localPosition);}if(config_.passiveHealing)for(auto&row:tissues_)for(auto&t:row)t.integrity=C(t.integrity+t.healingRate*config_.healingMultiplier*dt,0,1);}
float XWeHumanBiomechanics::Vitality()const noexcept{return vitality_;}bool XWeHumanBiomechanics::IsCritical()const noexcept{return critical_;}
}
