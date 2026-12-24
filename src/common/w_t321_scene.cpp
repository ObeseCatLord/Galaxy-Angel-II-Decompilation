// Wave t321: scene control, framework, file and scream callbacks.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t205.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t framework321[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t fileSlot321[]{0x2b68ecu,0x2d2decu,0x2b83ecu,0x2e0e6cu,0x2d3e6cu};
constexpr uint32_t fileName321[]{0x2dbc38u,0x2d8448u,0x2dd7b8u,0x3066c8u,0x2d9548u};
uint64_t sx321(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
uint32_t method321(uint32_t object,uint32_t slot)
{
    return load<uint32_t>(object+4u)+slot;
}
uint32_t adjusted321(uint32_t object,uint32_t entry)
{
    return object+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
}
void ensure321()
{
    const uint32_t slot=framework321[GA2_DISC];
    if(load<uint32_t>(slot)==0u) {
        const uint32_t p=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(p));
        store<uint32_t>(slot,p);
    }
}
}

// orig zettai 0x103148, mugen-1 0x1031a8, mugen-2 0x1031d0, eigou-1 0x1031a8, eigou-2 0x1031a8; cluster C00047
// Initialize the framework if needed and resize its texture heap when the scene word is clear.
void CScene_vfn_6()
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,16u); w114::save(f,8u,17u);
    w114::save(f,0x10u,18u); w114::save(f,0x18u,31u);
    ensure321();
#if GA2_FAMILY_IS(A)
    constexpr uint32_t word=0xacu;
#else
    constexpr uint32_t word=0xb0u;
#endif
    uint32_t p=load<uint32_t>(framework321[GA2_DISC]);
    if(load<uint32_t>(p+word)!=0u) return;
    const uint32_t size=Common_GetConst600000();
    ensure321();
    p=load<uint32_t>(framework321[GA2_DISC]);
    (void)Common_ResizeTextureHeap_C00298(gptr<void>(p),sx321(size));
}

// orig zettai 0x103550, mugen-1 0x1035b0, mugen-2 0x1035d8, eigou-1 0x1035b0, eigou-2 0x1035b0; cluster C00052
// Dispatch the pending scene state, drain completed entries and update the next queued scene.
void CSceneControl_vfn_9(gptr<void> self,float dt)
{
    ::ga2::GuestFrame f(0x70u);
    w114::save(f,0x30u,16u); w114::save(f,0x38u,17u);
    w114::save(f,0x40u,18u); w114::save(f,0x48u,19u);
    w114::save(f,0x50u,20u); w114::save(f,0x58u,21u); w114::save(f,0x60u,31u);
    auto *ctx=::ga2::g_env.ctx;
    const float old=ctx->f[20];
    store<uint32_t>(f.addr()+0x68u,::ga2::bitsOfFloat(old));
    ctx->f[20]=dt;
    const uint32_t p=self.addr, q=p+0x14u;
    uint32_t state=load<uint32_t>(p+4u);
    while(state!=0u) {
        store<uint32_t>(p+4u,0u);
        if(state==1u || state==2u) {
            if(state==1u) {
                (void)Axl_WaitPacketSlot_C04591(0u);
                (void)sceGsSyncPath(0u);
                uint32_t e=load<uint32_t>(p+0x34u)+0x60u;
                (void)::ga2::call<void(gptr<void>)>(load<uint32_t>(e+4u),gptr<void>(adjusted321(p,e)));
                (void)Common_ExpireDelayedRecords_C00019(gptr<void>(kData_Obj_DelayedRecords_t205),0);
                if(load<uint32_t>(p+0x10u)!=0u) {
                    ensure321();
                    (void)Common_ResizeTextureHeap_C00298(gptr<void>(load<uint32_t>(framework321[GA2_DISC])),0u);
                }
            }
            const uint32_t e=load<uint32_t>(p+0x34u)+0x68u;
            const uint32_t a1=load<uint32_t>(p+8u), a3=load<uint32_t>(p+0xcu);
            (void)::ga2::call<void(gptr<void>,uint32_t,uint32_t,uint32_t)>(
                load<uint32_t>(e+4u),gptr<void>(adjusted321(p,e)),a1,state,a3);
        } else if(state==3u) {
            (void)Axl_WaitPacketSlot_C04591(0u);
            (void)sceGsSyncPath(0u);
            uint32_t end=load<uint32_t>(q+8u);
            uint32_t object=load<uint32_t>(end-8u);
            store<uint32_t>(f.addr(),end);
            if(object!=0u) {
                uint32_t e=method321(object,0x38u);
                (void)::ga2::call<void(gptr<void>,uint32_t)>(load<uint32_t>(e+4u),gptr<void>(adjusted321(object,e)),3u);
            }
            end=load<uint32_t>(q+8u)-8u;
            store<uint32_t>(q+8u,end);
            (void)Common_ExpireDelayedRecords_C00019(gptr<void>(kData_Obj_DelayedRecords_t205),0);
            if(load<uint32_t>(q+4u)!=load<uint32_t>(q+8u)) {
                end=load<uint32_t>(q+8u);
                object=load<uint32_t>(end-8u);
                store<uint32_t>(f.addr()+0x10u,end);
                uint32_t e=method321(object,0x20u);
                (void)::ga2::call<void(gptr<void>,uint32_t)>(load<uint32_t>(e+4u),gptr<void>(adjusted321(object,e)),load<uint32_t>(p+0xcu));
            }
        }
        state=load<uint32_t>(p+4u);
    }
    const uint32_t begin=load<uint32_t>(q+4u), end=load<uint32_t>(q+8u);
    if(begin!=end) {
        const uint32_t object=load<uint32_t>(end-8u);
        store<uint32_t>(f.addr()+0x20u,end);
        const uint32_t e=method321(object,0x10u);
        (void)::ga2::call<void(gptr<void>,uint32_t,float)>(load<uint32_t>(e+4u),gptr<void>(adjusted321(object,e)),object,ctx->f[20]);
    }
    ctx->f[20]=::ga2::floatFromBits(load<uint32_t>(f.addr()+0x68u));
}

