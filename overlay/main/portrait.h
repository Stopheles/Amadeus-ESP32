#pragma once
#include <cstdint>
namespace portrait {
inline int mouth(int volume) {
    return volume>=27 ? 3 : volume>=12 ? 2 : volume>=4 ? 1 : 0;
}
inline int blink(uint32_t elapsed) {
    return elapsed<85 ? 1 : elapsed<200 ? 2 : elapsed<300 ? 3 : 0;
}
}
