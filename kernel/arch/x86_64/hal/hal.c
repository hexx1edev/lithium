#include <hal/hal.h>

void hal_halt() {
    for (;;) {
        asm (
            "cli\n\t"
            "hlt"
        );
    }
}