// t218: a path builder, the destructor of a three-container object and a debug option menu's drawing.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t218.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    using ::ga2::at;
    using ::ga2::load;
    using ::ga2::store;

    constexpr unsigned kS6_218x = 22u, kS7_218x = 23u, kFp_218x = 30u;

    uint64_t sx218x(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    void release218(uint32_t payload)
    {
        (void)C00024(gptr<void>(kData_Obj_Heap_t218), gptr<void>(payload), static_cast<uint64_t>(kData_Str_VectorFile_t218),
                     0x86u);
    }

    // erase(begin, end) of a vector {+4 begin, +8 end}: moves the empty tail down and takes the length off the end.
    // Returns the old begin and the new end.
    struct Cleared218
    {
        uint32_t begin;
        uint32_t end;
    };
    Cleared218 moveTail218(uint32_t vector)
    {
        const uint32_t begin = at<uint32_t>(vector + 4u);
        const uint32_t end = at<uint32_t>(vector + 8u);
        (void)Libc_memmove(gptr<void>(begin), gptr<const void>(end), 0u);
        return Cleared218{begin, at<uint32_t>(vector + 8u) - (end - begin)};
    }

    // the virtual delete through the vtable whose address is at `vtableField` of `object`: slot +8 (adjustment, function)
    void destroy218(uint32_t object, uint32_t vtableField)
    {
        const uint32_t slot = at<uint32_t>(object + vtableField) + 8u;
        const int32_t adjust = load<int16_t>(slot);
        const uint32_t function = at<uint32_t>(slot + 4u);
        (void)::ga2::call<uint64_t(uint64_t, uint64_t)>(function, sx218x(object + static_cast<uint32_t>(adjust)), 3u);
    }
}

// orig zettai 0x00120d78, mugen-1 0x00120f90, mugen-2 0x00120df8, eigou-1 0x00120f90, eigou-2 0x00120f90; cluster C00571
// Descriptive name. Splits `source` into directory, name and extension; `path` = directory + name + suffix + extension,
// `label` = stem + suffix. Returns label. Frame 0x1c0 holds the three parts at +0, +0x80 and +0x100. (The cluster's other
// bytes are leaf helpers the entry does not reach.)
gptr<char> Common_BuildSuffixedPaths_C00571(gptr<char> path, gptr<char> label, gptr<const char> source,
                                            gptr<const char> stem, gptr<const char> suffix)
{
    ::ga2::GuestFrame frame(0x1c0u);
    w114::save(frame, 0x188u, w114::kS1);
    w114::save(frame, 0x190u, w114::kS2);
    w114::save(frame, 0x180u, w114::kS0);
    w114::save(frame, 0x198u, w114::kS3);
    w114::save(frame, 0x1a0u, w114::kS4);
    w114::save(frame, 0x1a8u, w114::kS5);
    w114::save(frame, 0x1b0u, w114::kRa);
    const gptr<char> directory(frame.addr());
    const gptr<char> name(frame.addr() + 0x80u);
    const gptr<char> extension(frame.addr() + 0x100u);
    (void)Axl_SplitPathParts(source, gptr<char>(0u), directory, name, extension, gptr<char>(0u), 0x80);
    (void)Libc_strcpy(path, gptr<const char>(directory.addr));
    (void)Libc_strcat(path, gptr<const char>(name.addr));
    (void)Libc_strcat(path, suffix);
    (void)Libc_strcat(path, gptr<const char>(extension.addr));
    (void)Libc_strcpy(label, stem);
    return Libc_strcat(label, suffix);
}

