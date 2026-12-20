#pragma once
#include <opxy/player/Player.hpp>

namespace hocket {
using namespace opxy;
constexpr u8 forkMax = 14;
static inline u32 fork_threshold(u8 index) { return index ? 8u * (index + 1) : 0; }
static inline u32 note_branches(u8 fork, u32 velocity) {
    const u32 threshold = fork_threshold(fork);
    return threshold ? (velocity >= threshold ? 1u : 2u) : 3u;
}

const u16 delay_values[] = {0,15,30,60,120,180,240,300,360,420,480,540,600,660,720,780,840,900,20,50,100,250,500};
const u32 delayChoices = sizeof(delay_values) / sizeof(delay_values[0]);
static inline u32 delay_steps(u32 index,u32 tempo) {
    return index<18 ? delay_values[index] : (delay_values[index]*(tempo?tempo:1200)+1250)/2500;
}
static inline u32 send_destination(const player::Controls& c, u32 send) {
    return player::choice(c.shift_value[send * 2], 9);
}
static inline u32 send_delay(const player::Controls& c, u32 send) {
    return delay_steps(player::choice(c.shift_value[send * 2 + 1], delayChoices), c.bpm_x10);
}
}
