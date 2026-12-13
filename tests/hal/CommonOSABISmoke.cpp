#include "XWe/CommonOSSTL.hpp"
#include <vector>
#include <string>
int main(){
 std::vector<int,XWe::OS::Allocator<int>> v;v.push_back(7);
 if(v.front()!=7||XWe::OS::HardwareConcurrency()==0||XWe::OS::PageSize()==0)return 1;
 auto t=XWe::OS::MonotonicClock::now();XWe::OS::SleepFor(std::chrono::milliseconds(1));
 return XWe::OS::MonotonicClock::now()<t;
}
