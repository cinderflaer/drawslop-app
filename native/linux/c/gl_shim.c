#include "gl_shim.h"
#include "glsl.h"
#include <string.h>

uint32_t dslx_shader_count(void) {
    return (uint32_t)(sizeof(GLSL) / sizeof(GLSL[0]));
}

const char *dslx_shader_src(const uint8_t *name, size_t len) {
    if (!name || len == 0) return NULL;
    size_t n = sizeof(GLSL) / sizeof(GLSL[0]);
    for (size_t i = 0; i < n; i++) {
        if (strlen(GLSL[i].name) == len && memcmp(GLSL[i].name, name, len) == 0) {
            return GLSL[i].src;
        }
    }
    return NULL;
}
