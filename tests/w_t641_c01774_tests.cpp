#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests {namespace {using namespace ::t115test;using ::ga2::gptr;constexpr uint32_t self=0x00980000u,owner=0x00950000u,root=0x00950100u,head=0x00950200u,path=0x00951000u;constexpr uint32_t entry[5]={0x00167428u,0x00171dc0u,0x00168ec8u,0x00175a90u,0x001728e0u};constexpr uint32_t slot[5]={0x002b6640u,0x002d2b40u,0x002b8140u,0x002e0bc0u,0x002d3bc0u};
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
::origcheck::readOnlyData();
#endif
e.prepare();t36test::seedHeap(kData_Heap_Default,0x00a00000u,0x20000u);t44idx::setupLibc();t157test::seedStdio();std::memset(mem(self),0,0x80u);std::memset(mem(owner),0,0x40u);std::memset(mem(head),0,0x10u);std::memset(mem(root),0,0x10u);std::strcpy(reinterpret_cast<char*>(mem(path)),"fixture/model");put32(slot[GA2_DISC],root);put32(root+4u,owner);put32(owner+0x2cu,head);put32(head,head);put32(head+4u,head);const uint32_t sp=get(e.ctx,29u);invoke<&C01774>(e,guest,entry[GA2_DISC],gptr<void>(self),gptr<const char>(path));const uint32_t model=get32(self+4u);GA2T_CHECK(model!=0u);GA2T_CHECK(get32(self+0x18u)==static_cast<uint32_t>((static_cast<int32_t>(get32(model+0x48u)-get32(model+0x44u))>>2)/5));const uint32_t node=get32(head+4u);GA2T_CHECK(node!=head&&get32(node+8u)==model);GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());const uint32_t frame=sp-0x40u;GA2T_CHECK(get64(frame+0x20u)==pattern(16u)&&get64(frame+0x28u)==pattern(17u)&&get64(frame+0x30u)==kReturn);}
}int runW641C01774(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}GA2T_REGISTER(runW641C01774);}
GA2_END_DISC_NS
