#pragma once
#include <cstdint>

namespace t309 {
inline uint32_t movieBytes(int32_t width, int32_t height) {
    const uint32_t pixels=static_cast<uint32_t>(width)*static_cast<uint32_t>(height);
    const auto round=[](uint32_t n) {
        uint32_t v=n+63u;
        if(static_cast<int32_t>(v)<0) v=n+126u;
        return static_cast<uint32_t>(static_cast<int32_t>(v)>>6)<<6;
    };
    // The decoder reserves 0x2800 bytes before aligning its second region.
    const int32_t half=static_cast<int32_t>(pixels*9u)/2;
    return round(pixels*4u)+round(static_cast<uint32_t>(half)+0x2800u)+0x30880u;
}
}
