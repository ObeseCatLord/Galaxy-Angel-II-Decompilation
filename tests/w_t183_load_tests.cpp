// t183: C04129 (the image loading job step).
#include "w_t183_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t183test;

    namespace
    {
        constexpr uint32_t kSource = 0x00c10000u, kImage = kSource + 0xc0u, kJob = 0x00c20000u, kPool = 0x00c30000u,
                           kLinks = 0x00c40000u, kNames = 0x00c50000u, kNodes = 0x00c60000u, kScratch = 0x00c70000u,
                           kRasterRecords = 0x00c80000u, kCopies = 0x00c90000u;

        void seedStrings()
        {
            text(kData_Str_Agi_t183, ".agi");
            text(kData_Str_Empty_t183, "");
            text(kData_Str_C04129File_t183, "file.c");
            text(kData_Str_TmpBuf_t183, "TMPBUF");
        }
        // texture nodes on the list, searched by name
        void seedNodes(const std::vector<const char *> &names)
        {
            uint32_t previous = kData_NodeList_7fb700;
            for (uint32_t i = 0; i < names.size(); ++i)
            {
                const uint32_t node = kNodes + 0x80u * i;
                put32(previous, node + 0x1cu);
                previous = node + 0x1cu;
                text(node + 0x34u, names[i]);
                put32(node + 0x18u, 1u);
            }
            put32(previous, kData_NodeList_7fb700);
        }
        std::string nameOf(uint32_t path)
        {
            (void)Axl_SplitPathParts(gptr<const char>(path), gptr<char>(0u), gptr<char>(0u), gptr<char>(kScratch),
                                     gptr<char>(0u), gptr<char>(0u), 0x80);
            return std::string(reinterpret_cast<const char *>(mem(kScratch)));
        }
    }

    int runW183LoadRelease()
    {
        const int before = counters().failures;
        const char *const paths[] = {"d/a.agi", "b.tga", ".agi", "ab", "x/missing.agi", "c.agi"};
        for (const bool guest : {false, true})
            for (const uint64_t state : {uint64_t{0}, uint64_t{2}, uint64_t{3}, uint64_t{4}, uint64_t{5}, uint64_t{0x100000000ull},
                                         uint64_t{0x100000001ull}})
                for (const bool full : {false, true})
                {
                    World w;
                    GA2T_CHECK(w.env.ok);
                    seedStrings();
                    seedDefaultHeap();
                    seedPushPool();
                    for (uint32_t i = 0; i < 6u; ++i)
                        text(kNames + 0x40u * i, paths[i]);
                    const std::string first = nameOf(kNames), last = nameOf(kNames + 0x140u);
                    seedNodes({last.c_str(), first.c_str()});
                    for (uint32_t i = 0; i < 6u; ++i)
                        put32(kJob + 0x400u + 16u * i, kNames + 0x40u * i);
                    AxlFixedMemPool_Init(gptr<void>(kPool + 0xd4u), kJob, 0x200, 0x100);
                    const uint32_t job = AxlFixedMemPool_Alloc(gptr<void>(kPool + 0xd4u)).addr;
                    const std::vector<uint32_t> empty = heapState();
                    const uint32_t buffer = full ? heapBlock(0x40u) : 0u;
                    const uint32_t previousLink = kLinks, next = kLinks + 0x100u;
                    put32(job, next);
                    put32(job + 4u, previousLink);
                    text(job + 8u, "job");
                    for (uint32_t o = 0x18u; o <= 0x30u; o += 4u)
                        put32(job + o, 0x55u);
                    put32(job + 0x20u, full ? 6u : 0xffffffffu);
                    put32(job + 0x24u, buffer);
                    put32(job + 0x3cu, kJob + 0x400u);

                    const uint64_t result = invoke<&Game_StepImageLoadJob_C04129>(
                        w.env, guest, kAddr_Game_StepImageLoadJob_C04129, uint64_t{0x999u}, gptr<void>(kSource), state,
                        gptr<void>(kPool), gptr<void>(job));
                    GA2T_CHECK(result == 0u);
                    GA2T_CHECK(w.env.preserved());
                    if (state >= 5u)
                    {
                        GA2T_CHECK(get32(job + 0x18u) == 0x55u && get32(job) == next && pushed().empty());
                        continue;
                    }
                    std::vector<uint32_t> want;
                    if (full)
                        want = {kNodes + 0x80u, kNodes};
                    GA2T_CHECK(pushed() == want);
                    GA2T_CHECK(heapState() == empty);
                    GA2T_CHECK(get32(previousLink) == next && get32(next + 4u) == previousLink);
                    GA2T_CHECK(get32(kPool + 0xd4u + 0x10u) == job && get32(kPool + 0xd4u + 0xcu) == 2u);
                    GA2T_CHECK(get32(job + 0x18u) == 0u && get32(job + 0x20u) == 0xffffffffu && get32(job + 0x1cu) == 0u &&
                               get32(job + 0x24u) == 0u && get32(job + 0x28u) == 0u && get32(job + 0x2cu) == 0u &&
                               get32(job + 0x30u) == 0u && mem(job + 8u)[0] == 0u);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183LoadRelease);

    int runW183LoadStep()
    {
        const int before = counters().failures;
        enum Case { kBusy, kAllPlain, kKnown, kPlainCreate, kPacked, kPackedGrow, kPackedFirst, kRestartPast };
        for (const bool guest : {false, true})
            for (const Case which : {kBusy, kAllPlain, kKnown, kPlainCreate, kPacked, kPackedGrow, kPackedFirst, kRestartPast})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                seedStrings();
                seedDefaultHeap();
                seedTextures(4u);
                const std::vector<uint32_t> empty = heapState();
                // image table: two entries, {name offset, data offset, size, packed size}
                const uint32_t table = 0x40u, strings = 0x100u;
                put32(kImage, 0x53545346u);
                put32(kImage + 4u, 2u);
                put32(kImage + 8u, table);
                put32(kImage + 0xcu, strings);
                text(kImage + strings, "readme");
                text(kImage + strings + 0x20u, "tex/pic.agi");
                const std::string key = nameOf(kImage + strings + 0x20u);
                seedNodes(which == kKnown ? std::vector<const char *>{key.c_str()} : std::vector<const char *>{"other"});
                // the picture the second entry names, stored or as an ARZ block
                constexpr uint32_t kPictureAt = 0x1000u, kBytes = 0x120u;
                std::vector<uint8_t> picture(kBytes, 0u);
                image(kScratch + 0x100u, 0x20u, 0x00u, 8u, 8u);
                std::memcpy(picture.data(), mem(kScratch + 0x100u), 0x1cu);
                for (uint32_t i = 0x20u; i < kBytes; ++i)
                    picture[i] = static_cast<uint8_t>(i ^ 0x5au);
                const bool packed = which == kPacked || which == kPackedGrow || which == kPackedFirst;
                const std::vector<uint8_t> block = arzBlock(picture, 0, false);
                const std::vector<uint8_t> &stored = packed ? block : picture;
                std::memcpy(mem(kImage + kPictureAt), stored.data(), stored.size());
                const uint32_t entries[2][4] = {{0u, 0x2000u, 7u, 0u},
                                                {0x20u, kPictureAt, kBytes,
                                                 packed ? static_cast<uint32_t>(block.size()) : 0u}};
                for (uint32_t i = 0; i < 2u; ++i)
                    for (uint32_t k = 0; k < 4u; ++k)
                        put32(kImage + table + 16u * i + 4u * k, entries[i][k]);
                if (which == kAllPlain)
                    text(kImage + strings + 0x20u, "tex/pic.bin");
                // texture copies go through the default record and a stub
                put32(kData_RasterOwner_t171, 0x31u);
                put32(kData_RasterOwner_t171 + 4u, stubAddress(0));
                stubs().results[0] = {kCopies};

                put32(kSource + 0x80u, 0x11u);
                put32(kSource + 0x84u, 0x22u);
                put32(kJob + 0x1cu, which == kBusy ? 1u : 0u);
                put32(kJob + 0x2cu, 100u);
                // fresh job (index -1), or resumed with the table already set up
                const bool fresh = which != kPackedGrow && which != kPacked && which != kRestartPast;
                put32(kJob + 0x20u, fresh ? 0xffffffffu : which == kRestartPast ? 2u : 1u);
                if (!fresh)
                {
                    for (uint32_t i = 0; i < 2u; ++i)
                        put32(kImage + table + 16u * i, kImage + strings + entries[i][0]);
                    put32(kJob + 0x34u, kImage);
                    put32(kJob + 0x38u, 2u);
                    put32(kJob + 0x3cu, kImage + table);
                }
                uint32_t buffer = 0u;
                if (which == kPacked || which == kPackedGrow || which == kRestartPast)
                {
                    const uint32_t capacity = which == kPackedGrow ? 0x20u : 0x200u;
                    buffer = heapBlock(capacity);
                    put32(kJob + 0x24u, buffer);
                    put32(kJob + 0x28u, capacity);
                }

                const uint64_t result = invoke<&Game_StepImageLoadJob_C04129>(
                    w.env, guest, kAddr_Game_StepImageLoadJob_C04129, uint64_t{0}, gptr<void>(kSource), uint64_t{1},
                    gptr<void>(kPool), gptr<void>(kJob));
                GA2T_CHECK(w.env.preserved() && w.lastBreak() == 0u);
                if (which == kBusy)
                {
                    GA2T_CHECK(result == 0u && get32(kJob + 0x20u) == 0xffffffffu && get32(kJob + 0x2cu) == 100u);
                    continue;
                }
                if (fresh)
                    GA2T_CHECK(get32(kJob + 0x34u) == kImage && get32(kJob + 0x38u) == 2u && get32(kJob + 0x3cu) == kImage + table &&
                               get32(kJob + 0x18u) == kSource && get32(kImage + table + 16u) == kImage + strings + 0x20u);
                const bool done = which == kAllPlain || which == kRestartPast;
                // a step that handles the last entry leaves index == count and goes on to the end at once
                GA2T_CHECK(result == (which == kRestartPast || which == kAllPlain ? 0u : 0u));
                GA2T_CHECK(get32(kJob + 0x20u) == 2u && get32(kJob + 0x1cu) == 1u);
                GA2T_CHECK(get32(kJob + 0x2cu) == (done ? 100u : 100u + kBytes));
                GA2T_CHECK(get32(kJob + 0x24u) == 0u);
                if (which == kKnown)
                    GA2T_CHECK(get32(kNodes + 0x18u) == 2u);
                const bool created = which == kPlainCreate || packed;
                GA2T_CHECK(stubs().seen.size() == (created ? 1u : 0u));
                if (created && stubs().seen.size() == 1u)
                {
                    GA2T_CHECK(stubs().seen[0].a0 == 0x31u && stubs().seen[0].a1 == 0x100u);
                    GA2T_CHECK(std::memcmp(mem(kCopies), picture.data() + 0x20u, 0x100u) == 0);
                    const uint32_t tag = static_cast<uint32_t>(stubs().seen[0].a3);
                    GA2T_CHECK(std::string(reinterpret_cast<const char *>(mem(tag))) == "I:" + key);
                }
                GA2T_CHECK(heapState() == empty);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183LoadStep);
}
GA2_END_DISC_NS
