// t216: the start of a movie's sound and video streams, the recognition of a stream file's first bytes and the queued
// stream request. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00243948, mugen-1 0x0025d548, mugen-2 0x002453f8, eigou-1 0x0026a250, eigou-2 0x0025e5b8; cluster C05015
// Starts the movie object's streams: the product record and the IPU stream, with sound (+0x19c) also the sound driver
// and its stream, then the demultiplexer's callbacks (video, and sound when enabled). Returns 1. Frame 0x20: s0 at +0,
// s1 at +8, ra at +0x10. eigou-1 has four more bytes before the fields +0x78..+0x8c.
int32_t Common_StartMovieStreams_C05015()
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kProduct = 0x88u, kBase = 0x80u, kTags = 0x7cu, kRingSize = 0x84u, kData = 0x88u, kFrames = 0x90u;
#else
    constexpr uint32_t kProduct = 0x84u, kBase = 0x7cu, kTags = 0x78u, kRingSize = 0x80u, kData = 0x84u, kFrames = 0x8cu;
#endif
    const uint32_t movie = kData_Obj_Movie_t216;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    Game_InitProductRecord_C05091(gptr<void>(load<uint32_t>(movie + kProduct)), load<int32_t>(movie + 0x1bcu),
                                  load<int32_t>(movie + 0x1b8u));
    (void)Game_ClearAndInitIpuStream_C05097(gptr<void>(movie + 0xc0u), load<uint32_t>(movie + kBase),
                                            load<uint32_t>(movie + kTags), load<uint32_t>(movie + 0x1c0u));
    if (load<uint32_t>(movie + 0x19cu) != 0u)
    {
        (void)sceSdRemoteInit();
        if (load<uint32_t>(movie - 0x18u) == 1u)
            // only a0..a2 are set: the other argument registers go along as they are
            (void)sceSdRemote(1u, 0x8000u, 0u, w114::reg(7u), w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));
        const uint32_t size = load<uint32_t>(movie + 0x1b4u);
        (void)Game_SoundStreamInit_C05060(gptr<void>(movie + 0x118u), load<uint32_t>(movie + kRingSize), size << 1, size);
    }
    const gptr<void> demux(movie + 8u);
    (void)sceMpegAddStrCallback(demux, 0u, 0u, kAddr_Common_RingWritePending_C05049, load<uint32_t>(movie + kData));
    if (load<uint32_t>(movie + 0x19cu) != 0u)
        (void)sceMpegAddStrCallback(demux, 2u, 0u, kAddr_Common_FeedRingFromSegment_C05050, load<uint32_t>(movie + kData));
    const uint32_t frames = load<uint32_t>(movie + kFrames);
    store<uint32_t>(movie + 0x1b0u, 1u);
    store<uint32_t>(movie + 0x194u, frames);
    store<uint32_t>(movie + 0x190u, frames);
    return 1;
}

// orig zettai 0x00247bc0, mugen-1 0x002617c0, mugen-2 0x00249670, eigou-1 0x0026e538, eigou-2 0x00262830; cluster C05118
// Reads the head of the file `path` to `dest` and recognises it: 00 00 01 BA gives 1, 00 00 01 B3 gives 2, anything else
// 0. Frame 0x20: the size word at +0, s0 at +0x10, ra at +0x18.
int32_t Common_ProbeStreamHeader_C05118(gptr<const char> path, uint32_t dest)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    (void)Common_ReadFileHead_C05117(path, dest, gptr<uint32_t>(frame.addr()));
    store<uint32_t>(frame.addr(), 0u);
    store<uint32_t>(frame.addr(), 4u);
    if (load<uint8_t>(dest) != 0u || load<uint8_t>(dest + 1u) != 0u || load<uint8_t>(dest + 2u) != 1u)
        return 0;
    const uint32_t code = load<uint8_t>(dest + 3u);
    if (code == 0xbau)
        return 1;
    return code == 0xb3u ? 2 : 0;
}

// orig zettai 0x0021a9c0, mugen-1 0x002341f0, mugen-2 0x0021c470, eigou-1 0x00240ef0, eigou-2 0x00235260; cluster C04449
// Loads a file into the object's buffer (+0x94, capacity +0x98). Without `deferred` the request is made at once (state
// +0x9c = 2, or 3 on failure); with it a record of the pool is filled in (state 1). Returns 1 when the request was made.
// Frame 0x40: the tag at +0, s0..s4 at +0x10..+0x30, ra at +0x38.
int32_t Axl_MsRequestLoad_C04449(gptr<void> self, gptr<const void> source, uint64_t size, gptr<const char> path,
                                 uint64_t count, uint64_t offset, uint64_t deferred)
{
    ::ga2::GuestFrame frame(0x40u);
    for (uint32_t i = 0; i < 5u; ++i)
        w114::save(frame, 0x10u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x38u, w114::kRa);
    const uint32_t object = self.addr;
    if (static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(object + 0x98u))) < size)
        return 0;
    (void)Libc_memcpy(gptr<void>(load<uint32_t>(object + 0x94u)), source, static_cast<uint32_t>(size));
    if (deferred == 0u)
    {
        if (Axl_MsMakeRequest_C04428(self, path, static_cast<uint32_t>(count), offset) == 0)
        {
            store<uint32_t>(object + 0x9cu, 3u);
            return 0;
        }
        store<uint32_t>(object + 0x9cu, 2u);
        return 1;
    }
    if (Libc_strlen(path) >= 0x80u)
        return 0;
    const uint32_t record =
        Axl_TakeRingRecordRetag_C04920(gptr<void>(kData_Ptr_LoadPool_t216), gptr<uint32_t>(frame.addr())).addr;
    if (record == 0u)
        return 0;
    store<uint32_t>(object + 0x9cu, 1u);
    const uint32_t tag = load<uint32_t>(kData_Word_LoadTag_t216);
    store<uint32_t>(record, 1u);
    store<uint32_t>(record + 4u, 4u);
    store<uint32_t>(record + 0x10u, object);
    store<uint32_t>(record + 0x11cu, static_cast<uint32_t>(count));
    store<uint32_t>(record + 0x120u, static_cast<uint32_t>(offset));
    store<uint32_t>(record + 8u, tag);
    store<uint32_t>(record + 0xcu, 0u);
    store<uint32_t>(record + 0x94u, 0u);
    store<uint32_t>(record + 0x98u, 0u);
    store<uint8_t>(record + 0x14u, 0u);
    (void)Libc_strcpy(gptr<char>(record + 0x9cu), path);
    return 1;
}
GA2_END_DISC_NS