// orig zettai 0x001166f0, mugen-1 0x001167c8, mugen-2 0x00116770, eigou-1 0x001167c8, eigou-2 0x001167c8; cluster C00396
// Descriptive name. Destructor of an object holding three containers: +0x54 a vector of pointers to vectors of objects
// (each deleted through its vtable at +0x1c), +0x20 a vector of objects (vtable at +8), +0x40 a vector of records (+0x18
// an animation). The containers are cleared and their buffers released, then the buffer at +0x34; bit 0 of `flags`
// releases the object. Returns v0 as left.
uint64_t Common_DestroyContainerObject_C00396(gptr<void> self, uint32_t flags)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x48u, w114::kS5);
    w114::save(frame, 0x50u, kS6_218x);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x58u, kS7_218x);
    w114::save(frame, 0x60u, kFp_218x);
    w114::save(frame, 0x68u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t object = self.addr;
    const uint32_t outer = object + 0x54u;
    uint32_t cursor = at<uint32_t>(outer + 4u);
    store<uint32_t>(sp + 0x14u, flags);
    at<uint32_t>(object + 0x1cu) = kData_Vtbl_ContainerObject_t218;

    if (cursor != at<uint32_t>(outer + 8u))
    {
        do
        {
            const uint32_t inner = at<uint32_t>(cursor);
            {
                uint32_t item = at<uint32_t>(inner + 4u);
                uint32_t end = at<uint32_t>(inner + 8u);
                while (item != end)
                {
                    const uint32_t element = at<uint32_t>(item);
                    item += 4u;
                    if (element != 0u)
                    {
                        destroy218(element, 0x1cu);
                        end = at<uint32_t>(at<uint32_t>(cursor) + 8u);
                    }
                }
            }
            const uint32_t vector = at<uint32_t>(cursor);
            const uint32_t begin = at<uint32_t>(vector + 4u);
            const uint32_t end = at<uint32_t>(vector + 8u);
            (void)Libc_memmove(gptr<void>(begin), gptr<const void>(end), 0u);
            const uint32_t newEnd = at<uint32_t>(vector + 8u) - (end - begin);
            const uint32_t held = at<uint32_t>(cursor);
            store<uint32_t>(sp, begin);
            store<uint32_t>(vector + 8u, newEnd);
            if (held != 0u)
            {
                const uint32_t buffer = at<uint32_t>(held + 4u);
                store<uint32_t>(sp, buffer);
                if (buffer != 0u)
                    release218(buffer);
                (void)C00060(gptr<void>(held));
            }
            cursor += 4u;
        } while (cursor != at<uint32_t>(outer + 8u));
    }
    {
        const Cleared218 cleared = moveTail218(outer);
        const uint32_t objects = object + 0x20u;
        // the second vector's begin and end are read before the first one's end is written back
        uint32_t item = at<uint32_t>(objects + 4u);
        const uint32_t end = at<uint32_t>(objects + 8u);
        at<uint32_t>(outer + 8u) = cleared.end;
        store<uint32_t>(sp + 4u, cleared.begin);
        if (item != end)
        {
            do
            {
                const uint32_t element = at<uint32_t>(item);
                item += 4u;
                if (element != 0u)
                    destroy218(element, 8u);
            } while (item != at<uint32_t>(objects + 8u));
        }
    }
    const uint32_t objects = object + 0x20u;
    const uint32_t records = object + 0x40u;
    {
        const Cleared218 cleared = moveTail218(objects);
        uint32_t item = at<uint32_t>(records + 4u);
        const uint32_t end = at<uint32_t>(records + 8u);
        at<uint32_t>(objects + 8u) = cleared.end;
        store<uint32_t>(sp + 8u, cleared.begin);
        if (item != end)
        {
            do
            {
                const uint32_t record = at<uint32_t>(item);
                const uint32_t animation = at<uint32_t>(record + 0x18u);
                if (animation != 0u)
                    (void)AxlAnimDestroy(sx218x(animation));
                (void)C00060(gptr<void>(at<uint32_t>(item)));
                item += 4u;
            } while (item != at<uint32_t>(records + 8u));
        }
    }
    {
        const Cleared218 cleared = moveTail218(records);
        const uint32_t buffer = at<uint32_t>(outer + 4u);
        store<uint32_t>(sp + 0xcu, cleared.begin);
        store<uint32_t>(sp + 4u, buffer);
        at<uint32_t>(records + 8u) = cleared.end;
        if (buffer != 0u)
            release218(buffer);
    }
    {
        const uint32_t buffer = at<uint32_t>(records + 4u);
        store<uint32_t>(sp + 0xcu, buffer);
        if (buffer != 0u)
            release218(buffer);
    }
    {
        const uint32_t buffer = at<uint32_t>(object + 0x34u);
        store<uint32_t>(sp + 0x10u, buffer);
        if (buffer != 0u)
            release218(buffer);
    }
    {
        const uint32_t buffer = at<uint32_t>(objects + 4u);
        store<uint32_t>(sp + 8u, buffer);
        if (buffer != 0u)
            release218(buffer);
    }
    const uint32_t release = load<uint32_t>(sp + 0x14u);
    at<uint32_t>(object + 0x1cu) = kData_Vtbl_ContainerBase_t218;
    if ((release & 1u) != 0u)
        return C00060(self);
    return sx218x(kData_Vtbl_ContainerBase_t218);
}

