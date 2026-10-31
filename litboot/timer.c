#include "timer.h"

static inline uint64_t timer_ticks() {
    uint64_t ticks;

    __asm__ volatile (
        "csrr %0, time"
        : "=r"(ticks)
    );

    return ticks;
}

uint64_t timer_milliseconds() {
    uint64_t ticks = timer_ticks();

    return ticks / (timebase_frequency / 1000);
}