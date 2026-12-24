// t324 common routines.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t assertWord324[]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t assertText324[]={0x2da328u,0x2f6b38u,0x2dbea8u,0x304db8u,0x2f7c38u};
constexpr uint32_t fw324[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x3012a4u};
constexpr uint32_t heap324[]={0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
constexpr uint32_t fileText324[]={0x2da0b8u,0x2f68c8u,0x2dbc38u,0x304b48u,0x2f79c8u};
constexpr uint32_t nameText324[]={0x2da0a8u,0x2f68b8u,0x2dbc28u,0x304b38u,0x2f79b8u};

void save324(::ga2::GuestFrame &f,uint32_t off,unsigned reg) { w114::save(f,off,reg); }

// Insert before the first node with a larger unsigned key, or append at the sentinel.
void insert324(uint32_t head,uint32_t node,uint32_t key) {
    store<uint32_t>(node+12u,key);
    uint32_t cur=load<uint32_t>(head);
    if(cur==head) {
        store<uint32_t>(node,cur); store<uint32_t>(node+4u,cur);
        store<uint32_t>(load<uint32_t>(cur)+4u,node);
        store<uint32_t>(cur,node);
        return;
    }
    while(cur!=head && key>=load<uint32_t>(cur+12u))
        cur=load<uint32_t>(cur);
    const uint32_t prev=load<uint32_t>(cur+4u);
    store<uint32_t>(node,cur); store<uint32_t>(node+4u,prev);
    store<uint32_t>(prev,node); store<uint32_t>(cur+4u,node);
}
}
// orig zettai 0x11eb28, mugen-1 0x11ed40, mugen-2 0x11eba8, eigou-1 0x11ed40, eigou-2 0x11ed40; cluster C00541
gptr<void> C00541(gptr<void> head,gptr<void> owner,gptr<const char> name,uint64_t extra,uint32_t key,uint32_t flags) {
    ::ga2::GuestFrame f(0x20u);
    save324(f,0u,16u); save324(f,8u,17u); save324(f,0x10u,31u);
    auto node=C00533(owner,name,gptr<void>(0u),extra,key,flags);
    if(node.addr) insert324(head.addr,node.addr,key);
    return node;
}