// orig zettai 0x00200198, mugen-1 0x00219838, mugen-2 0x00201c40, eigou-1 0x00226438, eigou-2 0x0021a8a8; cluster C04093
// Descriptive name. Draws an option menu: a title bar, a box, a scroll bar and up to 20 rows from the scroll position
// (+0x4c), the row at +0x50 highlighted. A row (0x20 bytes, vector at +0x54) is +0 the label, +4 its kind (0 number,
// 1 a choice from the string table at +0x1c, 2 on/off), +0x10 the value. Nothing is drawn while +0x48 is 0.
void Game_DrawOptionMenu_C04093(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x40u, kS6_218x);
    w114::save(frame, 0x48u, kS7_218x);
    w114::save(frame, 0x50u, kFp_218x);
    w114::save(frame, 0x58u, w114::kRa);
    store<float>(frame.addr() + 0x68u, ::ga2::g_env.ctx->f[21]);
    store<float>(frame.addr() + 0x60u, ::ga2::g_env.ctx->f[20]);
    const uint32_t menu = self.addr;
    if (at<uint32_t>(menu + 0x48u) == 0u)
        return;
    const uint32_t rows = menu + 0x54u;
    const int32_t shownEnd = static_cast<int32_t>(at<uint32_t>(menu + 0x4cu) + 0x14u);
    const uint32_t first = at<uint32_t>(rows + 4u);
    const int32_t count = static_cast<int32_t>(at<uint32_t>(rows + 8u) - first) >> 5;
    const int32_t last = shownEnd < count ? shownEnd : count;

    const auto text = [](uint32_t color, uint32_t address, float x, float y) {
        (void)Common_DrawSjisTextNoOutline_C00288(0x00ffffffu, 0x12, color, gptr<const uint8_t>(address), x, y);
    };

    Common_FillRect_C00301(0x76, 0x18, 0x1b8, 0x12, 0x80d0d0d0u);
    text(0x80000000u, kData_Str_MenuTitle_t218, 122.0f, 24.0f);
    Common_FillRect_C00301(0x76, 0x2a, 0x1b8, 0x198, 0x60000000u);

    // the scroll bar: its thumb's offset and height on a 408 pixel track
    const uint32_t top = at<uint32_t>(menu + 0x4cu);
    const int32_t offset = static_cast<int32_t>(top * 0x198u);
    const int32_t height = static_cast<int32_t>((static_cast<uint32_t>(last) - top) * 0x198u);
    if (count == 0)
        trap::breakAt(kAddr_Game_DrawOptionMenu_C04093 + 0x100u, kAddr_Game_DrawOptionMenu_C04093 + 0xfcu);
    const int32_t thumbTop = trap::divLo(offset, count);
    const int32_t thumbHeight = trap::divLo(height, count);
    Common_FillRect_C00301(0x226, 0x2a, 8, 0x198, 0x80303030u);
    Common_FillRect_C00301(0x226, static_cast<int32_t>(static_cast<uint32_t>(thumbTop) + 0x2au), 8, thumbHeight,
                           0x80606060u);

    int32_t row = static_cast<int32_t>(at<uint32_t>(menu + 0x4cu));
    if (!(row < last))
        return;
    store<uint32_t>(frame.addr(), 0x80808080u);
    int32_t line = 0x2e;
    do
    {
        const uint32_t chosen = at<uint32_t>(menu + 0x50u);
        const float y = static_cast<float>(line);
        const uint32_t base = at<uint32_t>(rows + 4u);
        const uint32_t offsetOfRow = static_cast<uint32_t>(row) << 5;
        const uint32_t other = load<uint32_t>(frame.addr());
        const uint32_t color = (chosen ^ static_cast<uint32_t>(row)) != 0u ? other : 0x80000080u;
        text(color, at<uint32_t>(base + offsetOfRow), 122.0f, y);
        const uint32_t entry = at<uint32_t>(rows + 4u) + offsetOfRow;
        const int32_t kind = at<int32_t>(entry + 4u);
        if (kind == 0)
        {
            const uint32_t value = at<uint32_t>(entry + 0x10u);
            // a4 is t0, the value (loaded in the delay slot of the kind test). a5..a7 (t1..t3) and f14..f19 are
            // whatever the previous callee left, unknown here; "%d" reads only a4.
            (void)Common_PrintAlignedText_C00279(0x00ffffffu, 0x12, color, gptr<const char>(kData_Str_MenuNumber_t218),
                                                 sx218x(value), 0u, 0u, 0u, 410.0f, y, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                 0.0f);
        }
        else if (kind == 1)
        {
            const int32_t choice = at<int32_t>(entry + 0x10u);
            const uint32_t table = at<uint32_t>(entry + 0x1cu);
            uint32_t label = kData_Str_MenuNoChoice_t218;
            if (choice >= 0)
            {
                const uint32_t begin = at<uint32_t>(table + 4u);
                const uint32_t total =
                    static_cast<uint32_t>(static_cast<int32_t>(at<uint32_t>(table + 8u) - begin) >> 3);
                if (static_cast<uint32_t>(choice) < total)
                    label = at<uint32_t>(begin + (static_cast<uint32_t>(choice) << 3) + 4u);
            }
            text(color, label, 410.0f, y);
        }
        else if (kind == 2)
        {
            const uint32_t value = at<uint32_t>(entry + 0x10u);
            text(color, value != 0u ? kData_Str_MenuOn_t218 : kData_Str_MenuOff_t218, 410.0f, y);
        }
        ++row;
        line += 0x14;
    } while (row < last);
}

GA2_END_DISC_NS
