#include "XWe/Assets/Mesh.hpp"
#include <cassert>
int main(){const char*obj="v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n";auto mesh=XWe::Assets::Mesh::FromOBJ(obj);assert(mesh.TriangleCount()==2);assert(mesh.hasBounds);assert(mesh.boundsMax.x==1.0f);return 0;}
