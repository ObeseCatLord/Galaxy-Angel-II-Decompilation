#include "ga2gen.h"

#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI)
namespace {
void copyRecordBlockZ(gptr<void> dst, gptr<const void> src) {
    for (uint32_t off = 0; off < 0x134u; ++off)
        store<uint8_t>(dst.addr + off, load<uint8_t>(src.addr + off));
}
void keyedTextZ(gptr<void> self, uint32_t first, uint32_t second, uint32_t text) {
    Game_SetKeyedTextStateDefault(self, first, second, gptr<const char>(text));
}
uint32_t sceneObjectZ() {
    constexpr uint32_t sceneSlot = 0x2D3BE8u;
    uint32_t scene = load<uint32_t>(sceneSlot);
    if (scene == 0u) {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot, scene);
    }
    return scene;
}
uint32_t nestedSelectorZ(uint32_t selector) {
    // Decoded equivalent of both local five-entry switches: entries 0 and 1
    // select zero; entries 2, 3, 4 select 3, 2, 1.
    switch (selector) {
    case 2u: return 3u;
    case 3u: return 2u;
    case 4u: return 1u;
    default: return 0u;
    }
}
int32_t remainderCheckedZ(int32_t dividend, int32_t divisor, uint32_t branchPc) {
    if (divisor == 0) {
        if (auto *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime) {
            ctx->lo = dividend < 0 ? 1u : UINT64_MAX;
            ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(dividend));
            const uint32_t savedPc = ctx->pc;
            ctx->branch_pc = branchPc;
            ctx->pc = branchPc + 4u;
            ctx->in_delay_slot = true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->in_delay_slot = false;
            ctx->pc = savedPc;
        }
        return dividend;
    }
    if (divisor == -1) return 0;
    return dividend % divisor;
}
}

// orig zettai 0x151840; cluster C01349
// Zettai's save/load scene transition and keyed-object dispatcher.
void C01349(gptr<void> self) {
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t obj = self.addr;
    w114::save(frame, 0x10u, 16u);
    w114::save(frame, 0x18u, 17u);
    w114::save(frame, 0x20u, 18u);
    w114::save(frame, 0x28u, 19u);
    w114::save(frame, 0x30u, 31u);

    // Entry state 1 performs the per-frame update and returns. Other nonzero
    // entry states return without touching the scene object.
    const uint32_t entryState = load<uint32_t>(obj + 0xCF0u);
    if (entryState == 1u) {
        Game_UpdateCgAndMusic_C01348(self);
        return;
    }
    if (entryState != 0u) return;

    // Lazily construct the framework singleton, then poll the card state.
    constexpr uint32_t frameworkSlot = 0x2D3BE4u;
    uint32_t framework = load<uint32_t>(frameworkSlot);
    if (framework == 0u) {
        framework = C00059(0xC8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot, framework);
    }
    const uint32_t sceneObjects = Common_ElementAddr50(gptr<void>(framework), 0).addr;
    const uint32_t polledState = static_cast<uint32_t>(Common_PollMemoryCard_C00951());
    const uint32_t previousState = load<uint32_t>(obj + 0xCF8u);
    store<uint32_t>(obj + 0xCF8u, polledState);

    if (polledState == 8u && Common_DispatchKeyToObjects_C00361(gptr<void>(sceneObjects), 6) != 0) {
        Common_ClearTwoWords();
        Game_ResetCgSlotStateBig_C01380(self);
        store<uint32_t>(obj + 0xCF0u, 3u);
        Common_C00842(5);
        return;
    }

    const bool stateChanged = previousState != polledState;
    switch (polledState) {
    case 0u:
    case 1u: {
        if (polledState == 1u) {
            Game_ResetCgSlotStateBig_C01380(self);
            Common_ClearTwoWords();
        }
        const uint32_t mode = load<uint32_t>(obj + 0xCF4u);
        store<uint32_t>(obj + 0xCF0u,
                        (mode == 3u || mode == 4u) ? 1u : 3u);
        break;
    }
    case 2u:
        if (stateChanged) Game_SetKeyedTextStateDefault(self, 3, 1, gptr<const char>(0x2DE2B8u));
        break;
    case 3u:
        if (stateChanged) Game_SetKeyedTextStateDefault(self, 3, 2, gptr<const char>(0x2DE2F8u));
        break;
    case 4u:
        if (stateChanged) Game_SetKeyedTextStateDefault(self, 3, 0x20, gptr<const char>(0x2DE680u));
        break;
    case 5u:
        if (stateChanged) Game_SetKeyedTextStateDefault(self, 3, 0x21, gptr<const char>(0x2DE660u));
        break;
    case 6u:
        if (Common_WordsEqual_2bcabc_2bce74() != 0u) {
            const uint32_t scene = sceneObjectZ();
            copyRecordBlockZ(gptr<void>(load<uint32_t>(scene + 0x1Cu)),
                             gptr<const void>(load<uint32_t>(obj + 0xA54u)));
            store<uint32_t>(0x2BCFB0u, 1u);
        }
        Game_ResetCgSlotStateBig_C01380(self);
        Common_ClearTwoWords();
        store<uint32_t>(obj + 0xCF0u, 3u);
        [[fallthrough]];
    case 0x18u:
        if (stateChanged) {
            const uint32_t text = load<uint32_t>(obj + 0xCF4u) == 3u ? 0x13u : 0x17u;
            Game_SetKeyedTextStateDefault(self, 0, text, gptr<const char>(0x2DE368u));
        }
        break;
    case 7u:
        if (stateChanged) keyedTextZ(self, 0, 0, 0x2DE338u);
        break;
    case 8u: {
        if (stateChanged) {
            if (Common_WordsEqual_2bcabc_2bce74() != 0u) store<uint32_t>(0x2BCFB0u, 1u);
            Game_ResetCgSlotStateBig_C01380(self);
            store<uint32_t>(obj + 0xD0Cu, 1u);
        }
        if (load<uint32_t>(obj + 0xD0Cu) == 0u) {
            break;
        }
        bool editActivated = false;
        if (load<uint32_t>(obj + 0xD08u) == 0u) {
            const uint32_t modeBefore = load<uint32_t>(obj + 0xCF4u);
            const int32_t countBefore = static_cast<int32_t>(load<uint32_t>(obj + 0xD04u));
            if (modeBefore == 1u && countBefore > 0 &&
                Common_AnyChildVfn20ByIndex_C00363(gptr<void>(sceneObjects), 4) != 0) {
                store<uint32_t>(obj + 0xD08u, 1u);
                Game_UpdateEntryObjects_C01346(self, 0);
                Common_C00842(0);
                editActivated = true;
            }
        } else {
            if (Common_AnyChildVfn20ByIndex_C00363(gptr<void>(sceneObjects), 3) != 0) {
                store<uint32_t>(obj + 0xD08u, 0u);
                Game_UpdateEntryObjects_C01346(self, 0);
                Common_C00842(0);
            }
            if (Common_AnyChildVfn20ByIndex_C00363(gptr<void>(sceneObjects), 1) != 0) {
                const int32_t pageCount = static_cast<int32_t>(load<uint32_t>(obj + 0xD04u));
                const int32_t page = static_cast<int32_t>(load<uint32_t>(obj + 0xD00u));
                const int32_t numerator = static_cast<int32_t>(
                    static_cast<uint32_t>(page) + static_cast<uint32_t>(pageCount) - 1u);
                store<uint32_t>(obj + 0xD00u,
                    static_cast<uint32_t>(remainderCheckedZ(numerator, pageCount, 0x151FDCu)));
                Game_UpdateEntryObjects_C01346(self, 1);
                Common_C00842(0);
            }
            if (Common_AnyChildVfn20ByIndex_C00363(gptr<void>(sceneObjects), 2) != 0) {
                const int32_t pageCount = static_cast<int32_t>(load<uint32_t>(obj + 0xD04u));
                const int32_t page = static_cast<int32_t>(load<uint32_t>(obj + 0xD00u));
                const int32_t numerator = static_cast<int32_t>(static_cast<uint32_t>(page) + 1u);
                store<uint32_t>(obj + 0xD00u,
                    static_cast<uint32_t>(remainderCheckedZ(numerator, pageCount, 0x152028u)));
                Game_UpdateEntryObjects_C01346(self, 1);
                Common_C00842(0);
            }
            const uint32_t modeAfterNav = load<uint32_t>(obj + 0xCF4u);
            const int32_t countAfterNav = static_cast<int32_t>(load<uint32_t>(obj + 0xD04u));
            if (modeAfterNav == 1u && countAfterNav > 0 &&
                Common_AnyChildVfn20ByIndex_C00363(gptr<void>(sceneObjects), 4) != 0) {
                store<uint32_t>(obj + 0xD08u, modeAfterNav);
                Game_UpdateEntryObjects_C01346(self, 0);
                Common_C00842(0);
                editActivated = true;
            }
        }
        if (!editActivated && Common_AnyChildVfn20ByIndex_C00363(gptr<void>(sceneObjects), 1) != 0) {
            const int32_t category = static_cast<int32_t>(load<uint32_t>(obj + 0xCFCu));
            const int32_t numerator = static_cast<int32_t>(static_cast<uint32_t>(category) + 5u);
            store<uint32_t>(obj + 0xCFCu,
                static_cast<uint32_t>(remainderCheckedZ(numerator, 6, 0x152090u)));
            Game_UpdateEntryObjects_C01346(self, 1);
            Common_C00842(0);
        } else if (!editActivated && Common_AnyChildVfn20ByIndex_C00363(gptr<void>(sceneObjects), 2) != 0) {
            const int32_t category = static_cast<int32_t>(load<uint32_t>(obj + 0xCFCu));
            const int32_t numerator = static_cast<int32_t>(static_cast<uint32_t>(category) + 1u);
            store<uint32_t>(obj + 0xCFCu,
                static_cast<uint32_t>(remainderCheckedZ(numerator, 6, 0x1520E0u)));
            Game_UpdateEntryObjects_C01346(self, 1);
            Common_C00842(0);
        }
        const bool confirm = Common_DispatchKeyToObjects_C00361(gptr<void>(sceneObjects), 5) != 0;
        const uint32_t modeAtConfirm = load<uint32_t>(obj + 0xCF4u);
        if (confirm && modeAtConfirm == 0u) {
            const uint32_t scene = sceneObjectZ();
            const uint32_t record = load<uint32_t>(scene + 0x1Cu);
            if (Sce_CdReadClock_C05221(gptr<void>(frame.addr())) != 0) {
                constexpr uint32_t clockOffsets[6] = {7u, 6u, 5u, 3u, 2u, 1u};
                for (uint32_t i = 0; i < 6u; ++i) {
                    const uint32_t bcd = load<uint8_t>(frame.addr() + clockOffsets[i]);
                    const uint8_t value = static_cast<uint8_t>((bcd >> 4) * 10u + (bcd & 0x0Fu));
                    store<uint8_t>(record + 0x138u + i, value);
                }
            } else {
                for (uint32_t i = 0; i < 6u; ++i)
                    store<uint8_t>(record + 0x138u + i, 0u);
            }
            const uint32_t data = load<uint32_t>(obj + 0xA60u);
            for (uint32_t i = 0; i < 0x8A14u; ++i)
                store<uint8_t>(data + i, load<uint8_t>(record + 0x134u + i));
            C01345();
            if (Common_WordsEqual_2bcabc_2bce74() != 0u)
                Game_MergeSceneRecordFlags(gptr<uint32_t>(load<uint32_t>(sceneObjectZ() + 0x1Cu)),
                                           gptr<const uint32_t>(load<uint32_t>(obj + 0xA54u)));
            const uint32_t header = load<uint32_t>(sceneObjectZ() + 0x1Cu);
            store<uint32_t>(header, load<uint32_t>(obj + 0xCFCu));
            copyRecordBlockZ(gptr<void>(load<uint32_t>(obj + 0xA58u)), gptr<const void>(header));
            Common_SealTwoBuffers_C00962(load<uint32_t>(obj + 0xCFCu), gptr<void>(load<uint32_t>(obj + 0xA60u)),
                                          gptr<void>(load<uint32_t>(obj + 0xA58u)));
            store<uint32_t>(obj + 0xD0Cu, 0u);
        } else if (confirm && modeAtConfirm != 0u) {
            const uint32_t category = load<uint32_t>(obj + 0xCFCu);
            const uint32_t firstSelector = load<uint32_t>(obj + 0xA98u + category * 0x30u);
            if (nestedSelectorZ(firstSelector) == 2u) {
                if (load<uint32_t>(obj + 0xD08u) == 0u) {
                    Common_SetWord2bcac0To6();
                    store<uint32_t>(obj + 0xD0Cu, 0u);
                } else {
                    const uint32_t secondSelector = load<uint32_t>(obj + 0xA98u + category * 0x30u);
                    if (nestedSelectorZ(secondSelector) == 2u) {
                        const int32_t page = static_cast<int32_t>(load<uint32_t>(obj + 0xD00u));
                        const int32_t adjusted = page < 0 ? page + 3 : page;
                        const int64_t wideAdjusted = adjusted;
                        const int32_t quarter = adjusted < 0
                            ? static_cast<int32_t>(-((-wideAdjusted + 3) / 4))
                            : adjusted / 4;
                        const int32_t slot = page - quarter * 4 + 1;
                        const int32_t ordinal = quarter + 1;
                        bool recordMatches = quarter == 0 && slot == ordinal;
                        if (!recordMatches) {
                            const uint32_t records = load<uint32_t>(obj + 0xA8Cu + category * 0x30u);
                            const uint32_t record = records + 0x5C3Cu +
                                static_cast<uint32_t>(page) * 292u;
                            recordMatches = load<int16_t>(record + 4u) == ordinal &&
                                            load<int16_t>(record + 6u) == slot;
                        }
                        if (recordMatches) {
                            Common_SetWord2bcac0To6();
                            store<uint32_t>(obj + 0xD0Cu, 0u);
                        }
                    }
                }
            }
        }
        break;
    }
    case 9u:
        if (stateChanged) keyedTextZ(self, 2, 3, 0x2DE1F0u);
        break;
    case 0xAu:
        if (stateChanged) keyedTextZ(self, 2, 5, 0x2DE278u);
        break;
    case 0xBu:
        if (stateChanged) keyedTextZ(self, 0, 0x0B, 0x2DE358u);
        break;
    case 0xCu:
        if (stateChanged) keyedTextZ(self, 2, 0x0D, 0x2DE240u);
        break;
    case 0xDu:
        if (stateChanged) {
            if (load<uint32_t>(obj + 0xCF4u) == 0u)
                keyedTextZ(self, 2, 4, 0x2DE218u);
            else
                keyedTextZ(self, 2, 0x0D, 0x2DE240u);
        }
        break;
    case 0xEu:
        if (stateChanged) {
            if (load<uint32_t>(obj + 0xD08u) != 0u)
                keyedTextZ(self, 3, 0x10, 0x2DE500u);
            else
                keyedTextZ(self, 3, 0x0F, 0x2DE528u);
        }
        break;
    case 0xFu:
        if (stateChanged) keyedTextZ(self, 3, 6, 0x2DE548u);
        break;
    case 0x10u:
        if (stateChanged) keyedTextZ(self, 3, 7, 0x2DE568u);
        break;
    case 0x11u:
        if (stateChanged) keyedTextZ(self, 3, 8, 0x2DE588u);
        break;
    case 0x12u:
        if (stateChanged) keyedTextZ(self, 2, 0x0C, 0x2DE5A8u);
        break;
    case 0x13u:
        if (stateChanged) keyedTextZ(self, 0, 9, 0x2DE5C0u);
        break;
    case 0x14u:
        if (stateChanged) keyedTextZ(self, 2, 0x0A, 0x2DE5D8u);
        break;
    case 0x15u:
        if (Common_WordsEqual_2bcabc_2bce74() != 0u) {
            const uint32_t scene = sceneObjectZ();
            Game_MergeSceneRecordFlags(gptr<uint32_t>(load<uint32_t>(scene + 0x1Cu)),
                   gptr<const uint32_t>(load<uint32_t>(obj + 0xA54u)));
        }
        Game_ResetCgSlotStateBig_C01380(self);
        Common_ClearTwoWords();
        store<uint32_t>(obj + 0xCF0u, 2u);
        Common_C00842(6);
        break;
    case 0x16u:
        break;
    case 0x17u: {
        if (!stateChanged) break;
        C01345();
        if (Common_WordsEqual_2bcabc_2bce74() != 0u) {
            const uint32_t scene = sceneObjectZ();
            Game_MergeSceneRecordFlags(gptr<uint32_t>(load<uint32_t>(scene + 0x1Cu)),
                   gptr<const uint32_t>(load<uint32_t>(obj + 0xA54u)));
        }
        Game_UpdateSceneFlags_C01344(self);
        const uint32_t scene = sceneObjectZ();
        copyRecordBlockZ(gptr<void>(load<uint32_t>(obj + 0xA58u)),
                         gptr<const void>(load<uint32_t>(scene + 0x1Cu)));
        Common_C00964();
        break;
    }
    case 0x19u:
        if (stateChanged) {
            const uint32_t second = load<uint32_t>(obj + 0xCF4u) == 3u ? 0x12u : 0x16u;
            keyedTextZ(self, 3, second, 0x2DE428u);
        }
        break;
    case 0x1Au:
        if (stateChanged) keyedTextZ(self, 2, 5, 0x2DE470u);
        break;
    case 0x1Bu:
        if (stateChanged) {
            const bool modeThree = load<uint32_t>(obj + 0xCF4u) == 3u;
            Game_SetKeyedTextState(self, 3, modeThree ? 0x11 : 0x15, 4, 3, 1,
                   gptr<const char>(0x2DE4B8u));
        }
        break;
    case 0x1Cu:
        if (stateChanged)
            Game_SetKeyedTextState(self, 3, 0x1A, 3, 4, 0, gptr<const char>(0x2DE3F8u));
        break;
    case 0x1Du:
        if (stateChanged) keyedTextZ(self, 3, 0x19, 0x2DE3C0u);
        break;
    case 0x1Eu:
    case 0x1Fu:
        if (stateChanged) {
            const uint32_t second = load<uint32_t>(obj + 0xCF4u) == 3u ? 0x14u : 0x18u;
            keyedTextZ(self, 3, second, 0x2DE388u);
        }
        break;
    case 0x20u:
        store<uint32_t>(0x2BCFB0u, 1u);
        Game_ResetCgSlotStateBig_C01380(self);
        Common_ClearTwoWords();
        store<uint32_t>(obj + 0xCF0u, 1u);
        break;
    case 0x21u:
        if (stateChanged) keyedTextZ(self, 3, 0x22, 0x2DE5F8u);
        break;
    case 0x22u:
        if (stateChanged) keyedTextZ(self, 0, 0x23, 0x2DE610u);
        break;
    case 0x23u:
        if (stateChanged) keyedTextZ(self, 2, 0x24, 0x2DE620u);
        break;
    case 0x24u:
        if (stateChanged) keyedTextZ(self, 2, 0x24, 0x2DE638u);
        break;
    default:
        break;
    }
    // Every switch exit converges at the original C01351 shared tail.
    Game_AdvanceCgChange_C01351(self);
}
#endif

