// _decodeOrSkipField: field decode state machine and optional MPEG callback.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;


namespace {
uint64_t reg755(unsigned number)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number]));
}

uint64_t signExtend32_755(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
}

// orig zettai 0x24eac0, mugen-1 0x2686c0, mugen-2 0x250570,
// eigou-1 0x275438, eigou-2 0x269730; cluster C05246
// SDK symbol _decodeOrSkipField.
int32_t _decodeOrSkipField(gptr<void> mpeg,int32_t a,int32_t b)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame,0x20u,w114::kS0);
    w114::save(frame,0x30u,w114::kS1);
    w114::save(frame,0x40u,w114::kS2);
    w114::save(frame,0x50u,w114::kS3);
    w114::save(frame,0x60u,w114::kS4);
    w114::save(frame,0x70u,w114::kRa);

    const uint32_t p=mpeg.addr;
    const uint32_t dec=load<uint32_t>(p+0x40u);
    int32_t callbackId=0;
    int32_t callbackResult=std::bit_cast<int32_t>(static_cast<uint32_t>(reg755(w114::kS4)));

    // This store is in the beq delay slot and executes for every input b.
    store<uint32_t>(dec+0x130u,0u);
    callbackId=(b==-1 || a<b)?1:0;

    if(load<uint32_t>(dec+0x08u)==0u) {
        store<uint32_t>(p+0x08u,0u);
        store<uint32_t>(dec+0x08u,1u);
    }

    const int32_t updated=Mpeg_updateRefImage(gptr<void>(dec),0);
    if(updated!=0 && callbackId!=0)
        (void)_decPicture(gptr<void>(dec));

    if(load<uint32_t>(dec+0x878u)!=0u)
        return 0;

    store<uint32_t>(dec+0x130u,1u);
    const int32_t next=_sceMpegNextHeader(gptr<void>(dec));
    if(next==0) {
        (void)_sceMpegFlush(mpeg);
        store<uint32_t>(dec,1u);
        return 0;
    }

    const int32_t expected=(next^1)!=0?1:2;
    if(static_cast<int32_t>(load<uint32_t>(dec+0x184u))!=expected)
        return -1;

    const int32_t kept=Mpeg_updateRefImage(gptr<void>(dec),1);
    if(kept==0)
        callbackResult=0;
    else if(callbackId!=0 && _decPicture(gptr<void>(dec))!=0)
        callbackResult=1;

    if(load<uint32_t>(dec+0x878u)!=0u)
        return 0;

    const int32_t count=static_cast<int32_t>(load<uint32_t>(dec+0x128u));
    const uint64_t flag=signExtend32_755(load<uint32_t>(dec+0x04u));
    (void)Sce_MpegOutputFrame_C05273(gptr<void>(dec),static_cast<int64_t>(count),flag);
    store<uint32_t>(dec+0x130u,0u);
    store<uint32_t>(p+0x08u,load<uint32_t>(dec+0x128u)-load<uint32_t>(dec+0xc0u));
    store<uint32_t>(dec+0x128u,load<uint32_t>(dec+0x128u)+1u);
    store<uint32_t>(dec+0x04u,load<uint32_t>(dec+0x04u)+1u);

    if(callbackId==0 || mpeg.addr==0u)
        return callbackResult;
    const uint32_t callbackOwner=load<uint32_t>(p+0x40u);
    if(callbackOwner==0u)
        return callbackResult;
    const uint32_t callback=load<uint32_t>(callbackOwner+0x18u);
    if(callback==0u)
        return callbackResult;

    const uint32_t callbackGp=load<uint32_t>(callbackOwner+0x20u);
    const uint32_t callbackArg=load<uint32_t>(callbackOwner+0x1cu);
    store<uint32_t>(frame.addr(),1u);
    {
        ::ga2::GpScope gp(callbackGp);
        (void)::ga2::call<void(gptr<void>,gptr<int32_t>,int32_t)>(
            callback,mpeg,frame.ptr<int32_t>(),std::bit_cast<int32_t>(callbackArg));
    }
    return callbackResult;
}

GA2_END_DISC_NS
