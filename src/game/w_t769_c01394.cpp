#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x1542b8, mugen-1 0x1581d0, mugen-2 0x154bb0, eigou-1 0x15a198, eigou-2 0x159040; cluster C01394
// CScene_Movie vtable slot 3 ensures the shared movie manager exists before dispatch.
void CScene_Movie_vfn_3(gptr<void> self)
{
    (void)self;
    constexpr uint32_t slots[] = {0x2d3d84u, 0x2f0384u, 0x2d5884u, 0x2fe484u, 0x2f1444u};
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 8u, w114::kS1);
    uint32_t manager = ::ga2::load<uint32_t>(slots[GA2_DISC]);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    if (!manager) {
        manager = C00059(0xcu).addr;
        Common_InitMovieManager(gptr<void>(manager));
        ::ga2::store<uint32_t>(slots[GA2_DISC], manager);
    }
    C00473(gptr<void>(manager));
}
GA2_END_DISC_NS
