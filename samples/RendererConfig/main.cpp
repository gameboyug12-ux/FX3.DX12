#include "XWe/Resource.h"
#include <cstdio>
int main(int argc,char**argv){
 XWeResourceCreateInfo ci{};ci.struct_size=sizeof(ci);ci.utf8_config_path=argc>1?argv[1]:"renderer.json";
 char error[512]{};auto*r=XWeResourceCreate(&ci,error,sizeof(error));
 if(!r){std::fprintf(stderr,"Renderer init failed: %s\n",error);return 1;}
 auto kind=XWeResourceGetBackend(r);const auto*info=XWeResourceGetDeviceInfo(r);
 std::printf("Renderer backend=%u device=%s\n",(unsigned)kind,info?info->device_name:"?");
 XWeResourceDestroy(r);return 0;
}
