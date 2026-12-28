#include "gl_shim.h"
#include "glsl.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* Minimal Khronos EGL + GLES 3.2 extern prototypes (no -dev headers in vsection). */
extern "C" {
typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef int GLint;
typedef unsigned int GLuint;
typedef int GLsizei;
typedef float GLfloat;
typedef intptr_t GLintptr;
typedef intptr_t GLsizeiptr;
typedef void *GLsync;
typedef void *EGLDisplay;
typedef void *EGLConfig;
typedef void *EGLSurface;
typedef void *EGLContext;
typedef int32_t EGLint;
typedef unsigned int EGLBoolean;

EGLBoolean eglChooseConfig(EGLDisplay, const EGLint *, EGLConfig *, EGLint, EGLint *);
EGLContext eglCreateContext(EGLDisplay, EGLConfig, EGLContext, const EGLint *);
EGLSurface eglCreatePbufferSurface(EGLDisplay, EGLConfig, const EGLint *);
EGLBoolean eglQuerySurface(EGLDisplay, EGLSurface, EGLint, EGLint *);
void *eglGetProcAddress(const char *);

void glGetIntegerv(GLenum, GLint *);
const unsigned char *glGetString(GLenum);
const unsigned char *glGetStringi(GLenum, GLuint);
void glBindBuffer(GLenum, GLuint);
void glGenTextures(GLsizei, GLuint *);
void glDeleteTextures(GLsizei, const GLuint *);
void glGenBuffers(GLsizei, GLuint *);
void glDeleteBuffers(GLsizei, const GLuint *);
void glGenFramebuffers(GLsizei, GLuint *);
void glDeleteFramebuffers(GLsizei, const GLuint *);
void glGenVertexArrays(GLsizei, GLuint *);
void glDeleteVertexArrays(GLsizei, const GLuint *);
void glGenSamplers(GLsizei, GLuint *);
void glDeleteSamplers(GLsizei, const GLuint *);
void glShaderSource(GLuint, GLsizei, const char *const *, const GLint *);
void glGetShaderiv(GLuint, GLenum, GLint *);
void glGetProgramiv(GLuint, GLenum, GLint *);
void glGetShaderInfoLog(GLuint, GLsizei, GLsizei *, char *);
void glGetProgramInfoLog(GLuint, GLsizei, GLsizei *, char *);
void glGetActiveUniform(GLuint, GLuint, GLsizei, GLsizei *, GLint *, GLenum *, char *);
GLint glGetUniformLocation(GLuint, const char *);
void glVertexAttribPointer(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
void glVertexAttribIPointer(GLuint, GLint, GLenum, GLsizei, const void *);
void glDrawBuffers(GLsizei, const GLenum *);
void glInvalidateFramebuffer(GLenum, GLsizei, const GLenum *);
void glClearBufferfv(GLenum, GLint, const GLfloat *);
void glClearBufferiv(GLenum, GLint, const GLint *);
void glReadPixels(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);
void glTexSubImage2D(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);
void glBufferData(GLenum, GLsizeiptr, const void *, GLenum);
void glBufferSubData(GLenum, GLintptr, GLsizeiptr, const void *);
void *glMapBufferRange(GLenum, GLintptr, GLsizeiptr, GLbitfield);
GLboolean glUnmapBuffer(GLenum);
GLsync glFenceSync(GLenum, GLbitfield);
GLenum glClientWaitSync(GLsync, GLbitfield, uint64_t);
void glDeleteSync(GLsync);
void glFinish(void);
}

static uint64_t g_gpu_state = 0;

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

size_t dslx_shader_src_len(const uint8_t *name, size_t len) {
    const char *s = dslx_shader_src(name, len);
    return s ? strlen(s) : 0;
}

uint64_t dslx_gpu_state_get(void) { return g_gpu_state; }
void dslx_gpu_state_set(uint64_t ptr) { g_gpu_state = ptr; }

uint64_t dslx_alloc(uint64_t bytes) {
    if (bytes == 0) return 0;
    return (uint64_t)(uintptr_t)calloc(1, (size_t)bytes);
}

uint64_t dslx_realloc(uint64_t ptr, uint64_t bytes) {
    if (bytes == 0) {
        free((void *)(uintptr_t)ptr);
        return 0;
    }
    return (uint64_t)(uintptr_t)realloc((void *)(uintptr_t)ptr, (size_t)bytes);
}

void dslx_free(uint64_t ptr) {
    if (ptr) free((void *)(uintptr_t)ptr);
}

void dslx_memcpy(uint64_t dst, uint64_t src, uint64_t bytes) {
    if (dst && src && bytes) memcpy((void *)(uintptr_t)dst, (const void *)(uintptr_t)src, (size_t)bytes);
}

void dslx_memset(uint64_t dst, uint32_t val, uint64_t bytes) {
    if (dst && bytes) memset((void *)(uintptr_t)dst, (int)(val & 0xff), (size_t)bytes);
}

uint64_t dslx_clock_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

void dslx_egl_preinit(void) {
    /* In rootless sandboxes without /sys/class/drm, Mesa DRI2 probing fails and prints
       5 warnings before falling back to llvmpipe. Setting LIBGL_ALWAYS_SOFTWARE=1 avoids
       the warnings while leaving real Linux hosts with /sys/class/drm on hardware GPU. */
    if (!getenv("LIBGL_ALWAYS_SOFTWARE") && access("/sys/class/drm", R_OK) != 0) {
        setenv("LIBGL_ALWAYS_SOFTWARE", "1", 0);
    }
}

int32_t dslx_gl_is_software(void) {
    const char *r = (const char *)glGetString(0x1F01 /* GL_RENDERER */);
    if (!r) return 0;
    return (strstr(r, "llvmpipe") || strstr(r, "softpipe") || strstr(r, "swrast")) ? 1 : 0;
}

void dslx_gl_upload_ubo(uint32_t buf, const float *data, size_t count, uint64_t *cap_bytes) {
    if (!buf || !data || count == 0) return;
    size_t bytes = count * sizeof(float);
    glBindBuffer(0x8A11 /* GL_UNIFORM_BUFFER */, buf);
    if (!cap_bytes || *cap_bytes < bytes) {
        glBufferData(0x8A11, (GLsizeiptr)bytes, data, 0x88E0 /* GL_STREAM_DRAW */);
        if (cap_bytes) *cap_bytes = bytes;
    } else {
        glBufferSubData(0x8A11, 0, (GLsizeiptr)bytes, data);
    }
}

void dslx_gl_upload_vtx_stream(uint32_t buf, const void *data, size_t count, uint64_t *cap_bytes) {
    if (!buf || !data || count == 0) return;
    size_t bytes = count * 32;
    glBindBuffer(0x8F37 /* GL_COPY_WRITE_BUFFER */, buf);
    if (!cap_bytes || *cap_bytes < bytes) {
        size_t alloc_sz = bytes < 4096 ? 4096 : bytes * 2;
        glBufferData(0x8F37, (GLsizeiptr)alloc_sz, NULL, 0x88E0 /* GL_STREAM_DRAW */);
        glBufferSubData(0x8F37, 0, (GLsizeiptr)bytes, data);
        if (cap_bytes) *cap_bytes = alloc_sz;
    } else {
        glBufferSubData(0x8F37, 0, (GLsizeiptr)bytes, data);
    }
}

void dslx_gl_upload_vtx_sub(uint32_t buf, uint64_t off_verts, const void *data, size_t count) {
    if (!buf || !data || count == 0) return;
    glBindBuffer(0x8F37 /* GL_COPY_WRITE_BUFFER */, buf);
    glBufferSubData(0x8F37, (GLintptr)(off_verts * 32), (GLsizeiptr)(count * 32), data);
}

uint64_t dslx_egl_choose_config(uint64_t dpy) {
    static const EGLint attrs[] = {
        0x3040, 0x0040, /* EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT */
        0x3033, 0x0005, /* EGL_SURFACE_TYPE, EGL_WINDOW_BIT | EGL_PBUFFER_BIT */
        0x3024, 8,      /* EGL_RED_SIZE */
        0x3023, 8,      /* EGL_GREEN_SIZE */
        0x3022, 8,      /* EGL_BLUE_SIZE */
        0x3021, 8,      /* EGL_ALPHA_SIZE */
        0x3038          /* EGL_NONE */
    };
    EGLConfig cfg = NULL;
    EGLint num = 0;
    if (eglChooseConfig((EGLDisplay)(uintptr_t)dpy, attrs, &cfg, 1, &num) && num > 0) {
        return (uint64_t)(uintptr_t)cfg;
    }
    /* Fallback: pbuffer-only config for headless surfaceless/offscreen contexts */
    static const EGLint attrs_pb[] = {
        0x3040, 0x0040,
        0x3033, 0x0001, /* EGL_PBUFFER_BIT */
        0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3021, 8,
        0x3038
    };
    if (eglChooseConfig((EGLDisplay)(uintptr_t)dpy, attrs_pb, &cfg, 1, &num) && num > 0) {
        return (uint64_t)(uintptr_t)cfg;
    }
    return 0;
}

uint64_t dslx_egl_create_context(uint64_t dpy, uint64_t cfg) {
    static const EGLint attrs[] = {
        0x3098, 3, /* EGL_CONTEXT_MAJOR_VERSION */
        0x30FB, 2, /* EGL_CONTEXT_MINOR_VERSION */
        0x3038     /* EGL_NONE */
    };
    EGLContext ctx = eglCreateContext((EGLDisplay)(uintptr_t)dpy, (EGLConfig)(uintptr_t)cfg, NULL, attrs);
    return (uint64_t)(uintptr_t)ctx;
}

uint64_t dslx_egl_create_pbuffer(uint64_t dpy, uint64_t cfg, int32_t w, int32_t h) {
    EGLint attrs[] = {
        0x3057, w > 0 ? w : 16, /* EGL_WIDTH */
        0x3056, h > 0 ? h : 16, /* EGL_HEIGHT */
        0x3038
    };
    EGLSurface s = eglCreatePbufferSurface((EGLDisplay)(uintptr_t)dpy, (EGLConfig)(uintptr_t)cfg, attrs);
    return (uint64_t)(uintptr_t)s;
}

int32_t dslx_egl_query_surface_size(uint64_t dpy, uint64_t surf, int32_t *out_w, int32_t *out_h) {
    EGLint w = 0, h = 0;
    if (!eglQuerySurface((EGLDisplay)(uintptr_t)dpy, (EGLSurface)(uintptr_t)surf, 0x3057, &w)) return 0;
    if (!eglQuerySurface((EGLDisplay)(uintptr_t)dpy, (EGLSurface)(uintptr_t)surf, 0x3056, &h)) return 0;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
    return 1;
}

int32_t dslx_gl_has_ext(const uint8_t *name, size_t len) {
    if (!name || len == 0) return 0;
    GLint n = 0;
    glGetIntegerv(0x821D /* GL_NUM_EXTENSIONS */, &n);
    for (GLint i = 0; i < n; i++) {
        const char *ext = (const char *)glGetStringi(0x1F03 /* GL_EXTENSIONS */, (GLuint)i);
        if (ext && strlen(ext) == len && memcmp(ext, name, len) == 0) return 1;
    }
    return 0;
}

int32_t dslx_gl_get_int(uint32_t pname) {
    GLint v = 0;
    glGetIntegerv(pname, &v);
    return v;
}

uint32_t dslx_gl_gen_one(int32_t kind) {
    GLuint id = 0;
    switch (kind) {
        case 0: glGenTextures(1, &id); break;
        case 1: glGenBuffers(1, &id); break;
        case 2: glGenFramebuffers(1, &id); break;
        case 3: glGenVertexArrays(1, &id); break;
        case 4: glGenSamplers(1, &id); break;
        default: break;
    }
    return id;
}

void dslx_gl_del_one(int32_t kind, uint32_t id) {
    if (!id) return;
    switch (kind) {
        case 0: glDeleteTextures(1, &id); break;
        case 1: glDeleteBuffers(1, &id); break;
        case 2: glDeleteFramebuffers(1, &id); break;
        case 3: glDeleteVertexArrays(1, &id); break;
        case 4: glDeleteSamplers(1, &id); break;
        default: break;
    }
}

void dslx_gl_shader_source(uint32_t shader, const uint8_t *src, size_t len) {
    const char *p = (const char *)src;
    GLint l = (GLint)len;
    glShaderSource(shader, 1, &p, &l);
}

int32_t dslx_gl_shader_iv(uint32_t shader, uint32_t pname) {
    GLint v = 0;
    glGetShaderiv(shader, pname, &v);
    return v;
}

int32_t dslx_gl_program_iv(uint32_t prog, uint32_t pname) {
    GLint v = 0;
    glGetProgramiv(prog, pname, &v);
    return v;
}

size_t dslx_gl_info_log(uint32_t obj, int32_t is_prog, uint8_t *buf, size_t cap) {
    if (!buf || cap == 0) return 0;
    GLsizei len = 0;
    if (is_prog) glGetProgramInfoLog(obj, (GLsizei)cap, &len, (char *)buf);
    else glGetShaderInfoLog(obj, (GLsizei)cap, &len, (char *)buf);
    return len > 0 ? (size_t)len : 0;
}

size_t dslx_gl_active_uniform_name(uint32_t prog, uint32_t idx, uint8_t *buf, size_t cap, uint32_t *out_type) {
    if (!buf || cap == 0) return 0;
    GLsizei len = 0;
    GLint sz = 0;
    GLenum ty = 0;
    glGetActiveUniform(prog, idx, (GLsizei)cap, &len, &sz, &ty, (char *)buf);
    if (out_type) *out_type = ty;
    return len > 0 ? (size_t)len : 0;
}

int32_t dslx_gl_uniform_loc(uint32_t prog, const uint8_t *name, size_t len) {
    char tmp[256];
    if (!name || len == 0 || len >= sizeof(tmp)) return -1;
    memcpy(tmp, name, len);
    tmp[len] = '\0';
    return glGetUniformLocation(prog, tmp);
}

void dslx_gl_vertex_attrib_ptr(uint32_t idx, int32_t size, uint32_t type, uint32_t norm, int32_t stride, uint64_t offset) {
    glVertexAttribPointer(idx, size, type, (GLboolean)(norm ? 1 : 0), stride, (const void *)(uintptr_t)offset);
}

void dslx_gl_vertex_attrib_iptr(uint32_t idx, int32_t size, uint32_t type, int32_t stride, uint64_t offset) {
    glVertexAttribIPointer(idx, size, type, stride, (const void *)(uintptr_t)offset);
}

void dslx_gl_draw_buffers(int32_t count) {
    static const GLenum bufs[2] = { 0x8CE0 /* COLOR_ATTACHMENT0 */, 0x8CE1 /* COLOR_ATTACHMENT1 */ };
    glDrawBuffers(count >= 2 ? 2 : 1, bufs);
}

void dslx_gl_invalidate_fbo(int32_t color, int32_t ds) {
    GLenum att[2];
    GLsizei n = 0;
    if (color) att[n++] = 0x8CE0; /* GL_COLOR_ATTACHMENT0 */
    if (ds) att[n++] = 0x821A;    /* GL_DEPTH_STENCIL_ATTACHMENT */
    if (n > 0) glInvalidateFramebuffer(0x8D40 /* GL_FRAMEBUFFER */, n, att);
}

void dslx_gl_clear_color_fv(int32_t drawbuf, float r, float g, float b, float a) {
    GLfloat v[4] = { r, g, b, a };
    glClearBufferfv(0x1800 /* GL_COLOR */, drawbuf, v);
}

void dslx_gl_clear_stencil_iv(int32_t val) {
    GLint v = val;
    glClearBufferiv(0x1802 /* GL_STENCIL */, 0, &v);
}

void dslx_gl_read_pixels_raw(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t fmt, uint32_t type, uint64_t dst_ptr) {
    glReadPixels(x, y, w, h, fmt, type, (void *)(uintptr_t)dst_ptr);
}

void dslx_gl_tex_sub_image_2d_raw(uint32_t target, int32_t level, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t fmt, uint32_t type, uint64_t src_ptr) {
    glTexSubImage2D(target, level, x, y, w, h, fmt, type, (const void *)(uintptr_t)src_ptr);
}

void dslx_gl_buffer_data_raw(uint32_t target, uint64_t size, uint64_t src_ptr, uint32_t usage) {
    glBufferData(target, (GLsizeiptr)size, (const void *)(uintptr_t)src_ptr, usage);
}

void dslx_gl_buffer_sub_data_raw(uint32_t target, uint64_t offset, uint64_t size, uint64_t src_ptr) {
    glBufferSubData(target, (GLintptr)offset, (GLsizeiptr)size, (const void *)(uintptr_t)src_ptr);
}

uint64_t dslx_gl_map_buffer_range(uint32_t target, uint64_t offset, uint64_t len, uint32_t access) {
    return (uint64_t)(uintptr_t)glMapBufferRange(target, (GLintptr)offset, (GLsizeiptr)len, access);
}

uint32_t dslx_gl_unmap_buffer(uint32_t target) {
    return (uint32_t)glUnmapBuffer(target);
}

uint64_t dslx_gl_fence_sync(void) {
    return (uint64_t)(uintptr_t)glFenceSync(0x9117 /* GL_SYNC_GPU_COMMANDS_COMPLETE */, 0);
}

void dslx_gl_fence_wait_and_del(uint64_t sync_ptr) {
    if (!sync_ptr) return;
    GLsync s = (GLsync)(uintptr_t)sync_ptr;
    GLenum r = 0;
    while ((r = glClientWaitSync(s, 0x00000001 /* GL_SYNC_FLUSH_COMMANDS_BIT */, 1000000000ull)) == 0x911B /* GL_TIMEOUT_EXPIRED */) {}
    if (r == 0x911D /* GL_WAIT_FAILED */) glFinish();
    glDeleteSync(s);
}

int32_t dslx_gl_buffer_storage_ext(uint32_t target, uint64_t size, uint32_t flags) {
    typedef void (*PFNGLBUFFERSTORAGEEXT)(GLenum, GLsizeiptr, const void *, GLbitfield);
    PFNGLBUFFERSTORAGEEXT fn = (PFNGLBUFFERSTORAGEEXT)eglGetProcAddress("glBufferStorageEXT");
    if (!fn) return 0;
    fn(target, (GLsizeiptr)size, NULL, flags);
    return 1;
}
