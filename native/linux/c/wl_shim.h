/* Minimal C shim for Wayland protocols/variadic marshaling, xkbcommon, FreeType/Fontconfig, and libpng/libturbojpeg. */
#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t kind, dev, id, flags, key, t;
    float x, y, p, tx, ty, tw;
} DslxEv;

typedef struct {
    float u0, v0, u1, v1, w, h, ox, oy, adv;
} DslxGlyph;

uint32_t dslx_wl_shim_version(void);

/* Wayland window & input */
int32_t dslx_wl_open(uint32_t init_w, uint32_t init_h);
void dslx_wl_close(void);
uint64_t dslx_wl_display(void);
uint64_t dslx_wl_surface(void);
void dslx_wl_dims(float *out_w, float *out_h, float *out_scale);
int32_t dslx_wl_take_resized(float *out_w, float *out_h, float *out_scale);
int32_t dslx_wl_is_open(void);
int32_t dslx_wl_is_closing(void);
void dslx_wl_set_title(const uint8_t *title, size_t len);
void dslx_wl_set_cursor(uint32_t kind);
int32_t dslx_wl_toggle_fullscreen(void);
int32_t dslx_wl_pump(uint32_t wait_ms);
int32_t dslx_wl_peek(void);
int32_t dslx_wl_pop_event(DslxEv *out);
void dslx_wl_push_synthetic(uint32_t kind, uint32_t key);

/* Persistent glyph table + simple host state */
void dslx_glyphs_store(const DslxGlyph *src, size_t count);
void dslx_glyphs_load(DslxGlyph *dst, size_t count);
int32_t dslx_opened_claim(void);
void dslx_export_timer_set(uint64_t ns);
uint64_t dslx_export_timer_get(void);

/* Fontconfig + FreeType minimal rasterizer */
int32_t dslx_fc_find_font(int32_t weight, uint8_t *out_path, size_t out_cap);
uint64_t dslx_ft_open(const uint8_t *path, size_t path_len, uint32_t px_size);
void dslx_ft_close(uint64_t face);
void dslx_ft_face_metrics(uint64_t face, int32_t *out_ascender, int32_t *out_height);
int32_t dslx_ft_render_char(uint64_t face, uint32_t ch, uint8_t *out_buf, size_t buf_cap, int32_t *out_metrics);

/* PNG & JPEG probe/decode/encode via libpng + libturbojpeg */
int32_t dslx_png_probe(const uint8_t *data, size_t len, uint32_t *out_w, uint32_t *out_h);
int32_t dslx_png_decode_rgba(const uint8_t *data, size_t len, uint8_t *out_rgba, size_t out_cap);
int32_t dslx_png_encode_file(const uint8_t *path, size_t path_len, uint32_t w, uint32_t h, const uint8_t *rgba, size_t rgba_len);
int32_t dslx_jpeg_probe(const uint8_t *data, size_t len, uint32_t *out_w, uint32_t *out_h);
int32_t dslx_jpeg_decode_rgba(const uint8_t *data, size_t len, uint8_t *out_rgba, size_t out_cap);
int32_t dslx_jpeg_encode_file(const uint8_t *path, size_t path_len, uint32_t w, uint32_t h, const uint8_t *rgba, size_t rgba_len, int32_t quality);

#ifdef __cplusplus
}
#endif