GA2_END_DISC_NS

#if GA2_DISC_IS(MUGEN_1)
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t kC01349FrameM1 = 0x40u;

void saveC01349FrameM1(const ::ga2::GuestFrame &frame)
{
    w114::save(frame, 0x10u, 16u);
    w114::save(frame, 0x18u, 17u);
    w114::save(frame, 0x20u, 18u);
    w114::save(frame, 0x28u, 19u);
    w114::save(frame, 0x30u, 31u);
}

void setTextM1(gptr<void> self, int64_t k1, int64_t k2, uint32_t text)
{
    Game_SetKeyedTextStateDefault(self, k1, k2, gptr<const char>(text));
}

void setFullTextM1(gptr<void> self, int64_t k1, int64_t k2, uint32_t a3,
                   uint32_t a4, uint32_t a5, uint32_t text)
{
    Game_SetKeyedTextState(self, k1, k2, a3, a4, a5, gptr<const char>(text));
}

uint32_t sceneObjectM1()
{
    constexpr uint32_t sceneSlot = 0x2f01e8u;
    uint32_t scene = load<uint32_t>(sceneSlot);
    if (scene == 0u) {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot, scene);
    }
    return scene;
}

uint32_t nestedSelectorM1(uint32_t selector)
{
    // Both five-entry Mugen-1 tables have the same branch destinations.
    switch (selector) {
    case 2u: return 3u;
    case 3u: return 2u;
    case 4u: return 1u;
    default: return 0u;
    }
}

void copyBytesM1(uint32_t dst, uint32_t src, uint32_t bytes)
{
    for (uint32_t i = 0; i != bytes; ++i)
        store<uint8_t>(dst + i, load<uint8_t>(src + i));
}

int32_t signedRemainderM1(int32_t dividend, int32_t divisor,
                          uint32_t branchPc, uint32_t breakPc,
                          bool breakBeforeDivision)
{
    const auto setDivRegisters = [&](int32_t quotient, int32_t remainder) {
        if (R5900Context *ctx = ::ga2::g_env.ctx) {
            ctx->lo = static_cast<uint64_t>(static_cast<int64_t>(quotient));
            ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(remainder));
        }
    };
    const auto handleBreakInDelaySlot = [&]() {
        if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime) {
            const uint32_t savedPc = ctx->pc;
            const uint32_t savedBranch = ctx->branch_pc;
            const bool savedSlot = ctx->in_delay_slot;
            ctx->branch_pc = branchPc;
            ctx->pc = breakPc;
            ctx->in_delay_slot = true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->pc = savedPc;
            ctx->branch_pc = savedBranch;
            ctx->in_delay_slot = savedSlot;
        }
    };

    if (divisor == 0) {
        if (breakBeforeDivision) {
            handleBreakInDelaySlot();
            setDivRegisters(dividend < 0 ? 1 : -1, dividend);
        } else {
            setDivRegisters(dividend < 0 ? 1 : -1, dividend);
            handleBreakInDelaySlot();
        }
        return dividend; // R5900 HI after signed division by zero is the dividend.
    }

    int32_t quotient;
    int32_t remainder;
    if (divisor == -1 && dividend == INT32_MIN) {
        quotient = INT32_MIN;
        remainder = 0;
    } else {
        quotient = dividend / divisor;
        remainder = dividend % divisor;
    }
    setDivRegisters(quotient, remainder);
    return remainder;
}

