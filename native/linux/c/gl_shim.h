/* Minimal C shim for generated GLSL ES 3.20 shader table & GL/EGL proc/ptr glue. */
#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Generated GLSL ES 3.20 shader table lookup (target/linux/glsl.h) */
uint32_t dslx_shader_count(void);
const char *dslx_shader_src(const uint8_t *name, size_t len);
size_t dslx_shader_src_len(const uint8_t *name, size_t len);

/* Persistent GPU state pointer slot & raw heap allocation */
uint64_t dslx_gpu_state_get(void);
void dslx_gpu_state_set(uint64_t ptr);
uint64_t dslx_alloc(uint64_t bytes);
uint64_t dslx_realloc(uint64_t ptr, uint64_t bytes);
void dslx_free(uint64_t ptr);
void dslx_memcpy(uint64_t dst, uint64_t src, uint64_t bytes);
void dslx_memset(uint64_t dst, uint32_t val, uint64_t bytes);
uint64_t dslx_clock_ns(void);

/* EGL attribute-list wrappers & pre-init */
void dslx_egl_preinit(void);
int32_t dslx_gl_is_software(void);
uint64_t dslx_egl_choose_config(uint64_t dpy);
uint64_t dslx_egl_create_context(uint64_t dpy, uint64_t cfg);
uint64_t dslx_egl_create_pbuffer(uint64_t dpy, uint64_t cfg, int32_t w, int32_t h);
int32_t dslx_egl_query_surface_size(uint64_t dpy, uint64_t surf, int32_t *out_w, int32_t *out_h);

/* Zero-alloc direct slice upload helpers */
void dslx_gl_upload_ubo(uint32_t buf, const float *data, size_t count, uint64_t *cap_bytes);
void dslx_gl_upload_vtx_stream(uint32_t buf, const void *data, size_t count, uint64_t *cap_bytes);
void dslx_gl_upload_vtx_sub(uint32_t buf, uint64_t off_verts, const void *data, size_t count);

/* GLES 3.2 pointer-cast / array-param / extension helpers */
int32_t dslx_gl_has_ext(const uint8_t *name, size_t len);
int32_t dslx_gl_get_int(uint32_t pname);
uint32_t dslx_gl_gen_one(int32_t kind);
void dslx_gl_del_one(int32_t kind, uint32_t id);
void dslx_gl_shader_source(uint32_t shader, const uint8_t *src, size_t len);
int32_t dslx_gl_shader_iv(uint32_t shader, uint32_t pname);
int32_t dslx_gl_program_iv(uint32_t prog, uint32_t pname);
size_t dslx_gl_info_log(uint32_t obj, int32_t is_prog, uint8_t *buf, size_t cap);
size_t dslx_gl_active_uniform_name(uint32_t prog, uint32_t idx, uint8_t *buf, size_t cap, uint32_t *out_type);
int32_t dslx_gl_uniform_loc(uint32_t prog, const uint8_t *name, size_t len);
void dslx_gl_vertex_attrib_ptr(uint32_t idx, int32_t size, uint32_t type, uint32_t norm, int32_t stride, uint64_t offset);
void dslx_gl_vertex_attrib_iptr(uint32_t idx, int32_t size, uint32_t type, int32_t stride, uint64_t offset);
void dslx_gl_draw_buffers(int32_t count);
void dslx_gl_invalidate_fbo(int32_t color, int32_t ds);
void dslx_gl_clear_color_fv(int32_t drawbuf, float r, float g, float b, float a);
void dslx_gl_clear_stencil_iv(int32_t val);
void dslx_gl_read_pixels_raw(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t fmt, uint32_t type, uint64_t dst_ptr);
void dslx_gl_tex_sub_image_2d_raw(uint32_t target, int32_t level, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t fmt, uint32_t type, uint64_t src_ptr);
void dslx_gl_buffer_data_raw(uint32_t target, uint64_t size, uint64_t src_ptr, uint32_t usage);
void dslx_gl_buffer_sub_data_raw(uint32_t target, uint64_t offset, uint64_t size, uint64_t src_ptr);
uint64_t dslx_gl_map_buffer_range(uint32_t target, uint64_t offset, uint64_t len, uint32_t access);
uint32_t dslx_gl_unmap_buffer(uint32_t target);
void dslx_gl_fence_wait_and_del(uint64_t sync_ptr);
uint64_t dslx_gl_fence_sync(void);
int32_t dslx_gl_buffer_storage_ext(uint32_t target, uint64_t size, uint32_t flags);

#ifdef __cplusplus
}
#endif