// orig zettai 0x11f808, mugen-1 0x11fa20, mugen-2 0x11f888, eigou-1 0x11fa20, eigou-2 0x11fa20; cluster C00547
gptr<void> OpenGObj(gptr<void> head,gptr<const char> path,gptr<void> texture,uint64_t extra,uint32_t key) {
    ::ga2::GuestFrame f(0x130u);
    save324(f,0x100u,16u); save324(f,0x108u,17u); save324(f,0x110u,18u);
    save324(f,0x118u,19u); save324(f,0x120u,20u);
    save324(f,0x128u,31u);
    if(!load<uint32_t>(assertWord324[GA2_DISC])) {
        // The original prints three diagnostics and traps on an uninitialized manager.
        const uint32_t t=assertText324[GA2_DISC];
        (void)Libc_printf(gptr<const char>(t),t-0x98u,0x809u,t+0x90u,t+0x20u,0,0,0,0,0,0,0,0,0,0,0);
        (void)Libc_printf(gptr<const char>(t+0x50u),0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
        (void)Libc_printf(gptr<const char>(t+0x78u),0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
        __builtin_trap();
    }
    const uint32_t sp=f.addr();
    const int32_t split=Axl_SplitPathParts(path,gptr<char>(0u),gptr<char>(0u),
        gptr<char>(sp),gptr<char>(sp+0x80u),gptr<char>(0u),0x80);
    if(!split) return gptr<void>(0u);
    auto node=C00533(gptr<void>(path.addr),gptr<const char>(sp),texture,extra,key,0u);
    if(!node.addr) return node;
    if(texture.addr) Axl_AddRef(texture);
    insert324(head.addr,node.addr,key);
    return node;
}

// orig zettai 0x2207b8, mugen-1 0x23a1d8, mugen-2 0x222268, eigou-1 0x246ed8, eigou-2 0x23b248; cluster C04504
uint32_t C04504(gptr<void> self,gptr<const char> name,uint64_t motionName,uint64_t count,gptr<void> words) {
    ::ga2::GuestFrame f(0x30u);
    save324(f,0u,16u); save324(f,8u,17u); save324(f,0x10u,18u);
    save324(f,0x18u,19u); save324(f,0x20u,31u);
    const auto set=C04489(self,name,0ull);
    if(!set.addr) return 0u;
    return Common_StartMotionEntry_C04493(self,gptr<void>(load<uint32_t>(set.addr+8u)),
        motionName,count,words);
}

// orig zettai 0x1198f0, mugen-1 0x119a48, mugen-2 0x119970, eigou-1 0x119a48, eigou-2 0x119a48; cluster C00467
void C00467(gptr<void> self,gptr<const char> path,int32_t width,uint64_t height,
            uint64_t value0,uint64_t value1,uint64_t streaming) {
    ::ga2::GuestFrame f(0x70u);
    save324(f,0x20u,16u); save324(f,0x28u,17u); save324(f,0x30u,18u); save324(f,0x38u,19u);
    save324(f,0x40u,20u); save324(f,0x48u,21u); save324(f,0x50u,22u); save324(f,0x58u,23u);
    save324(f,0x60u,30u); save324(f,0x68u,31u);
    const uint32_t sp=f.addr();
    store<uint32_t>(sp+0x10u,static_cast<uint32_t>(width));
    const int32_t size=C00153(path);
    if(size<=0) return;
    const uint32_t aligned=(static_cast<uint32_t>(size)+63u)&~63u;
    const uint32_t d=GA2_DISC;
    const auto buf=C00022(gptr<void>(heap324[d]),aligned,64u,
        gptr<const char>(nameText324[d]),gptr<const char>(fileText324[d]),0x1ceu);
    const uint32_t state=load<uint32_t>(self.addr+4u);
    store<uint32_t>(state+0x1cu,static_cast<uint32_t>(size));
    store<uint32_t>(state+0x18u,buf.addr);
    if(streaming) {
        const uint32_t found=Common_GetPathEntryInfo(path,gptr<uint32_t>(sp));
        int32_t fd;
        uint32_t first,second;
        if(!found || load<uint32_t>(sp+12u)) {
            fd=AxlMsFileOpen(path,2,0,1);
            first=0u; second=AxlMsFileGetSize(static_cast<uint32_t>(fd));
        } else {
            fd=AxlMsFileOpen(gptr<const char>(load<uint32_t>(sp)),2,0,1);
            first=load<uint32_t>(sp+4u); second=load<uint32_t>(sp+8u);
        }
        const uint32_t id=AxlMsFileGetFileId(static_cast<uint32_t>(fd));
        (void)Game_SoundCommand29_C04250(id,first,second);
        const uint32_t current=load<uint32_t>(self.addr+4u);
        (void)Game_SoundStreamWithParameter_C04353(0x7eu,load<uint32_t>(current+0x34u),id,load<uint32_t>(current+0x18u));
        store<uint32_t>(current+0x4cu,static_cast<uint32_t>(fd));
        store<uint32_t>(current+0x20u,0u);
    } else {
        (void)Common_ReadPath_C00151(path,buf,aligned);
        const uint32_t current=load<uint32_t>(self.addr+4u);
        store<uint32_t>(current+0x20u,static_cast<uint32_t>(size));
        store<uint32_t>(current+0x4cu,0u);
        if(load<uint32_t>(current)) Common_ReleaseMovieRequest_C00469(self);
    }
    (void)Game_InitIpuFeed_C05011();
    (void)Common_InitThreadedState_C00478();
    const uint32_t current=load<uint32_t>(self.addr+4u);
    store<uint32_t>(current+0x28u,static_cast<uint32_t>(value1));
    store<uint32_t>(current+0x24u,static_cast<uint32_t>(value0));
    uint32_t fw=load<uint32_t>(fw324[d]);
    if(!fw) {
        fw=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(fw));
        store<uint32_t>(fw324[d],fw);
    }
    constexpr uint32_t pairOff=GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)?0xb4u:0xb8u;
    Game_SetStaticPair1C4_C05033(load<uint32_t>(fw+pairOff),load<uint32_t>(fw+pairOff+4u));
    Game_SetStaticPositive_C05042(2);
    const uint32_t dest=load<uint32_t>(self.addr+4u);
    store<uint32_t>(dest+0x2cu,0u);
    const uint32_t product=static_cast<uint32_t>(width)*static_cast<uint32_t>(height);
    const int32_t nine=static_cast<int32_t>(product*9u);
    const int32_t half=nine/2;
    const int32_t a=static_cast<int32_t>(product*8u+63u)>>6;
    const int32_t b=static_cast<int32_t>(static_cast<uint32_t>(half)+0x283fu)>>6;
    const uint32_t amount=(static_cast<uint32_t>(a)+static_cast<uint32_t>(b))<<6;
    const auto block=C00022(gptr<void>(heap324[d]),amount,64u,
        gptr<const char>(nameText324[d]+0x28u),gptr<const char>(fileText324[d]),0x21du);
    store<uint32_t>(dest+0x10u,block.addr);
    (void)Common_LayoutAlignedBlock_C05013(static_cast<int32_t>(block.addr));
    (void)Common_StartIpuFeed_C05035(load<uint32_t>(dest+0x18u),size);
    (void)Game_SetIpuFeedEnd_C05036(load<uint32_t>(dest+0x20u));
    (void)Sce_CreateMovieDecoder_C05028();
    (void)Game_ResetIpuInput_C05030();
    const uint32_t end=load<uint32_t>(self.addr+4u);
    store<uint32_t>(end,1u); store<uint32_t>(end+4u,1u); store<uint32_t>(end+0x30u,1u);
}
GA2_END_DISC_NS

