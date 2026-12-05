#include "config.h"
#include <memory.h>
#include <string.h>
#include <util.h>

static char* trim(char* str) {
    while (isspace((unsigned char)*str))
        str++;

    char* end = str + strlen(str);

    while (end > str && isspace((unsigned char)end[-1]))
        end--;

    *end = '\0';

    return str;
}

bool config_parse(config_t* out, char* config, EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console) {
    const char* line = config;

    while (*line) {
        const char* end = strchr(line, '\n');

        if (!end)
            end = line + strlen(line);

        size_t len = (size_t)(end - line);

        if (len >= 512) {
            efi_eprintf(console, "config: line is too long!\r\n");
            return false;
        }

        char buffer[512];

        memcpy(buffer, line, len);
        buffer[len] = '\0';

        line = *end ? end + 1 : end;

        char* comment = strchr(buffer, '#');

        if (comment)
            *comment = '\0';

        char* content = trim(buffer);

        if (*content == '\0')
            continue;

        char* colon = strchr(content, ':');

        if (!colon) {
            efi_eprintf(console, "config: missing ':' in line: %s\r\n", buffer);
            return false;
        }

        *colon = '\0';

        char* key = trim(content);
        char* value = trim(colon + 1);

        if (*key == '\0') {
            efi_eprintf(console, "config: empty key in line: %s\r\n", buffer);
            return false;
        }

        if (strcmp(key, "kernel") == 0) {
            if (strlen(value) >= sizeof(out->kernel_path)) {
                efi_eprintf(console, "config: kernel path is too long!\r\n");
                return false;
            }

            strcpy(out->kernel_path, value);
        }
    }

    return true;
}