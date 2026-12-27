// Synthetic texture, index and cache cases for t312.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t37.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
    using namespace ::t115test;
    using ::ga2::gptr;
    constexpr uint32_t self=0x900000u, path=0x910000u, node=0x920000u, data=0x940000u, block=0xb00000u;
    void setup312(Env &e)
    {
        clearArena();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        e.prepare();
    }
    void texture312(Env &e,bool guest)
    {
        setup312(e);
        put32(kData_NodeList_7fb700,node+0x1cu);
        put32(node+0x1cu,kData_NodeList_7fb700);
        put32(node+0x18u,4u);
        std::memcpy(mem(node+0x34u),"ship",5);
        std::memcpy(mem(path),"dir/ship.agi",13);
        const auto sp=static_cast<uint32_t>(get(e.ctx,29u));
        auto r=invoke<&C00191>(e,guest,kAddr_C00191,gptr<const char>(path),0ull);
        GA2T_CHECK(r==node && get32(node+0x18u)==5u);
        if(guest) GA2T_CHECK(std::memcmp(mem(sp-(GA2_FAMILY_IS(A)?0x120u:0x130u)),"ship",5)==0);
        // A basename longer than the split buffer is rejected before lookup.
        std::memset(mem(path),'x',0x81u);
        *mem(path+0x81u)=0;
        r=invoke<&C00191>(e,guest,kAddr_C00191,gptr<const char>(path),0ull);
        GA2T_CHECK(r==0u);
        GA2T_CHECK(!guest || e.preserved());
    }
    void index312(Env &e,bool guest)
    {
        setup312(e);
        std::memset(mem(self),0,0x40u);
        std::memset(mem(path),'a',0x100u);
        *mem(path+0x100u)=0;
        std::memcpy(mem(node),"x",2);
        GA2T_CHECK(invoke<&C00252>(e,guest,kAddr_C00252,gptr<void>(self),gptr<const char>(node),gptr<const char>(path),0ull)==0u);
        GA2T_CHECK(get32(self+4u)==0u);
        // Null and empty paths forward the prefix to the index reader.
        std::memcpy(mem(node),"dir/",5);
        *mem(path)=0;
        GA2T_CHECK(invoke<&C00252>(e,guest,kAddr_C00252,gptr<void>(self),gptr<const char>(node),gptr<const char>(path),0ull)==0u);
        // Install a named index for the concatenated path "ab".
        seedHeap(kData_Obj_DefaultHeap,block,0x40000u);
        constexpr uint32_t header=0x930000u;
        constexpr uint32_t prefix[]{0x2d9670u,0x2f5e80u,0x2db1f0u,0x304100u,0x2f6f80u};
        constexpr uint32_t hook[]{0x2b64d0u,0x2d29d0u,0x2b7fd0u,0x2e0a50u,0x2d3a50u};
        put32(hook[GA2_DISC],0u);
        put32(kData_Word_TextFd_t205,0xffffffffu);
        std::memset(mem(kData_NamedTables),0,0x140u);
        put32(kData_NamedTables+4u,header);
        put32(kData_NamedTables+8u,node);
        put32(kData_NamedTables+0xcu,data);
        put32(kData_NamedTables+0x24u,1u);
        put32(header+4u,1u);
        std::memcpy(mem(data+0x100u),"ab",3);
        put32(node,data+0x100u); put32(node+4u,0u); put32(node+8u,8u); put32(node+0xcu,0u);
        std::memcpy(mem(path),"a",2);
        std::memcpy(mem(data),"[S]\nK=V\n",8);
        std::memcpy(mem(prefix[GA2_DISC]),"tag:",5);
        std::memcpy(mem(node+0x100u),"b",2);
        const auto result=invoke<&C00252>(e,guest,kAddr_C00252,gptr<void>(self),gptr<const char>(node+0x100u),gptr<const char>(path),0ull);
        GA2T_CHECK((get32(self+4u)&1u)!=0u && get32(self+0xcu)!=0u);
        if(get32(self+0xcu)) GA2T_CHECK(result==get32(get32(self+0xcu)+0x10u));
        GA2T_CHECK(!guest || e.preserved());
    }
    void cache312(Env &e,bool guest)
    {
        setup312(e);
        seedHeap(kData_Obj_DefaultHeap,block,0x40000u);
        const uint32_t heap=kData_Obj_DefaultHeap, sentinel=heap+0x78u, link=node+0x88u;
        put32(sentinel,link); put32(sentinel+4u,link);
        std::memset(mem(node),0,0x100u);
        std::memcpy(mem(node),"bank",5);
        std::memcpy(mem(path),"bank",5);
        put32(link,sentinel); put32(link+4u,sentinel);
        put32(node+0x80u,4u);
        std::memcpy(mem(node+0xc0u),"ABCD",4);
        auto r=invoke<&C00727>(e,guest,kAddr_C00727,gptr<void>(heap),gptr<const char>(path),0ull,gptr<void>(heap),1ull);
        GA2T_CHECK(r!=0u);
        if(r) GA2T_CHECK(std::memcmp(mem(static_cast<uint32_t>(r)),"ABCD",4)==0);
        GA2T_CHECK(get32(sentinel)==link && get32(sentinel+4u)==link);
        std::memcpy(mem(path),"absent",7);
        GA2T_CHECK(invoke<&C00727>(e,guest,kAddr_C00727,gptr<void>(heap),gptr<const char>(path),0ull,gptr<void>(heap),1ull)==0u);
        std::memcpy(mem(path),"bank",5);
        // Raw method 0 ARZ block, XOR encoded payload.
        const uint8_t packed[]={'A','R','Z','0',4,0,0,0,'A'^0x72,'B'^0x72,'C'^0x72,'D'^0x72};
        std::memcpy(mem(node+0xc0u),packed,sizeof(packed));
        put32(node+0x84u,sizeof(packed));
        r=invoke<&C00727>(e,guest,kAddr_C00727,gptr<void>(heap),gptr<const char>(path),1ull,gptr<void>(heap),1ull);
        GA2T_CHECK(r!=0u);
        if(r) GA2T_CHECK(std::memcmp(mem(static_cast<uint32_t>(r)),"ABCD",4)==0);
        GA2T_CHECK(!guest || e.preserved());
    }
    void wrapper312(Env &e,bool guest)
    {
        setup312(e);
        constexpr uint32_t sentinel=self+0x78u, link=node+0x88u;
        std::memset(mem(self),0,0xa0u);
        std::memset(mem(node),0,0xc0u);
        std::memcpy(mem(node),"bank",5);
        std::memcpy(mem(path),"bank",5);
        put32(sentinel,link); put32(sentinel+4u,link);
        put32(link,sentinel); put32(link+4u,sentinel);
        auto r=invoke<&C00735>(e,guest,kAddr_C00735,gptr<void>(self),gptr<const char>(path),
            0ull,17ull,1u,0ull,static_cast<uint64_t>(stubAddress(0)),23ull,29u);
        GA2T_CHECK(r==1u && get32(node+0x94u)==17u && get32(node+0x90u)==2u);
        GA2T_CHECK(stubs().seen.size()==1u);
        if(!stubs().seen.empty()) {
            const auto &s=stubs().seen[0];
            GA2T_CHECK(s.a0==self && s.a1==node && s.a2==0u && s.a3==23u);
        }
        GA2T_CHECK(!guest || e.preserved());
    }
}
int runW312Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        { Env e; if(e.ok) texture312(e,guest); }
        { Env e; if(e.ok) index312(e,guest); }
        { Env e; if(e.ok) cache312(e,guest); }
        { Env e; if(e.ok) wrapper312(e,guest); }
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW312Functions);
}
GA2_END_DISC_NS
