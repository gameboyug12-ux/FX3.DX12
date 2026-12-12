#include "XWe/Assets/Mesh.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
namespace XWe::Assets { namespace {
Vec3 sub(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
Vec3 norm(Vec3 v){float l=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);return l>1e-8f?Vec3{v.x/l,v.y/l,v.z/l}:Vec3{0,1,0};}
int resolve(int i,std::size_t n){if(i>0)return i-1;if(i<0)return static_cast<int>(n)+i;return -1;}
Vertex corner(const std::string& token,const std::vector<Vec3>&p,const std::vector<Vec2>&uv,const std::vector<Vec3>&n){
 Vertex v;int pi=0,ti=0,ni=0;char slash;std::istringstream s(token);s>>pi;
 if(s.peek()=='/'){s>>slash;if(s.peek()!='/')s>>ti;if(s.peek()=='/'){s>>slash;s>>ni;}}
 pi=resolve(pi,p.size());ti=resolve(ti,uv.size());ni=resolve(ni,n.size());
 if(pi<0||static_cast<std::size_t>(pi)>=p.size())throw std::runtime_error("OBJ face references invalid vertex index");
 v.position=p[pi];if(ti>=0&&static_cast<std::size_t>(ti)<uv.size()){v.uv=uv[ti];v.hasUV=true;}
 if(ni>=0&&static_cast<std::size_t>(ni)<n.size()){v.normal=n[ni];v.hasNormal=true;}return v;
}
void bounds(Mesh&m,Vec3 p){if(!m.hasBounds){m.boundsMin=m.boundsMax=p;m.hasBounds=true;return;}
 m.boundsMin={std::min(m.boundsMin.x,p.x),std::min(m.boundsMin.y,p.y),std::min(m.boundsMin.z,p.z)};
 m.boundsMax={std::max(m.boundsMax.x,p.x),std::max(m.boundsMax.y,p.y),std::max(m.boundsMax.z,p.z)};}
}
Mesh Mesh::FromOBJ(std::string_view text){Mesh out;std::vector<Vec3>p,n;std::vector<Vec2>uv;std::istringstream input{std::string(text)};std::string line;
 while(std::getline(input,line)){std::istringstream row(line);std::string tag;row>>tag;
 if(tag=="v"){Vec3 v;if(row>>v.x>>v.y>>v.z)p.push_back(v);}
 else if(tag=="vn"){Vec3 v;if(row>>v.x>>v.y>>v.z)n.push_back(norm(v));}
 else if(tag=="vt"){Vec2 v;if(row>>v.x>>v.y)uv.push_back(v);}
 else if(tag=="f"){std::vector<Vertex>face;std::string token;while(row>>token){if(!token.empty()&&token[0]=='#')break;face.push_back(corner(token,p,uv,n));}
 if(face.size()<3)continue;for(std::size_t i=1;i+1<face.size();++i){Triangle t{face[0],face[i],face[i+1]};
 Vec3 fn=norm(cross(sub(t.b.position,t.a.position),sub(t.c.position,t.a.position)));
 for(Vertex*v:{&t.a,&t.b,&t.c}){if(!v->hasNormal)v->normal=fn;bounds(out,v->position);}out.triangles.push_back(t);}}}
 return out;}
Mesh Mesh::LoadOBJ(const std::string&path){std::ifstream f(path,std::ios::binary);if(!f)throw std::runtime_error("Unable to open OBJ: "+path);std::ostringstream s;s<<f.rdbuf();return FromOBJ(s.str());}
}
