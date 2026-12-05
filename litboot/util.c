#include "util.h"
#include <stdarg.h>
#include <printf.h>
#include <generated/autoconf.h>

static void efi_printf(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console, const char* fmt, ...) {
#ifdef CONFIG_LITBOOT_VERBOSE
    char buf[512];
    CHAR16 wbuf[1024];

    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    if (n <= 0)
        return;

    UINTN len = 0;
    for (int i = 0; i < n && buf[i] != '\0'; i++) {
        if (buf[i] == '\n')
            wbuf[len++] = L'\r';
        if (buf[i] != '\r')
            wbuf[len++] = (CHAR16)(UINT8)buf[i];
    }
    wbuf[len] = L'\0';

    console->OutputString(console, wbuf);
#endif
}