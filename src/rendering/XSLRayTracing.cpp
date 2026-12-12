#include "XWe/XSLRayTracing.hpp"
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <set>
namespace XWe::XSL::RayTracing {
static Validation result(){return {};}
Validation validate(const AccelerationStructureDesc& d){
 Validation r;
 if(d.topLevel){if(!d.geometries.empty())r.errors.emplace_back("TLAS descriptor must not contain bottom-level geometry");if(d.maxInstances==0)r.errors.emplace_back("TLAS maxInstances must be nonzero");}
 else {if(d.geometries.empty())r.errors.emplace_back("BLAS requires at least one geometry");for(size_t i=0;i<d.geometries.size();++i){const auto&g=d.geometries[i];if(g.kind==GeometryKind::Triangles){if(g.vertexCount<3)r.errors.emplace_back("triangle geometry requires >=3 vertices");if(g.vertexStride<12)r.errors.emplace_back("triangle vertexStride must be >=12 bytes for float3 positions");if(g.indexCount&&g.indexCount<3)r.errors.emplace_back("triangle indexCount must be >=3");}else{if(!g.aabbCount)r.errors.emplace_back("AABB geometry requires nonzero aabbCount");if(g.aabbStride<24)r.errors.emplace_back("AABB stride must be >=24 bytes");}}}
 r.valid=r.errors.empty();return r;
}
Validation validate(const PipelineDesc& p){
 Validation r;std::unordered_map<std::string,ShaderKind> symbols;
 if(p.maxPayloadBytes>4096)r.errors.emplace_back("payload exceeds conservative 4096-byte API ceiling");
 if(p.maxAttributeBytes>32)r.errors.emplace_back("hit attributes exceed DXR 32-byte limit");
 if(p.maxRecursionDepth==0||p.maxRecursionDepth>31)r.errors.emplace_back("recursion depth must be in [1,31]");
 unsigned raygen=0;
 auto validateBindings=[&](const std::vector<RootBinding>& bindings,const char* scope){
  std::set<std::pair<uint32_t,uint32_t>> seen;
  for(const auto& b:bindings){
   if(!b.descriptorCount)r.errors.emplace_back(std::string(scope)+": descriptorCount must be nonzero");
   if(!seen.emplace(b.registerSpace,b.registerIndex).second)r.errors.emplace_back(std::string(scope)+": duplicate register/space binding");
  }
 };
 validateBindings(p.globalBindings,"global bindings");
 validateBindings(p.localBindings,"local bindings");
 for(const auto&e:p.exports){if(e.name.empty()){r.errors.emplace_back("shader export name cannot be empty");continue;}if(!symbols.emplace(e.name,e.kind).second)r.errors.emplace_back("duplicate shader export: "+e.name);if(e.kind==ShaderKind::RayGeneration)++raygen;}
 if(raygen!=1)r.errors.emplace_back("pipeline must declare exactly one ray-generation export");
 std::unordered_set<std::string> groups;
 for(const auto&g:p.hitGroups){if(g.name.empty()||!groups.insert(g.name).second)r.errors.emplace_back("hit-group names must be nonempty and unique");auto check=[&](const std::string&n,ShaderKind k,const char*label){if(n.empty())return;auto it=symbols.find(n);if(it==symbols.end()||it->second!=k)r.errors.emplace_back(std::string(label)+" export missing or wrong kind: "+n);};check(g.closestHit,ShaderKind::ClosestHit,"closest-hit");check(g.anyHit,ShaderKind::AnyHit,"any-hit");check(g.intersection,ShaderKind::Intersection,"intersection");if(g.procedural&&g.intersection.empty())r.errors.emplace_back("procedural hit group requires intersection shader");if(!g.procedural&&!g.intersection.empty())r.errors.emplace_back("triangle hit group must not specify intersection shader");}
 for(const auto&e:p.exports)if(e.kind==ShaderKind::Miss||e.kind==ShaderKind::Callable){}else if(e.kind==ShaderKind::ClosestHit||e.kind==ShaderKind::AnyHit||e.kind==ShaderKind::Intersection){bool referenced=false;for(const auto&g:p.hitGroups)referenced|=g.closestHit==e.name||g.anyHit==e.name||g.intersection==e.name;if(!referenced)r.errors.emplace_back("hit shader export is not referenced by a hit group: "+e.name);}
 r.valid=r.errors.empty();return r;
}
Validation validate(const DispatchRaysDesc&d,const PipelineDesc&p){Validation r;if(!d.width||!d.height||!d.depth)r.errors.emplace_back("DispatchRays dimensions must be nonzero");
 const uint64_t rays=static_cast<uint64_t>(d.width)*d.height*d.depth;
 if(rays>0xFFFFFFFFull)r.errors.emplace_back("dispatch ray count exceeds 32-bit scheduling budget");bool found=false;for(const auto&e:p.exports)found|=e.name==d.rayGeneration&&e.kind==ShaderKind::RayGeneration;if(!found)r.errors.emplace_back("dispatch ray-generation export not found: "+d.rayGeneration);r.valid=r.errors.empty();return r;}
const char* dxcProfile(const PipelineDesc&) noexcept{return "lib_6_6";}
}
