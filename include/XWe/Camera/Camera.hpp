#pragma once
#include <algorithm>
#include <cmath>
namespace XWe::Camera {
struct CameraSettings final {
 float vertical_fov_degrees=75.0f,near_clip=0.1f,far_clip=10000.0f,aspect_ratio=16.0f/9.0f;
 [[nodiscard]] bool IsValid()const noexcept{return vertical_fov_degrees>1&&vertical_fov_degrees<179&&near_clip>0&&far_clip>near_clip&&aspect_ratio>0;}
 void Resize(unsigned int w,unsigned int h)noexcept{if(w&&h)aspect_ratio=float(w)/float(h);}
};
struct Vec3 {float x=0,y=0,z=0;Vec3 operator+(Vec3 b)const{return{x+b.x,y+b.y,z+b.z};}Vec3 operator-(Vec3 b)const{return{x-b.x,y-b.y,z-b.z};}Vec3 operator*(float s)const{return{x*s,y*s,z*s};}};
inline float Dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 Cross(Vec3 a,Vec3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec3 Normalize(Vec3 v){float n=std::sqrt(std::max(1e-12f,Dot(v,v)));return v*(1/n);}
enum class CameraMode{FirstPerson,ThirdPerson,Free,Editor,Cutscene};
struct Camera final {
 CameraSettings settings{};CameraMode mode=CameraMode::FirstPerson;
 Vec3 position{},focus{};float yaw=0,pitch=0,orbit_distance=3.5f,sensitivity=.12f,smoothing=14.f;
 void LookDelta(float dx,float dy){yaw+=dx*sensitivity;pitch=std::clamp(pitch-dy*sensitivity,-89.5f,89.5f);}
 void SetFov(float f){settings.vertical_fov_degrees=std::clamp(f,10.f,150.f);}
 void Zoom(float d){orbit_distance=std::clamp(orbit_distance+d,.25f,30.f);}
 Vec3 Forward()const{constexpr float r=3.14159265358979323846f/180.f;float y=yaw*r,p=pitch*r;return Normalize({std::cos(p)*std::sin(y),std::sin(p),std::cos(p)*std::cos(y)});}
 Vec3 Right()const{return Normalize(Cross({0,1,0},Forward()));}
 Vec3 Up()const{return Normalize(Cross(Forward(),Right()));}
 Vec3 DesiredPosition()const{return mode==CameraMode::ThirdPerson?focus-Forward()*orbit_distance:position;}
 void Update(float dt){dt=std::clamp(dt,0.f,.1f);float a=1-std::exp(-smoothing*dt);position=position+(DesiredPosition()-position)*a;}
 // Column-major look-at view matrix; verify handedness/depth conventions against renderer.
 void ViewMatrix(float m[16])const{auto r=Right(),u=Up(),f=Forward();m[0]=r.x;m[1]=u.x;m[2]=f.x;m[3]=0;m[4]=r.y;m[5]=u.y;m[6]=f.y;m[7]=0;m[8]=r.z;m[9]=u.z;m[10]=f.z;m[11]=0;m[12]=-Dot(r,position);m[13]=-Dot(u,position);m[14]=-Dot(f,position);m[15]=1;}
};
}