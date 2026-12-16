#include "XWe/Assets/Mesh.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
namespace XWe::Assets { namespace {
Vec3 sub(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float length(Vec3 v){return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);}
Vec3 norm(Vec3 v){const float l=length(v);return l>1e-8f?Vec3{v.x/l,v.y/l,v.z/l}:Vec3{0,1,0};}
bool finite(Vec3 v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
bool finite(Vec2 v){return std::isfinite(v.x)&&std::isfinite(v.y);}
int resolve(int i,std::size_t n){if(i>0)return i-1;if(i<0)return static_cast<int>(n)+i;return -1;}
Vertex corner(const std::string& token,const std::vector<Vec3>&p,const std::vector<Vec2>&uv,const std::vector<Vec3>&n){
 Vertex v;int pi=0,ti=0,ni=0;char slash;std::istringstream s(token);s>>pi;
 if(s.peek()=='/'){s>>slash;if(s.peek()!='/')s>>ti;if(s.peek()=='/'){s>>slash;s>>ni;}}
 pi=resolve(pi,p.size());ti=resolve(ti,uv.size());ni=resolve(ni,n.size());
 if(pi<0||static_cast<std::size_t>(pi)>=p.size())throw std::runtime_error("OBJ face references invalid vertex index");
 v.position=p[static_cast<std::size_t>(pi)];
 if(ti>=0&&static_cast<std::size_t>(ti)<uv.size()){v.uv=uv[static_cast<std::size_t>(ti)];v.hasUV=true;}
 if(ni>=0&&static_cast<std::size_t>(ni)<n.size()){v.normal=n[static_cast<std::size_t>(ni)];v.hasNormal=true;}
 return v;
}
void bounds(Mesh&m,Vec3 p){if(!m.hasBounds){m.boundsMin=m.boundsMax=p;m.hasBounds=true;return;}
 m.boundsMin={std::min(m.boundsMin.x,p.x),std::min(m.boundsMin.y,p.y),std::min(m.boundsMin.z,p.z)};
 m.boundsMax={std::max(m.boundsMax.x,p.x),std::max(m.boundsMax.y,p.y),std::max(m.boundsMax.z,p.z)};}
}
Mesh Mesh::FromOBJ(std::string_view text){return FromOBJ(text,ObjLoadOptions{});}
Mesh Mesh::FromOBJ(std::string_view text,const ObjLoadOptions& options){
 if(text.size()>options.maxInputBytes)throw std::runtime_error("OBJ input exceeds configured byte limit");
 Mesh out;std::vector<Vec3>p,n;std::vector<Vec2>uv;std::istringstream input{std::string(text)};std::string line;
 while(std::getline(input,line)){std::istringstream row(line);std::string tag;row>>tag;
  if(tag.empty()||tag[0]=='#')continue;
  if(tag=="v"){Vec3 v;if(!(row>>v.x>>v.y>>v.z)||!finite(v))throw std::runtime_error("OBJ contains an invalid vertex");if(p.size()>=options.maxPositions)throw std::runtime_error("OBJ position limit exceeded");p.push_back(v);}
  else if(tag=="vn"){Vec3 v;if(!(row>>v.x>>v.y>>v.z)||!finite(v))throw std::runtime_error("OBJ contains an invalid normal");if(n.size()>=options.maxNormals)throw std::runtime_error("OBJ normal limit exceeded");n.push_back(norm(v));}
  else if(tag=="vt"){Vec2 v;if(!(row>>v.x>>v.y)||!finite(v))throw std::runtime_error("OBJ contains invalid texture coordinates");if(uv.size()>=options.maxTexcoords)throw std::runtime_error("OBJ texcoord limit exceeded");uv.push_back(v);}
  else if(tag=="f"){std::vector<Vertex>face;std::string token;while(row>>token){if(!token.empty()&&token[0]=='#')break;if(face.size()>=options.maxFaceVertices)throw std::runtime_error("OBJ face vertex limit exceeded");face.push_back(corner(token,p,uv,n));}
   if(face.size()<3)continue;
   if(face.size()-2>options.maxTriangles-out.triangles.size())throw std::runtime_error("OBJ triangle limit exceeded");
   for(std::size_t i=1;i+1<face.size();++i){Triangle t{face[0],face[i],face[i+1]};
    const Vec3 fn=norm(cross(sub(t.b.position,t.a.position),sub(t.c.position,t.a.position)));
    for(Vertex*v:{&t.a,&t.b,&t.c}){if(!v->hasNormal&&options.generateMissingNormals)v->normal=fn;bounds(out,v->position);}
    out.triangles.push_back(t);
   }
  }
 }
 return out;
}
Mesh Mesh::LoadOBJ(const std::string&path){return LoadOBJ(path,ObjLoadOptions{});}
Mesh Mesh::LoadOBJ(const std::string&path,const ObjLoadOptions&options){
 std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)throw std::runtime_error("Unable to open OBJ: "+path);
 const auto end=f.tellg();const auto size=static_cast<std::streamoff>(end);if(size<0||static_cast<std::uintmax_t>(size)>options.maxInputBytes)throw std::runtime_error("OBJ file exceeds configured byte limit: "+path);
 std::string text(static_cast<std::size_t>(size),'\\0');f.seekg(0);if(!text.empty()&&!f.read(text.data(),static_cast<std::streamsize>(text.size())))throw std::runtime_error("Unable to read OBJ: "+path);
 return FromOBJ(text,options);
}
}