void selector8M1(gptr<void> self, gptr<void> firstObject, bool changed,
                 const ::ga2::GuestFrame &frame)
{
    const uint32_t s = self.addr;
    if (changed) {
        if (Common_WordsEqual_2bcabc_2bce74() != 0u)
            store<uint32_t>(0x2d94f4u, 1u);
        (void)Game_ResetCgSlotStateBig_C01380(self);
        store<uint32_t>(s + 0xe48u, 1u);
    }
    if (load<uint32_t>(s + 0xe48u) == 0u) {
        Game_AdvanceCgChange_C01351(self);
        return;
    }

    const uint32_t phase = load<uint32_t>(s + 0xe30u);
    const uint32_t count = load<uint32_t>(s + 0xe40u);
    if (load<uint32_t>(s + 0xe44u) != 0u) {
        if (Common_AnyChildVfn20ByIndex_C00363(firstObject, 3) != 0) {
            store<uint32_t>(s + 0xe44u, 0u);
            Game_UpdateEntryObjects_C01346(self, 0);
            (void)Common_C00842(0);
        }
        if (Common_AnyChildVfn20ByIndex_C00363(firstObject, 1) != 0) {
            const int32_t page = load<int32_t>(s + 0xe3cu);
            const int32_t signedCount = static_cast<int32_t>(count);
            const int32_t dividend = static_cast<int32_t>(static_cast<uint32_t>(page) +
                                                          static_cast<uint32_t>(signedCount) - 1u);
            store<int32_t>(s + 0xe3cu,
                signedRemainderM1(dividend, signedCount, 0x155da4u, 0x155da8u, true));
            Game_UpdateEntryObjects_C01346(self, 1);
            (void)Common_C00842(0);
        }
        if (Common_AnyChildVfn20ByIndex_C00363(firstObject, 2) != 0) {
            const int32_t page = load<int32_t>(s + 0xe3cu);
            const int32_t signedCount = static_cast<int32_t>(count);
            const int32_t dividend = static_cast<int32_t>(static_cast<uint32_t>(page) + 1u);
            store<int32_t>(s + 0xe3cu,
                signedRemainderM1(dividend, signedCount, 0x155df0u, 0x155df4u, false));
            Game_UpdateEntryObjects_C01346(self, 1);
            (void)Common_C00842(0);
        }
    } else if (phase == 1u && static_cast<int32_t>(count) > 0 &&
               Common_AnyChildVfn20ByIndex_C00363(firstObject, 4) != 0) {
        store<uint32_t>(s + 0xe44u, phase);
        Game_UpdateEntryObjects_C01346(self, 0);
        (void)Common_C00842(0);
    } else {
        if (Common_AnyChildVfn20ByIndex_C00363(firstObject, 1) != 0) {
            const int32_t page = load<int32_t>(s + 0xe38u);
            const int32_t dividend = static_cast<int32_t>(static_cast<uint32_t>(page) + 5u);
            store<int32_t>(s + 0xe38u,
                signedRemainderM1(dividend, 6, 0x155e58u, 0x155e5cu, true));
            Game_UpdateEntryObjects_C01346(self, 1);
            (void)Common_C00842(0);
        }
        if (Common_AnyChildVfn20ByIndex_C00363(firstObject, 2) != 0) {
            const int32_t page = load<int32_t>(s + 0xe38u);
            const int32_t dividend = static_cast<int32_t>(static_cast<uint32_t>(page) + 1u);
            store<int32_t>(s + 0xe38u,
                signedRemainderM1(dividend, 6, 0x155ea8u, 0x155eacu, true));
            Game_UpdateEntryObjects_C01346(self, 1);
            (void)Common_C00842(0);
        }
    }

    if (Common_AnyChildVfn20ByIndex_C00363(firstObject, 5) != 0) {
        if (phase == 0u) {
            const uint32_t scene = sceneObjectM1();
            const uint32_t record = load<uint32_t>(scene + 0x1cu);
            if (Sce_CdReadClock_C05221(gptr<void>(frame.addr())) != 0) {
                constexpr uint32_t clockOffsets[6] = {7u, 6u, 5u, 3u, 2u, 1u};
                for (uint32_t i = 0; i != 6u; ++i) {
                    const uint32_t bcd = load<uint8_t>(frame.addr() + clockOffsets[i]);
                    store<uint8_t>(record + 0x1808u + i,
                        static_cast<uint8_t>((bcd >> 4u) * 10u + (bcd & 0x0fu)));
                }
            } else {
                for (uint32_t i = 0; i != 6u; ++i)
                    store<uint8_t>(record + 0x1808u + i, 0u);
            }
            copyBytesM1(load<uint32_t>(s + 0xb9cu), record + 0x1804u, 0x858cu);
            (void)C01345();
            if (Common_WordsEqual_2bcabc_2bce74() != 0u) {
                const uint32_t mergeScene = sceneObjectM1();
                Game_MergeSceneSaveLoadRecords(
                    gptr<uint32_t>(load<uint32_t>(mergeScene + 0x1cu) + 8u),
                    gptr<const uint32_t>(load<uint32_t>(s + 0xb90u)));
            }
            const uint32_t saveScene = sceneObjectM1();
            const uint32_t header = load<uint32_t>(saveScene + 0x1cu) + 8u;
            store<uint32_t>(header, load<uint32_t>(s + 0xe38u));
            copyBytesM1(load<uint32_t>(s + 0xb94u), header, 0x17fcu);
            (void)Common_SealTwoBuffers_C00962(load<uint32_t>(s + 0xe38u),
                                               gptr<void>(load<uint32_t>(s + 0xb9cu)),
                                               gptr<void>(load<uint32_t>(s + 0xb94u)));
            store<uint32_t>(s + 0xe48u, 0u);
        } else {
            // The two five-entry jump tables dispatch from the selected row's
            // BC0 value. Only the branch result 2 enters the selected-record
            // confirmation path.
            const uint32_t page = load<uint32_t>(s + 0xe38u);
            const uint32_t row = s + 0x14u + page * 0x30u;
            const uint32_t selector = nestedSelectorM1(load<uint32_t>(row + 0xbc0u));
            if (selector == 2u) {
                if (load<uint32_t>(s + 0xe44u) != 0u) {
                    const uint32_t secondSelector = nestedSelectorM1(load<uint32_t>(row + 0xbc0u));
                    if (secondSelector == 2u) {
                        const int32_t selected = static_cast<int32_t>(load<uint32_t>(s + 0xe3cu));
                        const int32_t adjusted = selected < 0 ? selected + 3 : selected;
                        const int32_t group = adjusted >= 0
                            ? adjusted / 4
                            : -static_cast<int32_t>((-static_cast<int64_t>(adjusted) + 3) / 4);
                        int32_t within = selected - group * 4;
                        if (group == 0) ++within;
                        const int32_t groupEnd = group + 1;
                        bool matches = within == groupEnd;
                        if (!matches) {
                            const uint32_t recordTable = load<uint32_t>(row + 0xbc8u);
                            const uint32_t record = recordTable + 0x5c3cu +
                                static_cast<uint32_t>(selected) * 0x124u;
                            matches = static_cast<int16_t>(load<uint16_t>(record + 4u)) == groupEnd &&
                                      static_cast<int16_t>(load<uint16_t>(record + 6u)) == within;
                        }
                        if (matches) {
                            (void)Common_SetWord2bcac0To6();
                            store<uint32_t>(s + 0xe48u, 0u);
                        } else {
                            Game_AdvanceCgChange_C01351(self);
                            return;
                        }
                    } else {
                        Game_AdvanceCgChange_C01351(self);
                        return;
                    }
                }

                // Successful nested selection displays the appropriate
                // confirmation prompt when the card state changed.
                if (changed) {
                    if (load<uint32_t>(s + 0xe44u) != 0u)
                        setTextM1(self, 3, 0x10, 0x2fb058u);
                    else
                        setTextM1(self, 3, 0x0f, 0x2fb080u);
                }
            }
        }
    }
    Game_AdvanceCgChange_C01351(self);
}
}

