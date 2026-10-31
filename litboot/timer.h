#pragma once

#include <stdint.h>
#include <stdbool.h>

static uint64_t timebase_frequency = 10000000;

uint64_t timer_milliseconds();