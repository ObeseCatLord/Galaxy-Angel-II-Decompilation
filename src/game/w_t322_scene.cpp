// Load the BG section's two resources, two packed colors and three pairs of words.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t bg322[]={0x2dd6d0u,0x2fa140u,0x2df2d0u,0x3083b0u,0x2fb470u};
}

// orig zettai 0x13f2a8, mugen-1 0x1414e8, mugen-2 0x13fe58, eigou-1 0x1410f8, eigou-2 0x142318; cluster C01099
// Read BG and BASEDIR, load the two indexed paths, then read colors and word pairs.
void Game_LoadSceneBackground_C01099(gptr<void> self,gptr<CIdxRead> reader)
{
    ::ga2::GuestFrame f(0x60u);
    for (unsigned i=0;i<6;++i) w114::save(f,0x20u+8u*i,16u+i);
    w114::save(f,0x50u,31u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t pairOff=0x40u, minOff=0x50u, maxOff=0x54u;
#else
    constexpr uint32_t pairOff=0x28u, minOff=0x38u, maxOff=0x3cu;
#endif
    store<uint32_t>(self.addr+maxOff,0x3f000000u);
    store<uint32_t>(self.addr+minOff,0xbf800000u);
    store<uint32_t>(self.addr+pairOff,0xffffffffu);
    store<uint32_t>(self.addr+pairOff+4u,0u);
    const uint32_t bg=bg322[GA2_DISC];
    (void)CIdxRead_OpenSection(reader,gptr<const char>(bg));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(bg+8u),gptr<const char>(0u));
    for (int32_t i=0;i<2;++i) {
        const auto path=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0u));
        const auto resource=C00191(path,static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(base.addr))));
        store<uint32_t>(self.addr+4u*static_cast<uint32_t>(i),resource.addr);
    }
    for (int32_t i=0;i<2;++i) {
        (void)CIdxRead_GetIntsFromIdx(reader,100+i,gptr<int32_t>(f.addr()),3);
        for (unsigned j=0;j<3;++j) {
            const uint32_t word=load<uint32_t>(f.addr()+4u*j);
            const int32_t scaled=static_cast<int32_t>(word<<7)/255;
            store<uint8_t>(self.addr+8u+4u*static_cast<uint32_t>(i)+j,static_cast<uint8_t>(scaled));
        }
        store<uint8_t>(self.addr+11u+4u*static_cast<uint32_t>(i),0x80u);
    }
#if GA2_DISC_IS(EIGOU_1)
    // This disc has six pairs at keys 200..205; the other discs have three.
    constexpr int32_t pairCount=6;
#else
    constexpr int32_t pairCount=3;
#endif
    for (int32_t i=0;i<pairCount;++i) {
        (void)CIdxRead_GetIntsFromIdx(reader,200+i,gptr<int32_t>(f.addr()+0x10u),2);
        const uint32_t dst=self.addr+0x10u+8u*static_cast<uint32_t>(i);
        store<uint32_t>(dst,load<uint32_t>(f.addr()+0x10u));
        store<uint32_t>(dst+4u,load<uint32_t>(f.addr()+0x14u));
    }
    CIdxRead_CloseSection(reader);
}
GA2_END_DISC_NS