// C01349 (Mugen-1): implementation follows the Mugen-1 listing at 0x155590.
void C01349(gptr<void> self)
{
    ::ga2::GuestFrame frame(kC01349FrameM1);
    saveC01349FrameM1(frame);
    const uint32_t s = self.addr;

    // Entry state guard (1555ac..1555cc): state 1 delegates to C01348;
    // every other nonzero state returns immediately.
    const uint32_t state = load<uint32_t>(s + 0xe2cu);
    if (state != 0u) {
        if (state == 1u) Game_UpdateCgAndMusic_C01348(self);
        return;
    }

    // Create the shared framework on first entry, then poll the memory card.
    constexpr uint32_t frameworkSlot = 0x2f01e4u;
    uint32_t framework = load<uint32_t>(frameworkSlot);
    if (framework == 0u) {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot, framework);
    }
    const gptr<void> firstObject = Common_ElementAddr50(gptr<void>(framework), 0);
    const uint32_t previous = load<uint32_t>(s + 0xe34u);
    const int32_t polled = Common_PollMemoryCard_C00951();
    store<uint32_t>(s + 0xe34u, static_cast<uint32_t>(polled));
    const bool changed = previous != static_cast<uint32_t>(polled);

    if (polled == 8) {
        if (Common_DispatchKeyToObjects_C00361(firstObject, 6) != 0) {
            (void)Common_ClearTwoWords();
            (void)Game_ResetCgSlotStateBig_C01380(self);
            store<uint32_t>(s + 0xe2cu, 3u);
            (void)Common_C00842(5);
            return;
        }
    }

    // Listing bounds check and table lookup (155668..15568c). Resolve the target
    // from the original read-only table, then express its selector behavior below.
    const uint32_t index = load<uint32_t>(s + 0xe34u);
    if (index >= 0x25u) return;

    // Selector values below follow the targets read from the Mugen-1 ELF.
    // The switch expresses their behavior without copying table words into code.
    switch (index) {
    case 0: {
        const uint32_t phase = load<uint32_t>(s + 0xe30u);
        store<uint32_t>(s + 0xe2cu, (phase == 3u || phase == 4u) ? 1u : 3u);
        break;
    }
    case 1: {
        (void)Game_ResetCgSlotStateBig_C01380(self);
        (void)Common_ClearTwoWords();
        const uint32_t phase = load<uint32_t>(s + 0xe30u);
        store<uint32_t>(s + 0xe2cu, (phase == 3u || phase == 4u) ? 1u : 3u);
        break;
    }
    case 2: if (changed) setTextM1(self, 3, 1, 0x2fae10u); break;
    case 3: if (changed) setTextM1(self, 3, 2, 0x2fae50u); break;
    case 4: if (changed) setTextM1(self, 3, 0x20, 0x2fb1d8u); break;
    case 5: if (changed) setTextM1(self, 3, 0x21, 0x2fb1b8u); break;
    case 6: {
        if (Common_WordsEqual_2bcabc_2bce74() != 0u) {
            const uint32_t scene = sceneObjectM1();
            const uint32_t record = load<uint32_t>(scene + 0x1cu);
            copyBytesM1(record + 8u, load<uint32_t>(s + 0xb90u), 0x17fcu);
            store<uint32_t>(0x2d94f4u, 1u);
        }
        const uint32_t row = s + load<uint32_t>(s + 0xe18u) * 0x24u;
        if (load<uint32_t>(row + 0xcf4u) != 0u) {
            const uint32_t activeScene = sceneObjectM1();
            store<uint32_t>(load<uint32_t>(activeScene + 0x1cu) + 4u, 1u);
        }
        (void)Game_ResetCgSlotStateBig_C01380(self);
        (void)Common_ClearTwoWords();
        store<uint32_t>(s + 0xe2cu, 3u);
        if (changed)
            setTextM1(self, 0, load<uint32_t>(s + 0xe30u) == 3u ? 0x13 : 0x17, 0x2faec0u);
        break;
    }
    case 7: if (changed) setTextM1(self, 0, 0, 0x2fae90u); break;
    case 8: selector8M1(self, firstObject, changed, frame); break;
    case 9: if (changed) setTextM1(self, 2, 3, 0x2fad48u); break;
    case 10: if (changed) setTextM1(self, 2, 5, 0x2fadd0u); break;
    case 11: if (changed) setTextM1(self, 0, 0x0b, 0x2faeb0u); break;
    case 12: if (changed) setTextM1(self, 2, 0x0d, 0x2fad98u); break;
    case 13:
        if (changed) {
            if (load<uint32_t>(s + 0xe30u) == 0u) setTextM1(self, 2, 4, 0x2fad70u);
            else setTextM1(self, 2, 0x0d, 0x2fad98u);
        }
        break;
    case 14:
        if (changed) {
            if (load<uint32_t>(s + 0xe44u) != 0u) setTextM1(self, 3, 0x10, 0x2fb058u);
            else setTextM1(self, 3, 0x0f, 0x2fb080u);
        }
        break;
    case 15: if (changed) setTextM1(self, 3, 6, 0x2fb0a0u); break;
    case 16: if (changed) setTextM1(self, 3, 7, 0x2fb0c0u); break;
    case 17: if (changed) setTextM1(self, 3, 8, 0x2fb0e0u); break;
    case 18: if (changed) setTextM1(self, 2, 0x0c, 0x2fb100u); break;
    case 19: if (changed) setTextM1(self, 0, 9, 0x2fb118u); break;
    case 20: if (changed) setTextM1(self, 2, 0x0a, 0x2fb130u); break;
    case 25:
        if (changed) setFullTextM1(self, 3,
            load<uint32_t>(s + 0xe30u) == 3u ? 0x14 : 0x18, 4u, 3u, 1u, 0x2faf80u);
        break;
    case 26: if (changed) setTextM1(self, 2, 5, 0x2fafc8u); break;
    case 27:
        if (changed) setFullTextM1(self, 3,
            load<uint32_t>(s + 0xe30u) == 3u ? 0x11 : 0x15, 4u, 3u, 1u, 0x2fb010u);
        break;
    case 28: if (changed) setFullTextM1(self, 3, 0x1a, 3u, 4u, 0u, 0x2faf50u); break;
    case 29: if (changed) setFullTextM1(self, 3, 0x1a, 3u, 4u, 0u, 0x2faf18u); break;
    case 30:
    case 31:
        if (changed) setFullTextM1(self, 3,
            load<uint32_t>(s + 0xe30u) == 3u ? 0x14 : 0x18, 3u, 4u, 0u, 0x2faee0u);
        break;
    case 21:
        if (Common_WordsEqual_2bcabc_2bce74() != 0u) {
            const uint32_t scene = sceneObjectM1();
            Game_MergeSceneSaveLoadRecords(
                gptr<uint32_t>(load<uint32_t>(scene + 0x1cu) + 8u),
                gptr<const uint32_t>(load<uint32_t>(s + 0xb90u)));
        }
        (void)Game_ResetCgSlotStateBig_C01380(self);
        (void)Common_ClearTwoWords();
        store<uint32_t>(s + 0xe2cu, 2u);
        (void)Common_C00842(6);
        break;
    case 22:
        Game_AdvanceCgChange_C01351(self);
        break;
    case 23: {
        if (!changed) {
            Game_AdvanceCgChange_C01351(self);
            break;
        }
        C01345();
        if (Common_WordsEqual_2bcabc_2bce74() != 0u) {
            const uint32_t mergeScene = sceneObjectM1();
            Game_MergeSceneSaveLoadRecords(
                gptr<uint32_t>(load<uint32_t>(mergeScene + 0x1cu) + 8u),
                gptr<const uint32_t>(load<uint32_t>(s + 0xb90u)));
        }
        Game_UpdateSceneFlags_C01344(self);
        const uint32_t scene = sceneObjectM1();
        const uint32_t record = load<uint32_t>(scene + 0x1cu);
        copyBytesM1(load<uint32_t>(s + 0xb94u), record + 8u, 0x17fcu);
        (void)Common_C00964();
        Game_AdvanceCgChange_C01351(self);
        break;
    }
    case 32:
        store<uint32_t>(0x2d94f4u, 1u);
        (void)Game_ResetCgSlotStateBig_C01380(self);
        (void)Common_ClearTwoWords();
        store<uint32_t>(s + 0xe2cu, 1u);
        break;
    case 24:
        if (changed) setTextM1(self, 0, load<uint32_t>(s + 0xe30u) == 3u ? 0x13 : 0x17, 0x2faec0u);
        break;
    case 33: if (changed) setTextM1(self, 3, 0x22, 0x2fb150u); break;
    case 34: if (changed) setTextM1(self, 0, 0x23, 0x2fb168u); break;
    case 35: if (changed) setTextM1(self, 2, 0x24, 0x2fb178u); break;
    case 36: if (changed) setTextM1(self, 2, 0x24, 0x2fb190u); break;
    default:
        // No other selector targets this default path.
        break;
    }
}
GA2_END_DISC_NS
#endif

#if GA2_DISC_IS(MUGEN_2)
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t30.h"
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t kM2FrameworkSlot=0x2d56e4u;
constexpr uint32_t kM2SceneSlot=0x2d56e8u;
constexpr uint32_t kM2ControlFlag=0x2beaccu;

void textM2(gptr<void> self,uint32_t changed,int64_t k1,int64_t k2,uint32_t text)
{
    if(changed) Game_SetKeyedTextStateDefault(self,k1,k2,gptr<const char>(text));
}
void textExtM2(gptr<void> self,uint32_t changed,int64_t k1,int64_t k2,uint32_t a3,uint32_t a4,uint32_t a5,uint32_t text)
{
    if(changed) Game_SetKeyedTextState(self,k1,k2,a3,a4,a5,gptr<const char>(text));
}
void copyBytesM2(uint32_t dst,uint32_t src,uint32_t bytes)
{
    for(uint32_t i=0;i<bytes;++i) store<uint8_t>(dst+i,load<uint8_t>(src+i));
}
void finishM2(gptr<void> self,uint32_t stage,int32_t clip)
{
    Game_ResetCgSlotStateBig_C01380(self);
    (void)Common_ClearTwoWords();
    store<uint32_t>(self.addr+0xcf0u,stage);
    if(clip>=0) (void)Common_C00842(clip);
}
void setM2Text(gptr<void> self,uint32_t changed,uint32_t mode,int64_t key,uint32_t text)
{
    if(mode==3u) textM2(self,changed,3,key,text);
    else textExtM2(self,changed,3,key,4,3,1,text);
}
uint32_t modeFromM2FiveEntry(uint32_t base,uint32_t entry)
{
    const uint32_t selector=load<uint32_t>(base+entry*0x30u+0xa98u);
    switch(selector) {
    case 2: return 3;
    case 3: return 2;
    case 4: return 1;
    default: return 0;
    }
}
bool selectedM2RecordMatches(uint32_t self,uint32_t category,int32_t page)
{
    const int32_t adjusted=page<0?page+3:page;
    const int32_t quarter=adjusted<0
        ? static_cast<int32_t>(-((-(static_cast<int64_t>(adjusted))+3)/4))
        : adjusted/4;
    const int32_t slot=page-quarter*4+1;
    const int32_t ordinal=quarter+1;
    if(quarter==0 && slot==ordinal) return true;
    const uint32_t records=load<uint32_t>(self+0xa8cu+category*0x30u);
    const uint32_t record=records+0x5c3cu+static_cast<uint32_t>(page)*0x124u;
    return load<int16_t>(record+4u)==ordinal && load<int16_t>(record+6u)==slot;
}
int32_t signedRemainderM2(int32_t dividend,int32_t divisor,uint32_t trapBranch)
{
    if(divisor==0) {
        if(R5900Context *ctx=::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime) {
            ctx->lo=dividend<0?1u:UINT64_MAX;
            ctx->hi=static_cast<uint64_t>(static_cast<int64_t>(dividend));
            const uint32_t savedPc=ctx->pc;
            ctx->branch_pc=trapBranch;
            ctx->pc=trapBranch+4u;
            ctx->in_delay_slot=true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram,ctx);
            ctx->in_delay_slot=false;
            ctx->pc=savedPc;
        }
        return dividend;
    }
    if(divisor==-1) return 0;
    return dividend%divisor;
}
}

