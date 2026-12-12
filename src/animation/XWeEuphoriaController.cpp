#include "XWe/Animation/XWeEuphoriaController.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace XWe::Animation { namespace {
float Clamp(float v,float lo,float hi){return std::max(lo,std::min(v,hi));}
Vec3 Add(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 Mul(Vec3 a,float s){return {a.x*s,a.y*s,a.z*s};}
float Length(Vec3 a){return std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);}
}
XWeEuphoriaController::XWeEuphoriaController(){Reset();}
void XWeEuphoriaController::Configure(const EuphoriaConfig&c){config_=c;config_.gravity=std::max(0.0f,c.gravity);config_.recoveryThreshold=Clamp(c.recoveryThreshold,0.0f,1.0f);config_.fallThreshold=Clamp(c.fallThreshold,0.0f,1.0f);}
void XWeEuphoriaController::SetCharacterState(const CharacterState&s){character_=s;character_.mass=std::max(1.0f,s.mass);character_.health=Clamp(s.health,0.0f,1.0f);}
void XWeEuphoriaController::SetJointDrive(JointId id,const JointDrive&d){auto i=static_cast<std::size_t>(id);if(i>=drives_.size())throw std::out_of_range("JointId");drives_[i]=d;}
void XWeEuphoriaController::SetPoseTarget(JointId id,Vec3 e){auto i=static_cast<std::size_t>(id);if(i>=joints_.size())throw std::out_of_range("JointId");joints_[i].targetEuler=e;}
void XWeEuphoriaController::ApplyImpact(const Impact&hit){
 const auto i=static_cast<std::size_t>(hit.affected);if(i>=joints_.size())return;
 const float impulse=Length(hit.impulse),severity=Clamp(hit.severity,0.0f,4.0f);
 impactEnergy_=Clamp(impactEnergy_+impulse/(character_.mass*5.0f)*severity,0.0f,2.0f);
 auto&j=joints_[i];j.damage=Clamp(j.damage+severity*impulse/(character_.mass*30.0f),0.0f,1.0f);
 const float reflex=Clamp(impulse/(character_.mass*2.5f),0.0f,1.0f)*config_.reflexGain;
 j.angularVelocity=Add(j.angularVelocity,Mul(hit.impulse,reflex/character_.mass));
 character_.velocity=Add(character_.velocity,Mul(hit.impulse,1.0f/character_.mass));
 staggerTime_=std::max(staggerTime_,0.18f+severity*0.22f);
 if(impactEnergy_>config_.fallThreshold||character_.balance<0.25f)output_.mode=EuphoriaMode::Falling;
 else output_.mode=EuphoriaMode::Stagger;
}
void XWeEuphoriaController::SetMode(EuphoriaMode m){output_.mode=m;}
EuphoriaOutput XWeEuphoriaController::Update(float dt){
 dt=Clamp(dt,0.0f,0.05f);staggerTime_=std::max(0.0f,staggerTime_-dt);recoveryTime_+=dt;
 const float speed=Length(character_.velocity);
 const float balanceError=Clamp((speed*0.055f+impactEnergy_*0.45f+(character_.grounded?0.0f:0.35f)),0.0f,1.0f);
 character_.balance=Clamp(1.0f-balanceError,0.0f,1.0f);
 output_.balanceCorrection={-character_.velocity.x*config_.balanceGain,character_.grounded?0.0f:config_.gravity*0.35f,-character_.velocity.z*config_.balanceGain};
 output_.poseBlend=1.0f;output_.ragdollBlend=0.0f;output_.requestRecoveryAnimation=false;
 switch(output_.mode){
 case EuphoriaMode::Active: if(staggerTime_>0)output_.mode=EuphoriaMode::Stagger;break;
 case EuphoriaMode::Stagger: output_.poseBlend=0.68f;output_.ragdollBlend=0.32f;if(staggerTime_<=0&&character_.balance>config_.recoveryThreshold)output_.mode=EuphoriaMode::Active;else if(character_.balance<config_.fallThreshold)output_.mode=EuphoriaMode::Falling;break;
 case EuphoriaMode::Falling: output_.poseBlend=0.12f;output_.ragdollBlend=0.88f;if(character_.grounded&&speed<0.65f){output_.mode=EuphoriaMode::Recovering;recoveryTime_=0;}break;
 case EuphoriaMode::Recovering: output_.poseBlend=Clamp(recoveryTime_/std::max(0.05f,config_.recoveryDelay),0.0f,1.0f);output_.ragdollBlend=1.0f-output_.poseBlend;output_.requestRecoveryAnimation=config_.automaticRecovery;if(output_.poseBlend>=1.0f&&character_.balance>config_.recoveryThreshold)output_.mode=EuphoriaMode::Active;break;
 case EuphoriaMode::Limp: output_.poseBlend=0.0f;output_.ragdollBlend=1.0f;break;
 }
 for(std::size_t i=0;i<joints_.size();++i){auto&j=joints_[i];const auto&d=drives_[i];const float blend=output_.poseBlend*d.poseWeight*(1.0f-j.damage);j.driveScale=Clamp(blend,0.0f,1.0f);j.appliedTorque=Mul(j.angularVelocity,-d.damping);j.appliedTorque=Add(j.appliedTorque,Mul(j.targetEuler,d.stiffness*j.driveScale));const float torque=Length(j.appliedTorque),limit=std::min(d.maxTorque,config_.maxAngularDrive);if(torque>limit&&torque>0)j.appliedTorque=Mul(j.appliedTorque,limit/torque);j.angularVelocity=Mul(j.angularVelocity,std::max(0.0f,1.0f-d.damping*dt*0.025f));}
 impactEnergy_=std::max(0.0f,impactEnergy_-dt*0.45f);return output_;
}
const CharacterState&XWeEuphoriaController::Character()const noexcept{return character_;}
const JointState&XWeEuphoriaController::Joint(JointId id)const{auto i=static_cast<std::size_t>(id);if(i>=joints_.size())throw std::out_of_range("JointId");return joints_[i];}
const EuphoriaOutput&XWeEuphoriaController::Output()const noexcept{return output_;}
void XWeEuphoriaController::Reset(){character_={};for(auto&d:drives_)d={};for(auto&j:joints_)j={};output_={};staggerTime_=recoveryTime_=impactEnergy_=0;}
}
