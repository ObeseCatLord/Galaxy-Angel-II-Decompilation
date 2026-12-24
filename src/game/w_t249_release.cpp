// Model collection release callbacks.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/data_addr_n6_b.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
namespace
{
    void releaseListed249(gptr<void> self, bool keepObjectArgument)
    {
        const uint32_t slot = self.addr + 0x60u;
        const uint32_t collection = load<uint32_t>(kData_ObjPtr_2b6640);
        Common_RemoveWordFromList28_C00429(gptr<void>(load<uint32_t>(collection + 4u)), load<uint32_t>(slot));
        const uint32_t object = load<uint32_t>(slot);
        if (object != 0u)
        {
            const uint32_t table = load<uint32_t>(object + 0x1cu) + 8u;
            const uint32_t adjusted = object + static_cast<uint32_t>(load<int16_t>(table));
            const auto sx = [](uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); };
            const uint32_t function = load<uint32_t>(table + 4u);
            if (keepObjectArgument)
                (void)::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(function, sx(adjusted), 3u, sx(object));
            else
                (void)::ga2::call<uint64_t(uint64_t, uint64_t)>(function, sx(adjusted), 3u);
        }
    }
}
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x1864f0, mugen-1 0x193230, mugen-2 0x187f90, eigou-1 0x1988c0, eigou-2 0x193d90; cluster C02234
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C02234(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, false);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x193fd8, eigou-1 0x199678, eigou-2 0x194b38; cluster C02241
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C02241(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, false);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x1892c0, mugen-1 0x1968f0, mugen-2 0x18ad60, eigou-1 0x19bfa0, eigou-2 0x197450; cluster C02277
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C02277(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, false);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x19e978, eigou-1 0x1a3e38, eigou-2 0x19f500; cluster C02363
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C02363(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, false);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1a0590, eigou-1 0x1a5a80, eigou-2 0x1a1118; cluster C02370
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C02370(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, false);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1a5ee8, eigou-1 0x1ab488, eigou-2 0x1a6a70; cluster C02410
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C02410(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, false);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x1b22e0; cluster C02523
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C02523(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, false);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x1c16e8, mugen-1 0x1c5cf0, mugen-2 0x1c3188, eigou-1 0x1cd2b8, eigou-2 0x1c6888; cluster C02996
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C02996(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, false);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x1c2338, mugen-1 0x1c6910, mugen-2 0x1c3dd8, eigou-1 0x1cdf00, eigou-2 0x1c74a8; cluster C03003
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C03003(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, false);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x1c64d0, mugen-1 0x1cab50, mugen-2 0x1c7f70, eigou-1 0x1d21b0, eigou-2 0x1cb6e8; cluster C03036
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C03036(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, false);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1df570, eigou-1 0x1e7070, eigou-2 0x1e0108; cluster C03172
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C03172(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, false);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b6bb0, mugen-2 0x1b8650; cluster C07095
// Remove the object from the collection and invoke its adjusted virtual destructor.
void Game_ReleaseListedObject_C07095(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    releaseListed249(self, true);
    (void)Game_SetTwoWordsOne_C01910(gptr<void>(load<uint32_t>(self.addr + 0xe4u)));
}
#endif

GA2_END_DISC_NS