// Mugen-2 C01349; the switch labels follow this disc's local jump table order.
void C01349(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x10u,w114::kS0);
    w114::save(frame,0x18u,w114::kS1);
    w114::save(frame,0x20u,w114::kS2);
    w114::save(frame,0x28u,w114::kS3);
    w114::save(frame,0x30u,w114::kRa);
    const uint32_t p=self.addr;
    const uint32_t phase=load<uint32_t>(p+0xcf0u);
    if(phase!=0u) {
        if(phase==1u) Game_UpdateCgAndMusic_C01348(self);
        return;
    }

    uint32_t framework=load<uint32_t>(kM2FrameworkSlot);
    if(framework==0u) { framework=C00059(0xc8u).addr; CFramework_Init_C00296(gptr<void>(framework)); store<uint32_t>(kM2FrameworkSlot,framework); }
    const uint32_t input=Common_ElementAddr50(gptr<void>(framework),0).addr;
    const uint32_t previous=load<uint32_t>(p+0xcf8u);
    const int32_t card=Common_PollMemoryCard_C00951();
    store<int32_t>(p+0xcf8u,card);
    const uint32_t changed=(previous^static_cast<uint32_t>(card))!=0u;
    if(card==8 && Common_DispatchKeyToObjects_C00361(gptr<void>(input),6)!=0) {
        (void)Common_ClearTwoWords();
        (void)Game_ResetCgSlotStateBig_C01380(self);
        store<uint32_t>(p+0xcf0u,3u);
        (void)Common_C00842(5);
        return;
    }

    const uint32_t state=static_cast<uint32_t>(card);
    switch(state) {
    case 0:
    case 1: {
        if(state==1u) { (void)Game_ResetCgSlotStateBig_C01380(self); (void)Common_ClearTwoWords(); }
        const uint32_t old=load<uint32_t>(p+0xcf4u);
        store<uint32_t>(p+0xcf0u,(old==3u||old==4u)?1u:3u);
        break;
    }
    case 2: textM2(self,changed,3,1,0x002dfe68u); break;
    case 3: textM2(self,changed,3,2,0x002dfea8u); break;
    case 4: textM2(self,changed,3,0x20,0x002e0230u); break;
    case 5: textM2(self,changed,3,0x21,0x002e0210u); break;
    case 7: textM2(self,changed,0,0,0x002dfee8u); break;
    case 9: textM2(self,changed,2,3,0x002dfda0u); break;
    case 10: textM2(self,changed,2,4,0x002dfe28u); break;
    case 11: textM2(self,changed,0,0x0b,0x002dff08u); break;
    case 12: textM2(self,changed,2,0x0d,0x002dfdf0u); break;
    case 13:
        if(load<uint32_t>(p+0xcf4u)==0u) textM2(self,changed,2,4,0x002dfdc8u);
        else textM2(self,changed,2,0x0d,0x002dfdf0u);
        break;
    case 6: {
        if(Common_WordsEqual_2bcabc_2bce74()) {
            uint32_t object=load<uint32_t>(kM2SceneSlot);
            if(!object) { object=C00059(0x20u).addr; Game_InitGalaxyScene_C00986(gptr<void>(object)); store<uint32_t>(kM2SceneSlot,object); }
            copyBytesM2(load<uint32_t>(object+0x1cu)+8u,load<uint32_t>(p+0xa54u),0x134u);
            store<uint32_t>(kM2ControlFlag,1u);
        }
        Game_ResetCgSlotStateBig_C01380(self);
        (void)Common_ClearTwoWords();
        store<uint32_t>(p+0xcf0u,3u);
        textM2(self,changed,0,load<uint32_t>(p+0xcf4u)==3u?0x13:0x17,0x002dff18u);
        break;
    }
    case 8: {
        if(changed) {
            if(Common_WordsEqual_2bcabc_2bce74()) store<uint32_t>(kM2ControlFlag,1u);
            Game_ResetCgSlotStateBig_C01380(self);
            store<uint32_t>(p+0xd0cu,1u);
        }
        if(!load<uint32_t>(p+0xd0cu)) break;
        const uint32_t mode=load<uint32_t>(p+0xcf4u);
        const int32_t pageCount=load<int32_t>(p+0xd04u);
        if(load<uint32_t>(p+0xd08u)!=0u &&
           Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),3)!=0) {
            store<uint32_t>(p+0xd08u,0u);
            Game_UpdateEntryObjects_C01346(self,0);
            (void)Common_C00842(0);
        }
        if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),1)!=0) {
            const int32_t next=load<int32_t>(p+0xd00u)-1;
            store<int32_t>(p+0xd00u,next<0x1c?next:pageCount-1);
            Game_UpdateEntryObjects_C01346(self,0);
            (void)Common_C00842(0);
        }
        if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),2)!=0) {
            int32_t next=load<int32_t>(p+0xd00u)+1;
            if(next>=pageCount) next=0x1c;
            store<int32_t>(p+0xd00u,next);
            Game_UpdateEntryObjects_C01346(self,0);
            (void)Common_C00842(0);
        }
        if(mode==1u && pageCount>0 && Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),4)!=0) {
            store<uint32_t>(p+0xd08u,mode);
            Game_UpdateEntryObjects_C01346(self,0);
            (void)Common_C00842(0);
        }
        if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),1)!=0) {
            const int32_t old=load<int32_t>(p+0xcfcu);
            const int32_t dividend=std::bit_cast<int32_t>(static_cast<uint32_t>(old)+5u);
            store<int32_t>(p+0xcfcu,signedRemainderM2(dividend,6,0x152940u));
            Game_UpdateEntryObjects_C01346(self,1);
            (void)Common_C00842(0);
        }
        if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),2)!=0) {
            const int32_t old=load<int32_t>(p+0xcfcu);
            const int32_t dividend=std::bit_cast<int32_t>(static_cast<uint32_t>(old)+1u);
            store<int32_t>(p+0xcfcu,signedRemainderM2(dividend,6,0x152990u));
            Game_UpdateEntryObjects_C01346(self,1);
            (void)Common_C00842(0);
        }
        if(Common_DispatchKeyToObjects_C00361(gptr<void>(input),5)!=0) {
            if(mode==0u) {
                uint32_t object=load<uint32_t>(kM2SceneSlot);
                if(!object) { object=C00059(0x20u).addr; Game_InitGalaxyScene_C00986(gptr<void>(object)); store<uint32_t>(kM2SceneSlot,object); }
                const uint32_t record=load<uint32_t>(object+0x1cu);
                const bool clockOk=Sce_CdReadClock_C05221(gptr<void>(frame.addr()))!=0;
                constexpr uint32_t bcdOffsets[6]={7u,6u,5u,3u,2u,1u};
                for(uint32_t i=0;i<6u;++i) {
                    uint8_t value=0u;
                    if(clockOk) {
                        const uint32_t bcd=load<uint8_t>(frame.addr()+bcdOffsets[i]);
                        value=static_cast<uint8_t>((bcd>>4u)*10u+(bcd&0x0fu));
                    }
                    store<uint8_t>(record+0x140u+i,value);
                }
                copyBytesM2(load<uint32_t>(p+0xa60u),record+0x13cu,0x8a14u);
                C01345();
                if(Common_WordsEqual_2bcabc_2bce74())
                    Game_MergeSceneRecordFlags(gptr<uint32_t>(record+8u),gptr<const uint32_t>(load<uint32_t>(p+0xa54u)));
                store<uint32_t>(record+8u, load<uint32_t>(p+0xcfcu));
                copyBytesM2(load<uint32_t>(p+0xa58u),record+8u,0x134u);
                (void)Common_SealTwoBuffers_C00962(load<uint32_t>(p+0xcfcu),
                    gptr<void>(load<uint32_t>(p+0xa60u)),gptr<void>(load<uint32_t>(p+0xa58u)));
                store<uint32_t>(p+0xd0cu,0u);
            } else {
                const uint32_t category=load<uint32_t>(p+0xcfcu);
                const uint32_t page=load<uint32_t>(p+0xd00u);
                const uint32_t firstMode=modeFromM2FiveEntry(p,category);
                if(firstMode==2u) {
                    if(load<uint32_t>(p+0xd08u)==0u) {
                        store<uint32_t>(p+0xd0cu,0u);
                    } else {
                        const uint32_t secondMode=modeFromM2FiveEntry(p,category);
                        if(secondMode==2u && selectedM2RecordMatches(p,category,static_cast<int32_t>(page))) {
                            (void)Common_SetWord2bcac0To6();
                            store<uint32_t>(p+0xd0cu,0u);
                        }
                    }
                }
            }
        }
        break;
    }
    case 14:
        if(load<uint32_t>(p+0xd08u)) textM2(self,changed,3,0x10,0x002e00b0u);
        else textM2(self,changed,3,0x0f,0x002e00d8u);
        break;
    case 15: textM2(self,changed,3,6,0x002e00f8u); break;
    case 16: textM2(self,changed,3,7,0x002e0118u); break;
    case 17: textM2(self,changed,3,8,0x002e0138u); break;
    case 18: textM2(self,changed,2,0x0c,0x002e0158u); break;
    case 19: textM2(self,changed,0,9,0x002e0170u); break;
    case 20: textM2(self,changed,2,0x0a,0x002e0188u); break;
    case 21:
        if(Common_WordsEqual_2bcabc_2bce74()) {
            uint32_t object=load<uint32_t>(kM2SceneSlot);
            if(!object) { object=C00059(0x20u).addr; Game_InitGalaxyScene_C00986(gptr<void>(object)); store<uint32_t>(kM2SceneSlot,object); }
            Game_MergeSceneRecordFlags(gptr<uint32_t>(load<uint32_t>(object+0x1cu)+8u),gptr<const uint32_t>(load<uint32_t>(p+0xa54u)));
        }
        finishM2(self,2u,6);
        break;
    case 22: case 37: break;
    case 24: textM2(self,changed,0,load<uint32_t>(p+0xcf4u)==3u?0x13:0x17,0x002dff18u); break;
    case 25: textM2(self,changed,3,load<uint32_t>(p+0xcf4u)==3u?0x12:0x16,0x002dffd8u); break;
    case 26: textM2(self,changed,2,5,0x002e0020u); break;
    case 23: {
        if(!changed) break;
        C01345();
        uint32_t object=load<uint32_t>(kM2SceneSlot);
        if(!object) { object=C00059(0x20u).addr; Game_InitGalaxyScene_C00986(gptr<void>(object)); store<uint32_t>(kM2SceneSlot,object); }
        const uint32_t record=load<uint32_t>(object+0x1cu);
        if(Common_WordsEqual_2bcabc_2bce74())
            Game_MergeSceneRecordFlags(gptr<uint32_t>(record+8u),gptr<const uint32_t>(load<uint32_t>(p+0xa54u)));
        Game_UpdateSceneFlags_C01344(self);
        copyBytesM2(load<uint32_t>(p+0xa58u),record+8u,0x134u);
        Common_C00964();
        break;
    }
    case 27: setM2Text(self,changed,load<uint32_t>(p+0xcf4u),0x11,0x002e0068u); break;
    case 28: textExtM2(self,changed,3,0x1a,3,4,0,0x002dffa8u); break;
    case 29: textM2(self,changed,3,0x19,0x002dff70u); break;
    case 30: case 31: textM2(self,changed,3,load<uint32_t>(p+0xcf4u)==3u?0x14:0x18,0x002dff38u); break;
    case 32:
        store<uint32_t>(kM2ControlFlag,1u); Game_ResetCgSlotStateBig_C01380(self);
        (void)Common_ClearTwoWords(); store<uint32_t>(p+0xcf0u,1u); break;
    case 33: textM2(self,changed,3,0x22,0x002e01a8u); break;
    case 34: textM2(self,changed,0,0x23,0x002e01c0u); break;
    case 35: textM2(self,changed,2,0x24,0x002e01d0u); break;
    case 36: textM2(self,changed,2,0x24,0x002e01e8u); break;
    case 38:
        store<uint32_t>(kM2ControlFlag,0u);
        Game_ResetCgSlotStateBig_C01380(self); (void)Common_ClearTwoWords();
        store<uint32_t>(p+0xcf0u,3u); break;
    default: break;
    }
    Game_AdvanceCgChange_C01351(self);
}
GA2_END_DISC_NS
#endif

#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>
#include <limits>

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
// Eigou-1 globals and frame-local state are filled from the C01349 listing.
constexpr uint32_t kFramework706 = 0x2fe2e4u;
constexpr uint32_t kScene706 = 0x2fe2e8u;
constexpr uint32_t kJumpTable706 = 0x309610u;
constexpr uint32_t kBreakPagePrev706 = 0x157e70u;
constexpr uint32_t kBreakPageNext706 = 0x157ec0u;

int32_t signedRemainder706(int32_t dividend, int32_t divisor, uint32_t branchPc)
{
    if (divisor == 0) {
        if (auto *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime) {
            ctx->lo = dividend < 0 ? 1u : UINT64_MAX;
            ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(dividend));
            const uint32_t savedPc = ctx->pc;
            ctx->branch_pc = branchPc;
            ctx->pc = branchPc + 4u;
            ctx->in_delay_slot = true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->in_delay_slot = false;
            ctx->pc = savedPc;
        }
        return dividend;
    }
    if (dividend == std::numeric_limits<int32_t>::min() && divisor == -1)
        return 0;
    return dividend % divisor;
}

uint32_t nestedSelector706(uint32_t index)
{
    // Both Eigou-1 five-entry tables dispatch indices 0/1 to the zero
    // continuation and indices 2, 3, 4 to selectors 3, 2, 1 respectively.
    if (index >= 5u) return 0u;
    switch (index) {
    case 0u:
    case 1u: return 0u;
    case 2u: return 3u;
    case 3u: return 2u;
    case 4u: return 1u;
    default: return 0u;
    }
}

uint32_t ensureScene706()
{
    uint32_t scene = load<uint32_t>(kScene706);
    if (scene == 0u) {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(kScene706, scene);
    }
    return scene;
}

