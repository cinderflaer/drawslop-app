/* Minimal C shim for generated GLSL ES 3.20 shader table & GL helpers (owned by graphics-eng in Wave 1B). */
#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t dslx_shader_count(void);
const char *dslx_shader_src(const uint8_t *name, size_t len);

#ifdef __cplusplus
}
#endif
