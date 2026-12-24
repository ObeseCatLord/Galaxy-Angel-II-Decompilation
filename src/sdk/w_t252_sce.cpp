// t252: libmpeg error, libkernel interrupt calls, and file service and module load wrappers.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include <cstdint>
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace {
uint64_t sx252(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}
// orig zettai 0x2703a0, mugen-1 0x28bfa0, mugen-2 0x271e60, eigou-1 0x298d20, eigou-2 0x28d020; cluster C05817
// The sync is the delay instruction of jal.
int32_t iEnableIntc(uint64_t cause) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    ::ga2::cop0::sync();
    return _iEnableIntc(cause);
}
// orig zettai 0x2703c0, mugen-1 0x28bfc0, mugen-2 0x271e80, eigou-1 0x298d40, eigou-2 0x28d040; cluster C05818
// The sync is the delay instruction of jal.
int32_t iDisableIntc(uint64_t cause) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    ::ga2::cop0::sync();
    return _iDisableIntc(cause);
}
// orig zettai 0x2703e0, mugen-1 0x28bfe0, mugen-2 0x271ea0, eigou-1 0x298d60, eigou-2 0x28d060; cluster C05819
// The sync is the delay instruction of jal.
int32_t iEnableDmac(uint64_t cause) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    ::ga2::cop0::sync();
    return _iEnableDmac(cause);
}
// orig zettai 0x270400, mugen-1 0x28c000, mugen-2 0x271ec0, eigou-1 0x298d80, eigou-2 0x28d080; cluster C05820
// The sync is the delay instruction of jal.
int32_t iDisableDmac(uint64_t cause) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    ::ga2::cop0::sync();
    return _iDisableDmac(cause);
}
// orig zettai 0x257d20, mugen-1 0x271920, mugen-2 0x2597d0, eigou-1 0x27e6a0, eigou-2 0x272990; cluster C05324
// Tail call to _sceMpegError with the first of the two error strings.
uint64_t Sce_MpegUnknownExtension_C05324(uint64_t mpeg, uint64_t, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7) {
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t message = 0x2ee960u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t message = 0x30c100u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t message = 0x2f0600u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t message = 0x31a970u;
#else
    constexpr uint32_t message = 0x30d590u;
#endif
    return _sceMpegError(mpeg, sx252(message), a2, a3, a4, a5, a6, a7);
}
// orig zettai 0x275b08, mugen-1 0x291708, mugen-2 0x2775c8, eigou-1 0x29e488, eigou-2 0x292788; cluster C05907
// File service command 6.
int32_t sceRemove(gptr<const char> name) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return _sceCallCode(name, 6u);
}
// orig zettai 0x275ce0, mugen-1 0x2918e0, mugen-2 0x2777a0, eigou-1 0x29e660, eigou-2 0x292960; cluster C05909
// File service command 8.
int32_t sceRmdir(gptr<const char> name) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return _sceCallCode(name, 8u);
}
// orig zettai 0x2760b0, mugen-1 0x291cb0, mugen-2 0x277b70, eigou-1 0x29ea30, eigou-2 0x292d30; cluster C05912
// File service command 16.
int32_t sceDelDrv(gptr<const char> name) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return _sceCallCode(name, 16u);
}
// orig zettai 0x276a68, mugen-1 0x292668, mugen-2 0x278528, eigou-1 0x29f3e8, eigou-2 0x2936e8; cluster C05919
// File service command 18.
int32_t sceUmount(gptr<const char> name) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return _sceCallCode(name, 18u);
}
// orig zettai 0x276eb8, mugen-1 0x292ab8, mugen-2 0x278978, eigou-1 0x29f838, eigou-2 0x293b38; cluster C05922
// File service command 21.
int32_t Sce_FileCode15_C05922(gptr<const char> name) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return _sceCallCode(name, 21u);
}
// orig zettai 0x278480, mugen-1 0x294080, mugen-2 0x279f40, eigou-1 0x2a0e00, eigou-2 0x295100; cluster C05946
// Supply the stack word for the result of the module load.
int32_t sceSifLoadModuleBuffer(uint32_t address, int64_t argLength, gptr<const void> args) {
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    return _sceSifLoadModuleBuffer(address, argLength, args, gptr<int32_t>(frame.addr()));
}
// orig zettai 0x2784a0, mugen-1 0x2940a0, mugen-2 0x279f60, eigou-1 0x2a0e20, eigou-2 0x295120; cluster C05947
// Forward the result pointer supplied by the caller.
int32_t Sce_LoadModuleBufferResult_C05947(uint32_t address, int64_t argLength, gptr<const void> args, gptr<int32_t> result) {
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return _sceSifLoadModuleBuffer(address, argLength, args, result);
}
GA2_END_DISC_NS