void updateState36_706(uint32_t self, uint32_t sp, int32_t state, uint32_t changed,
                       uint32_t frameworkEntry)
{
    (void)sp;
    switch (state) {
    case 0:
    case 1: {
        if (state == 1) {
            (void)Game_ResetCgSlotStateBig_C01380(gptr<void>(self));
            (void)Common_ClearTwoWords();
        }
        const uint32_t mode = load<uint32_t>(self + 0x109cu);
        const uint32_t phase = (mode - 3u < 2u) ? 1u : 3u;
        store<uint32_t>(self + 0x1098u, phase);
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    }
    case 2:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 1,
                                          gptr<const char>(0x30f200u));
        return;
    case 3:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 2,
                                          gptr<const char>(0x30f240u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 4:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 0x20,
                                          gptr<const char>(0x30f5c8u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 5:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 0x21,
                                          gptr<const char>(0x30f5a8u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 6: {
        if (Common_WordsEqual_2bcabc_2bce74() != 0u) {
            const uint32_t scene = ensureScene706();
            const uint32_t src = load<uint32_t>(self + 0xdfcu);
            const uint32_t dst = load<uint32_t>(scene + 0x1cu) + 8u;
            for (uint32_t off = 0u; off < 0x1b34u; ++off)
                store<uint8_t>(dst + off, load<uint8_t>(src + off));
            store<uint32_t>(0x2e7594u, 1u);

        }
        const uint32_t row = self + load<uint32_t>(self + 0x1084u) * 0x24u;
        if (load<uint32_t>(row + 0xf60u) != 0u)
            store<uint32_t>(load<uint32_t>(ensureScene706() + 0x1cu) + 4u, 1u);
        (void)Game_ResetCgSlotStateBig_C01380(gptr<void>(self));
        (void)Common_ClearTwoWords();
        store<uint32_t>(self + 0x1098u, 3u);
        if (changed != 0u) {
            const uint32_t second = load<uint32_t>(self + 0x109cu) == 3u ? 0x13u : 0x17u;
            Game_SetKeyedTextStateDefault(gptr<void>(self), 0, second,
                                          gptr<const char>(0x30f2b0u));
        }
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    }
    case 7:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 0, 0,
                                          gptr<const char>(0x30f280u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 8: {
        if (changed != 0u) {
            if (Common_WordsEqual_2bcabc_2bce74() != 0u)
                store<uint32_t>(0x2e7594u, 1u);
            (void)Game_ResetCgSlotStateBig_C01380(gptr<void>(self));
            store<uint32_t>(self + 0x10b8u, 1u);
        }
        if (load<uint32_t>(self + 0x10b8u) == 0u) {
            Game_AdvanceCgChange_C01351(gptr<void>(self));
            return;
        }
        const uint32_t mode = load<uint32_t>(self + 0x109cu);
        const int32_t pageCount = static_cast<int32_t>(load<uint32_t>(self + 0x10b0u));
        if (load<uint32_t>(self + 0x10b4u) == 0u) {
            if (mode == 1u && pageCount > 0 &&
                Common_AnyChildVfn20ByIndex_C00363(gptr<void>(frameworkEntry), 4) != 0) {
                store<uint32_t>(self + 0x10b4u, 1u);
                Game_UpdateEntryObjects_C01346(gptr<void>(self), 0);
                (void)Common_C00842(0);
            } else if (Common_AnyChildVfn20ByIndex_C00363(gptr<void>(frameworkEntry), 1) != 0) {
                const int32_t page = static_cast<int32_t>(load<uint32_t>(self + 0x10a4u));
                const int32_t numerator = static_cast<int32_t>(static_cast<uint32_t>(page) + 5u);
                store<uint32_t>(self + 0x10a4u, static_cast<uint32_t>(
                    signedRemainder706(numerator, 6, kBreakPagePrev706)));
                Game_UpdateEntryObjects_C01346(gptr<void>(self), 1);
                (void)Common_C00842(0);
            } else if (Common_AnyChildVfn20ByIndex_C00363(gptr<void>(frameworkEntry), 2) != 0) {
                const int32_t page = static_cast<int32_t>(load<uint32_t>(self + 0x10a4u));
                const int32_t numerator = static_cast<int32_t>(static_cast<uint32_t>(page) + 1u);
                store<uint32_t>(self + 0x10a4u, static_cast<uint32_t>(
                    signedRemainder706(numerator, 6, kBreakPageNext706)));
                Game_UpdateEntryObjects_C01346(gptr<void>(self), 1);
                (void)Common_C00842(0);
            }
        } else {
            if (Common_AnyChildVfn20ByIndex_C00363(gptr<void>(frameworkEntry), 3) != 0) {
                store<uint32_t>(self + 0x10b4u, 0u);
                Game_UpdateEntryObjects_C01346(gptr<void>(self), 0);
                (void)Common_C00842(0);
            }
            if (Common_AnyChildVfn20ByIndex_C00363(gptr<void>(frameworkEntry), 1) != 0) {
                int32_t page = static_cast<int32_t>(load<uint32_t>(self + 0x10a8u)) - 1;
                if (page < static_cast<int32_t>(load<uint32_t>(self + 0x10acu)))
                    page = static_cast<int32_t>(load<uint32_t>(self + 0x10b0u)) - 1;
                store<uint32_t>(self + 0x10a8u, static_cast<uint32_t>(page));
                Game_UpdateEntryObjects_C01346(gptr<void>(self), 0);
                (void)Common_C00842(0);
            }
            if (Common_AnyChildVfn20ByIndex_C00363(gptr<void>(frameworkEntry), 2) != 0) {
                int32_t page = static_cast<int32_t>(load<uint32_t>(self + 0x10a8u)) + 1;
                if (page >= static_cast<int32_t>(load<uint32_t>(self + 0x10b0u)))
                    page = static_cast<int32_t>(load<uint32_t>(self + 0x10acu));
                store<uint32_t>(self + 0x10a8u, static_cast<uint32_t>(page));
                Game_UpdateEntryObjects_C01346(gptr<void>(self), 0);
                (void)Common_C00842(0);
            }
        }

        if (Common_DispatchKeyToObjects_C00361(gptr<void>(frameworkEntry), 5) != 0u) {
            if (mode == 0u) {
                const uint32_t scene = ensureScene706();
                const uint32_t record = load<uint32_t>(scene + 0x1cu);
                if (Sce_CdReadClock_C05221(gptr<void>(sp)) != 0) {
                    constexpr uint32_t srcOffsets[6] = {7u, 6u, 5u, 3u, 2u, 1u};
                    for (uint32_t i = 0u; i < 6u; ++i) {
                        const uint32_t bcd = load<uint8_t>(sp + srcOffsets[i]);
                        store<uint8_t>(record + 0x1b40u + i,
                            static_cast<uint8_t>((bcd >> 4) * 10u + (bcd & 0x0fu)));
                    }
                } else {
                    for (uint32_t i = 0u; i < 6u; ++i)
                        store<uint8_t>(record + 0x1b40u + i, 0u);
                }
                const uint32_t payload = load<uint32_t>(self + 0xe08u);
                for (uint32_t i = 0u; i < 0x9368u; ++i)
                    store<uint8_t>(payload + i,
                                   load<uint8_t>(record + 0x1b3cu + i));
                C01345();
                if (Common_WordsEqual_2bcabc_2bce74() != 0u)
                    Game_MergeSceneSaveLoadRecords(
                        gptr<uint32_t>(record + 8u), gptr<const uint32_t>(load<uint32_t>(self + 0xdfcu)));
                const uint32_t finalScene = ensureScene706();
                const uint32_t finalSrc = load<uint32_t>(finalScene + 0x1cu) + 8u;
                store<uint32_t>(finalSrc, load<uint32_t>(self + 0x10a4u));
                const uint32_t finalDst = load<uint32_t>(self + 0xe00u);
                for (uint32_t i = 0u; i < 0x1b34u; ++i)
                    store<uint8_t>(finalDst + i, load<uint8_t>(finalSrc + i));
                (void)Common_SealTwoBuffers_C00962(
                    load<uint32_t>(self + 0x10a4u), gptr<void>(load<uint32_t>(self + 0xe08u)),
                    gptr<void>(finalDst));
                store<uint32_t>(self + 0x10b8u, 0u);
            } else {
                const uint32_t category = load<uint32_t>(self + 0x10a4u);
                const uint32_t row = self + 0x10u + category * 0x30u;
                const uint32_t selected = load<uint32_t>(row + 0xe30u);
                if (nestedSelector706(selected) == 2u) {
                    if (load<uint32_t>(self + 0x10b4u) == 0u) {
                        if (changed != 0u)
                            Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 0x0f,
                                                          gptr<const char>(0x30f470u));
                    } else {
                        const uint32_t second = load<uint32_t>(row + 0xe30u);
                        bool match = false;
                        if (nestedSelector706(second) == 2u) {
                            const int32_t page = static_cast<int32_t>(load<uint32_t>(self + 0x10a8u));
                            const int32_t adjusted = page < 0 ? page + 3 : page;
                            const int32_t quarter = adjusted < 0
                                ? -((-adjusted + 3) / 4) : adjusted / 4;
                            const int32_t slot = page - quarter * 4 + 1;
                            const int32_t ordinal = quarter + 1;
                            match = quarter == 0 && slot == ordinal;
                            if (!match) {
                                const uint32_t records = load<uint32_t>(
                                    self + category * 0x30u + 0xe34u);
                                const uint32_t record = records + 0x5c7cu +
                                    static_cast<uint32_t>(page) * 292u;
                                match = static_cast<int16_t>(load<uint16_t>(record + 4u)) == ordinal &&
                                        static_cast<int16_t>(load<uint16_t>(record + 6u)) == slot;
                            }
                        }
                        if (match) {
                            (void)Common_SetWord2bcac0To6();
                            store<uint32_t>(self + 0x10b8u, 0u);
                        } else if (changed != 0u) {
                            Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 0x10,
                                                          gptr<const char>(0x30f448u));
                        }
                    }
                }
            }
        }
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    }
    case 9:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 2, 3,
                                          gptr<const char>(0x30f138u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 10:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 2, 4,
                                          gptr<const char>(0x30f160u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 11:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 0, 0x0b,
                                          gptr<const char>(0x30f2a0u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 12:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 2, 0x0d,
                                          gptr<const char>(0x30f188u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 13:
        if (changed != 0u) {
            if (load<uint32_t>(self + 0x109cu) == 0u)
                Game_SetKeyedTextStateDefault(gptr<void>(self), 2, 4,
                                              gptr<const char>(0x30f230u));
            else
                Game_SetKeyedTextStateDefault(gptr<void>(self), 2, 0x0d,
                                              gptr<const char>(0x30f188u));
        }
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 14:
        if (changed != 0u) {
            if (load<uint32_t>(self + 0x10b4u) != 0u)
                Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 0x10,
                                              gptr<const char>(0x30f448u));
            else
                Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 0x0f,
                                              gptr<const char>(0x30f470u));
        }
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 15:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 6,
                                          gptr<const char>(0x30f490u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 16:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 7,
                                          gptr<const char>(0x30f4b0u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 17:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 8,
                                          gptr<const char>(0x30f4d0u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 18:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 2, 0x0c,
                                          gptr<const char>(0x30f4f0u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 19:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 0, 9,
                                          gptr<const char>(0x30f508u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 20:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 2, 0x0a,
                                          gptr<const char>(0x30f520u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 21: {
        if (Common_WordsEqual_2bcabc_2bce74() != 0u) {
            const uint32_t scene = ensureScene706();
            Game_MergeSceneSaveLoadRecords(
                gptr<uint32_t>(load<uint32_t>(scene + 0x1cu) + 8u),
                gptr<const uint32_t>(load<uint32_t>(self + 0xdfcu)));
        }
        (void)Game_ResetCgSlotStateBig_C01380(gptr<void>(self));
        (void)Common_ClearTwoWords();
        store<uint32_t>(self + 0x1098u, 2u);
        (void)Common_C00842(6);
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    }
    case 22:
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 23: {
        if (changed == 0u) {
            Game_AdvanceCgChange_C01351(gptr<void>(self));
            return;
        }
        C01345();
        if (Common_WordsEqual_2bcabc_2bce74() != 0u) {
            const uint32_t scene = ensureScene706();
            Game_MergeSceneSaveLoadRecords(
                gptr<uint32_t>(load<uint32_t>(scene + 0x1cu) + 8u),
                gptr<const uint32_t>(load<uint32_t>(self + 0xdfcu)));
        }
        Game_UpdateSceneFlags_C01344(gptr<void>(self));
        const uint32_t scene = ensureScene706();
        const uint32_t src = load<uint32_t>(scene + 0x1cu) + 8u;
        const uint32_t dst = load<uint32_t>(self + 0xe00u);
        for (uint32_t off = 0u; off < 0x1b34u; ++off)
            store<uint8_t>(dst + off, load<uint8_t>(src + off));
        (void)Common_C00964();
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    }
    case 24:
        if (changed != 0u) {
            const uint32_t second = load<uint32_t>(self + 0x109cu) == 3u ? 0x13u : 0x17u;
            Game_SetKeyedTextStateDefault(gptr<void>(self), 0, second,
                                          gptr<const char>(0x30f2b0u));
        }
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 25:
        if (changed != 0u) {
            const uint32_t mode = load<uint32_t>(self + 0x109cu);
            const uint32_t second = mode == 3u ? 0x12u : (mode == 4u ? 0x16u : 0x38u);
            Game_SetKeyedTextState(gptr<void>(self), 3, second, 4u, 3u, 1u,
                                   gptr<const char>(0x30f370u));
        }
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 26:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 2, 5,
                                          gptr<const char>(0x30f3b8u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 27:
        if (changed != 0u) {
            const uint32_t mode = load<uint32_t>(self + 0x109cu);
            const uint32_t second = mode == 3u ? 0x11u : (mode == 4u ? 0x15u : 0x37u);
            Game_SetKeyedTextState(gptr<void>(self), 3, second, 4u, 3u, 1u,
                                   gptr<const char>(0x30f400u));
        }
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 28:
        if (changed != 0u)
            Game_SetKeyedTextState(gptr<void>(self), 3, 0x1a, 3u, 4u, 0u,
                                   gptr<const char>(0x30f340u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 29:
        if (changed != 0u)
            Game_SetKeyedTextState(gptr<void>(self), 3, 0x19, 3u, 4u, 0u,
                                   gptr<const char>(0x30f308u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 30:
    case 31:
        if (changed != 0u) {
            const uint32_t mode = load<uint32_t>(self + 0x109cu);
            const uint32_t second = mode == 3u ? 0x14u : (mode == 4u ? 0x18u : 0x39u);
            Game_SetKeyedTextState(gptr<void>(self), 3, second, 3u, 4u, 0u,
                                   gptr<const char>(0x30f2d0u));
        }
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 32:
        store<uint32_t>(0x2e7594u, 1u);
        (void)Game_ResetCgSlotStateBig_C01380(gptr<void>(self));
        (void)Common_ClearTwoWords();
        store<uint32_t>(self + 0x1098u, 1u);
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 33:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 3, 0x22,
                                          gptr<const char>(0x30f540u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 34:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 0, 0x23,
                                          gptr<const char>(0x30f558u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 35:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 2, 0x24,
                                          gptr<const char>(0x30f568u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    case 36:
        if (changed != 0u)
            Game_SetKeyedTextStateDefault(gptr<void>(self), 2, 0x24,
                                          gptr<const char>(0x30f580u));
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    default:
        // State 8 is handled by the dedicated input and nested-table block.
        // Out-of-range selectors branch to the common C01351 tail.
        (void)frameworkEntry;
        Game_AdvanceCgChange_C01351(gptr<void>(self));
        return;
    }
}
}

// orig eigou-1 0x157540; cluster C01349
// Update the CG/save-load state and dispatch its state-specific action.
void C01349(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t object = self.addr;

    const uint32_t phase = load<uint32_t>(object + 0x1098u);
    if (phase != 0u) {
        if (phase == 1u)
            Game_UpdateCgAndMusic_C01348(gptr<void>(object));
        return;
    }

    uint32_t framework = load<uint32_t>(kFramework706);
    if (framework == 0u) {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kFramework706, framework);
    }
    const uint32_t entry = Common_ElementAddr50(gptr<void>(framework), 0).addr;
    const int32_t oldState = static_cast<int32_t>(load<uint32_t>(object + 0x10a0u));
    const int32_t state = Common_PollMemoryCard_C00951();
    store<uint32_t>(object + 0x10a0u, static_cast<uint32_t>(state));
    const uint32_t changed = oldState != state ? 1u : 0u;

    if (state == 8) {
        if (Common_DispatchKeyToObjects_C00361(gptr<void>(entry), 6) != 0) {
            (void)Common_ClearTwoWords();
            (void)Game_ResetCgSlotStateBig_C01380(gptr<void>(object));
            store<uint32_t>(object + 0x1098u, 3u);
            Game_AdvanceCgChange_C01351(gptr<void>(object));
            (void)Common_C00842(5);
            return;
        }
    }
    if (state >= 0 && static_cast<uint32_t>(state) < 0x25u)
        (void)load<uint32_t>(kJumpTable706 + static_cast<uint32_t>(state) * 4u);
    updateState36_706(object, sp, state, changed, entry);
}

GA2_END_DISC_NS
#endif

#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t kFramework706 = 0x2f12a4u;
constexpr uint32_t kScene706 = 0x2f12a8u;
constexpr uint32_t kDispatchCount706 = 0x30u;

void saveFrame706(const ::ga2::GuestFrame &f)
{
    w114::save(f,0x10u,w114::kS0); w114::save(f,0x18u,w114::kS1);
    w114::save(f,0x20u,w114::kS2); w114::save(f,0x28u,w114::kS3);
    w114::save(f,0x30u,w114::kRa);
}

uint32_t ensureScene706()
{
    uint32_t scene=load<uint32_t>(kScene706);
    if(scene==0u){scene=C00059(0x20u).addr;Game_InitGalaxyScene_C00986(gptr<void>(scene));store<uint32_t>(kScene706,scene);}
    return scene;
}

void setText706(uint32_t self,uint32_t k1,uint32_t k2,uint32_t text)
{
    Game_SetKeyedTextStateDefault(gptr<void>(self),k1,k2,gptr<const char>(text));
}

void setTextExt706(uint32_t self,uint32_t k1,uint32_t k2,uint32_t a3,uint32_t a4,uint32_t a5,uint32_t text)
{
    Game_SetKeyedTextState(gptr<void>(self),k1,k2,a3,a4,a5,gptr<const char>(text));
}

void copyBytes706(uint32_t dst,uint32_t src,uint32_t bytes)
{
    for(uint32_t i=0;i<bytes;++i) store<uint8_t>(dst+i,load<uint8_t>(src+i));
}

uint32_t innerClass706(uint32_t value)
{
    switch(value){case 2u:return 3u;case 3u:return 2u;case 4u:return 1u;default:return 0u;}
}

int32_t remainderChecked706(int32_t dividend,int32_t divisor,uint32_t branchPc)
{
    if(divisor==0){
        if(R5900Context *ctx=::ga2::g_env.ctx;ctx&&::ga2::g_env.runtime){
            ctx->lo=dividend<0?1u:UINT64_MAX;
            ctx->hi=static_cast<uint64_t>(static_cast<int64_t>(dividend));
            const uint32_t savedPc=ctx->pc;
            ctx->branch_pc=branchPc;
            ctx->pc=branchPc+4u;
            ctx->in_delay_slot=true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram,ctx);
            ctx->in_delay_slot=false;
            ctx->pc=savedPc;
        }
        return dividend;
    }
    if(divisor==-1)return 0;
    return dividend%divisor;
}

}

// orig eigou-2 0x1561b8; cluster C01349
// Update the save/load to post-effect scene controller.
void C01349(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    saveFrame706(frame);
    const uint32_t s=self.addr, sp=frame.addr();
    const uint32_t phase=load<uint32_t>(s+0xe30u);
    if(phase!=0u){
        if(phase==1u) Game_UpdateCgAndMusic_C01348(self);
        return;
    }

    uint32_t framework=load<uint32_t>(kFramework706);
    if(framework==0u){framework=C00059(0xc8u).addr;CFramework_Init_C00296(gptr<void>(framework));store<uint32_t>(kFramework706,framework);}
    const uint32_t element=Common_ElementAddr50(gptr<void>(framework),0).addr;
    const uint32_t oldState=load<uint32_t>(s+0xe38u);
    const int32_t newState=Common_PollMemoryCard_C00951();
    store<uint32_t>(s+0xe38u,static_cast<uint32_t>(newState));
    const uint32_t changed=(oldState!=static_cast<uint32_t>(newState))?1u:0u;

    if(newState==8 && Common_DispatchKeyToObjects_C00361(gptr<void>(element),6)!=0){
        (void)Common_ClearTwoWords();
        (void)Game_ResetCgSlotStateBig_C01380(self);
        store<uint32_t>(s+0xe30u,3u);
        (void)Common_C00842(5);
        return;
    }

    const uint32_t state=static_cast<uint32_t>(newState);
    if(state>=kDispatchCount706){
        (void)Game_AdvanceCgChange_C01351(self);
        return;
    }
    switch(state){
    case 0u: case 1u: {
        if(state==1u){(void)Game_ResetCgSlotStateBig_C01380(self);(void)Common_ClearTwoWords();}
        const uint32_t page=load<uint32_t>(s+0xe34u);
        store<uint32_t>(s+0xe30u,(page-4u)<2u?1u:3u);
        break;
    }
    case 2u: if(changed)setText706(s,3u,1u,0x2fc120u); break;
    case 3u: if(changed)setText706(s,3u,2u,0x2fc160u); break;
    case 4u: case 41u: if(changed)setText706(s,3u,0x20u,0x2fc5e0u); break;
    case 5u: if(changed)setText706(s,3u,0x21u,0x2fc5c0u); break;
    case 6u: case 47u: {
        if(Common_WordsEqual_2bcabc_2bce74()!=0u){
            const uint32_t scene=ensureScene706();
            const uint32_t sceneData=load<uint32_t>(scene+0x1cu);
            copyBytes706(sceneData+0x0cu,load<uint32_t>(s+0xb94u),0x17fcu);
            store<uint32_t>(0x2da59cu,1u);
        }
        const uint32_t row=s+load<uint32_t>(s+0xe1cu)*0x24u;
        if(load<uint32_t>(row+0xcf8u))
            store<uint32_t>(load<uint32_t>(ensureScene706()+0x1cu)+4u,1u);
        (void)Game_ResetCgSlotStateBig_C01380(self);
        (void)Common_ClearTwoWords();
        store<uint32_t>(s+0xe30u,3u);
        if(changed){
            const uint32_t page=load<uint32_t>(s+0xe34u);
            setText706(s,0u,page==3u?0x2cu:(page==4u?0x13u:0x17u),page==3u?0x2fc2a8u:0x2fc2c8u);
        }
        break;
    }
    case 7u: if(changed)setText706(s,0u,0u,0x2fc1a0u); break;
    case 8u: {
        if(changed!=0u){
            if(Common_WordsEqual_2bcabc_2bce74()!=0u)store<uint32_t>(0x2da59cu,1u);
            (void)Game_ResetCgSlotStateBig_C01380(self);
            store<uint32_t>(s+0xe4cu,1u);
        }
        if(load<uint32_t>(s+0xe4cu)!=0u){
            const uint32_t hasSaved=load<uint32_t>(s+0xe48u)!=0u;
            if(hasSaved!=0u){
                if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(element),3)!=0){
                    store<uint32_t>(s+0xe48u,0u);
                    (void)Game_UpdateEntryObjects_C01346(self,0);
                    (void)Common_C00842(0);
                }
                if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(element),1)!=0){
                    int32_t n=load<int32_t>(s+0xe40u)-1;
                    if(n>=0x1c)n=load<int32_t>(s+0xe44u)-1;
                    store<int32_t>(s+0xe40u,n);
                    (void)Game_UpdateEntryObjects_C01346(self,0);
                    (void)Common_C00842(0);
                }else if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(element),2)!=0){
                    int32_t n=load<int32_t>(s+0xe40u)+1;
                    if(n>=load<int32_t>(s+0xe44u))n=0x1c;
                    store<int32_t>(s+0xe40u,n);
                    (void)Game_UpdateEntryObjects_C01346(self,0);
                    (void)Common_C00842(0);
                }
            }else{
                const uint32_t page=load<uint32_t>(s+0xe34u);
                if(page==1u && static_cast<int32_t>(load<uint32_t>(s+0xe44u))>0 &&
                   Common_AnyChildVfn20ByIndex_C00363(gptr<void>(element),4)!=0){
                    store<uint32_t>(s+0xe48u,page);
                    (void)Game_UpdateEntryObjects_C01346(self,0);
                    (void)Common_C00842(0);
                }else if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(element),1)!=0){
                    const int32_t n=load<int32_t>(s+0xe3cu);
                    const int32_t dividend=static_cast<int32_t>(static_cast<uint32_t>(n)+5u);
                    store<int32_t>(s+0xe3cu,remainderChecked706(dividend,6,0x156ce8u));
                    (void)Game_UpdateEntryObjects_C01346(self,1);
                    (void)Common_C00842(0);
                }else if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(element),2)!=0){
                    const int32_t n=load<int32_t>(s+0xe3cu);
                    const int32_t dividend=static_cast<int32_t>(static_cast<uint32_t>(n)+1u);
                    store<int32_t>(s+0xe3cu,remainderChecked706(dividend,6,0x156d38u));
                    (void)Game_UpdateEntryObjects_C01346(self,1);
                    (void)Common_C00842(0);
                }
            }
            if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(element),5)!=0u){
                if(load<uint32_t>(s+0xe34u)==0u){
                    const uint32_t scene=ensureScene706();
                    const uint32_t sceneData=load<uint32_t>(scene+0x1cu);
                    if(Sce_CdReadClock_C05221(gptr<void>(sp))!=0){
                        constexpr uint32_t sourceOffset[6]{7u,6u,5u,3u,2u,1u};
                        for(uint32_t i=0;i<6u;++i){
                            const uint32_t bcd=load<uint8_t>(sp+sourceOffset[i]);
                            store<uint8_t>(sceneData+0x180cu+i,static_cast<uint8_t>((bcd>>4u)*10u+(bcd&0x0fu)));
                        }
                    }else{
                        for(uint32_t i=0;i<6u;++i)store<uint8_t>(sceneData+0x180cu+i,0u);
                    }
                    copyBytes706(load<uint32_t>(s+0xba0u),sceneData+0x1808u,0x858cu);
                    (void)C01345();
                    if(Common_WordsEqual_2bcabc_2bce74()!=0u)
                        (void)Game_MergeSceneSaveLoadRecords(gptr<uint32_t>(sceneData+0x0cu),gptr<const uint32_t>(load<uint32_t>(s+0xb94u)));
                    store<uint32_t>(sceneData+0x0cu, load<uint32_t>(s+0xe3cu));
                    copyBytes706(load<uint32_t>(s+0xb98u),sceneData+0x0cu,0x17fcu);
                    (void)Common_SealTwoBuffers_C00962(load<uint32_t>(s+0xe3cu),gptr<void>(load<uint32_t>(s+0xba0u)),gptr<void>(load<uint32_t>(s+0xb98u)));
                    store<uint32_t>(s+0xe4cu,0u);
                }else{
                    const uint32_t row=s+0x18u+load<uint32_t>(s+0xe3cu)*0x30u;
                    uint32_t firstClass=innerClass706(load<uint32_t>(row+0xbc0u));
                    if(firstClass==2u){
                        const uint32_t hasSaved=load<uint32_t>(s+0xe48u);
                        uint32_t matched=0u;
                        if(hasSaved==0u){
                            matched=1u;
                        }else{
                            const uint32_t secondClass=innerClass706(load<uint32_t>(row+0xbc0u));
                            if(secondClass==2u){
                                const int32_t n=load<int32_t>(s+0xe40u);
                                const int32_t q=(n<0?(n+3):n)>>2;
                                const int32_t a0=n-q*4+1;
                                const int32_t a3=q+1;
                                if(q==0 && a0==a3){
                                    matched=1u;
                                }else{
                                    const uint32_t records=load<uint32_t>(row+0xbccu);
                                    const uint32_t record=records+0x5c3cu+static_cast<uint32_t>(n)*0x124u;
                                    if(load<int16_t>(record+4u)==a3 && load<int16_t>(record+6u)==a0)matched=1u;
                                }
                            }
                        }
                        if(matched!=0u){(void)Common_SetWord2bcac0To6();store<uint32_t>(s+0xe4cu,0u);}
                    }
                }
            }
        }
        break;
    }
    case 9u: if(changed)setText706(s,2u,3u,0x2fc058u); break;
    case 10u: if(changed)setText706(s,3u,0x2a,0x2fc0e0u); break;
    case 11u: if(changed)setText706(s,0u,0x0b,0x2fc1c0u); break;
    case 12u: if(changed)setText706(s,2u,0x0d,0x2fc0a8u); break;
    case 13u: if(changed)setText706(s,2u,4u,0x2fc080u); break;
    case 14u:
        if(changed)setText706(s,3u,load<uint32_t>(s+0xe48u)!=0u?0x10u:0x0fu,
                              load<uint32_t>(s+0xe48u)!=0u?0x2fc460u:0x2fc488u);
        break;
    case 15u: if(changed)setText706(s,3u,6u,0x2fc4a8u); break;
    case 16u: if(changed)setText706(s,3u,7u,0x2fc4c8u); break;
    case 17u: if(changed)setText706(s,3u,8u,0x2fc4e8u); break;
    case 18u: if(changed)setText706(s,2u,0x0c,0x2fc508u); break;
    case 19u: if(changed)setText706(s,0u,9u,0x2fc520u); break;
    case 20u: if(changed)setText706(s,2u,0x0a,0x2fc538u); break;
    case 21u: {
        if(Common_WordsEqual_2bcabc_2bce74()!=0u){
            const uint32_t scene=ensureScene706();
            const uint32_t sceneData=load<uint32_t>(scene+0x1cu);
            (void)Game_MergeSceneSaveLoadRecords(gptr<uint32_t>(sceneData+0x0cu),gptr<const uint32_t>(load<uint32_t>(s+0xb94u)));
            (void)Game_ResetCgSlotStateBig_C01380(self);
            (void)Common_ClearTwoWords();
            store<uint32_t>(s+0xe30u,2u);
            (void)Common_C00842(6);
        }
        break;
    }
    case 23u: {
        if(!changed) break;
        (void)C01345();
        const uint32_t valid=Common_WordsEqual_2bcabc_2bce74();
        const uint32_t scene=ensureScene706();
        const uint32_t sceneData=load<uint32_t>(scene+0x1cu);
        if(valid!=0u)
            (void)Game_MergeSceneSaveLoadRecords(gptr<uint32_t>(sceneData+0x0cu),gptr<const uint32_t>(load<uint32_t>(s+0xb94u)));
        (void)Game_UpdateSceneFlags_C01344(self);
        copyBytes706(load<uint32_t>(s+0xb98u),sceneData+0x0cu,0x17fcu);
        (void)Common_C07365();
        break;
    }
    case 22u: case 39u: case 46u: break;
    case 24u: {
        if(changed){
            const uint32_t page=load<uint32_t>(s+0xe34u);
            if(page==3u)setText706(s,0u,0x2c,0x2fc2a8u);
            else if(page==4u)setText706(s,0u,0x13u,0x2fc2c8u);
            else setText706(s,0u,0x17u,0x2fc2c8u);
        }
        break;
    }
    case 25u: if(changed)setText706(s,3u,load<uint32_t>(s+0xe34u)==4u?0x12u:0x16u,0x2fc388u); break;
    case 26u: if(changed)setText706(s,2u,5u,0x2fc3d0u); break;
    case 27u: if(changed)setText706(s,3u,load<uint32_t>(s+0xe34u)==4u?0x11u:0x15u,0x2fc418u); break;
    case 28u: if(changed)setTextExt706(s,3u,0x1au,3u,4u,0u,0x2fc358u); break;
    case 29u: if(changed)setText706(s,3u,0x19u,0x2fc320u); break;
    case 30u: case 31u: if(changed)setText706(s,3u,load<uint32_t>(s+0xe34u)==4u?0x14u:0x18u,0x2fc2e8u); break;
    case 32u:
        store<uint32_t>(0x2da59cu,1u);
        (void)Game_ResetCgSlotStateBig_C01380(self);
        (void)Common_ClearTwoWords();
        store<uint32_t>(s+0xe30u,1u);
        break;
    case 33u: if(changed)setText706(s,3u,0x22u,0x2fc558u); break;
    case 34u: if(changed)setText706(s,0u,0x23u,0x2fc570u); break;
    case 35u: if(changed)setText706(s,2u,0x24u,0x2fc580u); break;
    case 36u: if(changed)setText706(s,2u,0x24u,0x2fc598u); break;
    case 37u:
        if(changed)setTextExt706(s,3u,0x29u,1u,2u,0u,0x2fc1d0u);
        break;
    case 38u: {
        if(!changed) break;
        (void)C01345();
        const uint32_t valid=Common_WordsEqual_2bcabc_2bce74();
        const uint32_t scene=ensureScene706();
        const uint32_t sceneData=load<uint32_t>(scene+0x1cu);
        if(valid!=0u)
            (void)Game_MergeSceneSaveLoadRecords(gptr<uint32_t>(sceneData+0x0cu),gptr<const uint32_t>(load<uint32_t>(s+0xb94u)));
        (void)Game_UpdateSceneFlags_C01344(self);
        copyBytes706(load<uint32_t>(s+0xb98u),sceneData+0x0cu,0x17fcu);
        (void)Common_C00964();
        break;
    }
    case 40u: if(changed)setText706(s,3u,0x2bu,0x2fc160u); break;
    case 42u: if(changed)setText706(s,3u,0x2au,0x2fc120u); break;
    case 43u: case 44u: if(changed)setText706(s,3u,0x2du,0x2fc268u); break;
    case 45u: if(changed)setText706(s,3u,0x2eu,0x2fc1f0u); break;
    }
    (void)sp;
    (void)Game_AdvanceCgChange_C01351(self);
}
GA2_END_DISC_NS
#endif