// orig zettai 0x12d6c8, mugen-1 0x12df40, mugen-2 0x12dd88, eigou-1 0x12e0a0, eigou-2 0x12df40; cluster C00790
// Unpack the callback word into the object address and signed index.
void C00790(uint64_t arg,uint64_t packed)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,31u);
    C00784(gptr<void>(static_cast<uint32_t>(packed)),arg,
           static_cast<uint32_t>(static_cast<int32_t>(packed>>32)));
}

// orig zettai 0x127338, mugen-1 0x127528, mugen-2 0x1273b8, eigou-1 0x127670, eigou-2 0x127528; cluster C00675
// Allocate an aligned file buffer and publish its data, count and byte extent.
uint32_t C00675(gptr<const char> path)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,16u); w114::save(f,8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,31u);
    const uint32_t rec=C00059(0x10u).addr, slot=fileSlot321[GA2_DISC];
    store<uint32_t>(rec,0u); store<uint32_t>(rec+4u,0u);
    store<uint32_t>(slot,rec);
    const uint32_t size=static_cast<uint32_t>(C00153(path));
    uint32_t n=size+63u;
    if(static_cast<int32_t>(n)<0) n=size+126u;
    n=static_cast<uint32_t>(static_cast<int32_t>(n)>>6)<<6;
    const uint32_t name=fileName321[GA2_DISC];
    const uint32_t data=C00022(gptr<void>(kData_Obj_DefaultHeap),sx321(n),64u,
                               gptr<const char>(name),gptr<const char>(name+0x10u),0x5eu).addr;
    store<uint32_t>(rec+4u,data);
    (void)Common_ReadPath_C00151(path,gptr<void>(data),static_cast<int64_t>(static_cast<int32_t>(n)));
    const uint32_t ptr=load<uint32_t>(rec+4u);
    store<uint32_t>(rec,load<uint32_t>(ptr+4u));
    const uint32_t count=load<uint32_t>(ptr+8u);
    store<uint32_t>(rec+8u,count); store<uint32_t>(rec+0xcu,count*4u+4u);
    return 1u;
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x133140, mugen-2 0x133800; cluster C06719
// Load the named bank and dispatch each keyed record.
void C06719(gptr<void> self)
{
    ::ga2::GuestFrame f(0xb0u);
    w114::save(f,0x80u,16u); w114::save(f,0x88u,17u); w114::save(f,0x90u,18u);
    w114::save(f,0x98u,19u); w114::save(f,0xa0u,20u); w114::save(f,0xa8u,31u);
    if(load<uint8_t>(self.addr)==0u) return;
    (void)Libc_strcpy(gptr<char>(f.addr()),gptr<const char>(self.addr));
    Common_ResetRanges84And94Elem10(gptr<void>(self.addr));
    C06717(self,gptr<const char>(f.addr()));
    (void)Common_GetScreamBank_C00890();
    int32_t key=Common_FindKeyedListObject_C00921();
    while(key!=0) {
        const uint32_t bank=Common_GetScreamBank_C00890().addr;
        const int32_t index=Common_LookupKeyedSlotWord20_C00922(sx321(bank),sx321(static_cast<uint32_t>(key)));
        const uint32_t i=static_cast<uint32_t>(index)-1u;
        const uint32_t begin=load<uint32_t>(self.addr+0x94u), end=load<uint32_t>(self.addr+0x98u);
        if(static_cast<int32_t>(i)>=0 && i<static_cast<uint32_t>(static_cast<int32_t>(end-begin)>>3)) {
            const uint32_t row=begin+i*8u;
            const int32_t id=load<int16_t>(row+6u);
            const uint32_t flag=load<uint16_t>(row)&1u;
            const uint32_t base=load<uint32_t>(self.addr+0x84u)+static_cast<uint32_t>(id)*16u;
            const uint32_t b=Common_GetScreamBank_C00890().addr;
            auto *ctx=::ga2::g_env.ctx;
            ctx->f[15]=load<float>(base+12u); ctx->f[12]=load<float>(base);
            ctx->f[13]=load<float>(base+4u); ctx->f[14]=load<float>(base+8u);
            // The delay slot sets a2 before the helper forwards the flag in a1.
            ::ga2::abi::setScalarReg(ctx->r[6], static_cast<uint64_t>(flag));
            (void)Common_CallKeyedSlotObject_C00923(sx321(b),sx321(static_cast<uint32_t>(key)),flag);
        }
        const uint32_t b=Common_GetScreamBank_C00890().addr;
        key=Common_FindKeyedObject_C00861(sx321(b),sx321(static_cast<uint32_t>(key)));
    }
}
#endif
GA2_END_DISC_NS
