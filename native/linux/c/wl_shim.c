#define _GNU_SOURCE
#include "wl_shim.h"

#include <errno.h>
#include <math.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#include "wayland-client.h"
#include "xdg-shell-client-protocol.h"
#include "tablet-v2-client-protocol.h"
#include "viewporter-client-protocol.h"
#include "fractional-scale-v1-client-protocol.h"

/* ---- Forward declarations for shared libs without -dev headers in vsection ---- */

/* libwayland-cursor */
struct wl_cursor_theme;
struct wl_cursor_image {
    uint32_t width;
    uint32_t height;
    uint32_t hotspot_x;
    uint32_t hotspot_y;
    uint32_t delay;
};
struct wl_cursor {
    unsigned int image_count;
    struct wl_cursor_image **images;
    char *name;
};
extern struct wl_cursor_theme *wl_cursor_theme_load(const char *name, int size, struct wl_shm *shm);
extern void wl_cursor_theme_destroy(struct wl_cursor_theme *theme);
extern struct wl_cursor *wl_cursor_theme_get_cursor(struct wl_cursor_theme *theme, const char *name);
extern struct wl_buffer *wl_cursor_image_get_buffer(struct wl_cursor_image *image);

/* libxkbcommon */
struct xkb_context;
struct xkb_keymap;
struct xkb_state;
extern struct xkb_context *xkb_context_new(int flags);
extern void xkb_context_unref(struct xkb_context *ctx);
extern struct xkb_keymap *xkb_keymap_new_from_string(struct xkb_context *ctx, const char *string, int format, int flags);
extern void xkb_keymap_unref(struct xkb_keymap *keymap);
extern struct xkb_state *xkb_state_new(struct xkb_keymap *keymap);
extern void xkb_state_unref(struct xkb_state *state);
extern uint32_t xkb_state_update_mask(struct xkb_state *state, uint32_t dep_mods, uint32_t lat_mods, uint32_t lock_mods, uint32_t dep_layout, uint32_t lat_layout, uint32_t lock_layout);
extern uint32_t xkb_state_key_get_one_sym(struct xkb_state *state, uint32_t key);
extern uint32_t xkb_state_key_get_utf32(struct xkb_state *state, uint32_t key);
extern int xkb_state_mod_name_is_active(struct xkb_state *state, const char *name, int type);

/* libfontconfig */
typedef struct _FcConfig FcConfig;
typedef struct _FcPattern FcPattern;
extern int FcInit(void);
extern FcPattern *FcNameParse(const unsigned char *name);
extern int FcConfigSubstitute(FcConfig *config, FcPattern *p, int kind);
extern void FcDefaultSubstitute(FcPattern *pattern);
extern FcPattern *FcFontMatch(FcConfig *config, FcPattern *p, int *result);
extern int FcPatternGetString(const FcPattern *p, const char *object, int n, unsigned char **s);
extern void FcPatternDestroy(FcPattern *p);

/* libfreetype (ABI-stable FreeType 2.x LP64 layout) */
typedef struct FT_LibraryRec_ *FT_Library;
typedef signed long FT_Long;
typedef unsigned long FT_ULong;
typedef signed long FT_F26Dot6;
typedef signed long FT_Pos;
typedef int FT_Error;
typedef unsigned int FT_UInt;
typedef int FT_Int;

typedef struct { FT_Pos x, y; } FT_Vector;
typedef struct { FT_Pos xMin, yMin, xMax, yMax; } FT_BBox;
typedef struct {
    unsigned int rows;
    unsigned int width;
    int pitch;
    unsigned char *buffer;
    unsigned short num_grays;
    unsigned char pixel_mode;
    unsigned char palette_mode;
    void *palette;
} FT_Bitmap;

typedef struct {
    FT_Pos width, height, horiBearingX, horiBearingY, horiAdvance;
    FT_Pos vertBearingX, vertBearingY, vertAdvance;
} FT_Glyph_Metrics;

typedef struct {
    unsigned short x_ppem, y_ppem;
    FT_Long x_scale, y_scale;
    FT_Pos ascender, descender, height, max_advance;
} FT_Size_Metrics;

typedef struct {
    void *face;
    struct { void *data; void (*finalizer)(void *); } generic;
    FT_Size_Metrics metrics;
    void *internal;
} FT_SizeRec;

typedef struct {
    FT_Library library;
    void *face;
    void *next;
    FT_UInt glyph_index;
    struct { void *data; void (*finalizer)(void *); } generic;
    FT_Glyph_Metrics metrics;
    FT_Long linearHoriAdvance;
    FT_Long linearVertAdvance;
    FT_Vector advance;
    int format;
    FT_Bitmap bitmap;
    FT_Int bitmap_left;
    FT_Int bitmap_top;
} FT_GlyphSlotRec;

typedef struct {
    FT_Long num_faces;
    FT_Long face_index;
    FT_Long face_flags;
    FT_Long style_flags;
    FT_Long num_glyphs;
    char *family_name;
    char *style_name;
    FT_Int num_fixed_sizes;
    void *available_sizes;
    FT_Int num_charmaps;
    void **charmaps;
    struct { void *data; void (*finalizer)(void *); } generic;
    FT_BBox bbox;
    unsigned short units_per_EM;
    short ascender;
    short descender;
    short height;
    short max_advance_width;
    short max_advance_height;
    short underline_position;
    short underline_thickness;
    FT_GlyphSlotRec *glyph;
    FT_SizeRec *size;
} FT_FaceRec;

extern FT_Error FT_Init_FreeType(FT_Library *alibrary);
extern FT_Error FT_Done_FreeType(FT_Library library);
extern FT_Error FT_New_Face(FT_Library library, const char *filepathname, FT_Long face_index, FT_FaceRec **aface);
extern FT_Error FT_Done_Face(FT_FaceRec *face);
extern FT_Error FT_Set_Pixel_Sizes(FT_FaceRec *face, FT_UInt pixel_width, FT_UInt pixel_height);
extern FT_Error FT_Load_Char(FT_FaceRec *face, FT_ULong char_code, int32_t load_flags);

/* libpng 1.6 Simplified API */
typedef struct {
    void *opaque;
    uint32_t version;
    uint32_t width;
    uint32_t height;
    uint32_t format;
    uint32_t flags;
    uint32_t colormap_entries;
    uint32_t warning_or_error;
    char message[64];
} dslx_png_image;

extern int png_image_begin_read_from_memory(dslx_png_image *image, const void *memory, size_t size);
extern int png_image_finish_read(dslx_png_image *image, const void *background, void *buffer, int32_t row_stride, void *colormap);
extern void png_image_free(dslx_png_image *image);
extern int png_image_write_to_file(dslx_png_image *image, const char *file, int convert_to_8bit, const void *buffer, int32_t row_stride, const void *colormap);

/* libturbojpeg */
typedef void *tjhandle;
extern tjhandle tjInitDecompress(void);
extern int tjDecompressHeader3(tjhandle handle, const unsigned char *jpegBuf, unsigned long jpegSize, int *width, int *height, int *jpegSubsamp, int *jpegColorspace);
extern int tjDecompress2(tjhandle handle, const unsigned char *jpegBuf, unsigned long jpegSize, unsigned char *dstBuf, int width, int pitch, int height, int pixelFormat, int flags);
extern tjhandle tjInitCompress(void);
extern int tjCompress2(tjhandle handle, const unsigned char *srcBuf, int width, int pitch, int height, int pixelFormat, unsigned char **jpegBuf, unsigned long *jpegSize, int jpegSubsamp, int jpegQual, int flags);
extern void tjFree(unsigned char *buffer);
extern int tjDestroy(tjhandle handle);

/* ---- Constants ---- */
#define EV_CAP 2048
#define BTN_LEFT 0x110
#define BTN_RIGHT 0x111
#define BTN_MIDDLE 0x112
#define BTN_STYLUS 0x14b
#define BTN_STYLUS2 0x14c

/* ---- Global state ---- */
static struct {
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct wl_shm *shm;
    struct wl_seat *seat;
    struct wl_pointer *pointer;
    struct wl_keyboard *keyboard;
    struct wl_touch *touch;
    struct wl_surface *surface;
    struct xdg_wm_base *xdg_wm_base;
    struct xdg_surface *xdg_surface;
    struct xdg_toplevel *xdg_toplevel;
    struct wp_viewporter *viewporter;
    struct wp_viewport *viewport;
    struct wp_fractional_scale_manager_v1 *frac_mgr;
    struct wp_fractional_scale_v1 *frac_scale;
    struct zwp_tablet_manager_v2 *tablet_mgr;
    struct zwp_tablet_seat_v2 *tablet_seat;
    struct zwp_tablet_tool_v2 *tablet_tool;

    struct wl_cursor_theme *cursor_theme;
    struct wl_surface *cursor_surface;
    uint32_t pointer_serial;
    uint32_t cursor_kind;
    uint32_t cursor_applied_serial;
    uint32_t cursor_applied_kind;
    int32_t cursor_theme_scale;

    struct xkb_context *xkb_ctx;
    struct xkb_keymap *xkb_keymap;
    struct xkb_state *xkb_state;
    uint32_t mods;

    float logical_w, logical_h;
    float scale;
    float phys_w, phys_h;
    int32_t configured;
    int32_t resized;
    int32_t fullscreen;
    int32_t closing;
    int32_t open;

    /* Pointer state */
    float ptr_x, ptr_y;
    uint32_t ptr_buttons;
    uint32_t ptr_down_flags;
    uint32_t last_ptr_kind;
    float last_ptr_x, last_ptr_y;
    uint32_t last_ev_t;

    /* Tablet stylus state */
    int32_t pen_in_prox;
    int32_t pen_down;
    int32_t pen_is_eraser;
    uint32_t pen_barrel;
    uint32_t pen_pending_kind;
    float pen_x, pen_y, pen_p, pen_tx, pen_ty, pen_tw;
    int32_t pen_dirty;

    /* Ring buffer */
    DslxEv q[EV_CAP];
    uint32_t q_head;
    uint32_t q_tail;
    uint64_t t0_ns;
} g_wl;

static DslxGlyph g_glyphs[4 * 95];
static int32_t g_opened_claimed = 0;
static uint64_t g_export_timer_ns = 0;
static FT_Library g_ft_lib = NULL;

uint32_t dslx_wl_shim_version(void) { return 2; }

static uint64_t mono_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static uint32_t now_ms(void) {
    uint64_t n = mono_ns();
    if (g_wl.t0_ns == 0) g_wl.t0_ns = n;
    return (uint32_t)((n - g_wl.t0_ns) / 1000000ull);
}

static void q_push_raw(DslxEv ev) {
    /* Coalesce consecutive mouse hover-only events so stale hover never piles up. */
    if (ev.kind == 10 && ev.dev == 0 && g_wl.q_head != g_wl.q_tail) {
        uint32_t prev = (g_wl.q_tail + EV_CAP - 1) % EV_CAP;
        if (g_wl.q[prev].kind == 10 && g_wl.q[prev].dev == 0) {
            g_wl.q[prev] = ev;
            return;
        }
    }
    uint32_t next = (g_wl.q_tail + 1) % EV_CAP;
    if (next == g_wl.q_head) {
        g_wl.q_head = (g_wl.q_head + 1) % EV_CAP;
    }
    g_wl.q[g_wl.q_tail] = ev;
    g_wl.q_tail = next;
}

static void q_push(DslxEv ev) {
    /* Unified monotonic app-relative ms clock (never mix Wayland epoch with now_ms). */
    uint32_t t = now_ms();
    if (ev.dev == 0 && (ev.kind == 1 || ev.kind == 2 || ev.kind == 3)) {
        if (t <= g_wl.last_ev_t) t = g_wl.last_ev_t + 1;
        /* mouseWay parity: emit final move before release if pointer moved since last sample. */
        if (ev.kind == 3 && (g_wl.last_ptr_kind == 1 || g_wl.last_ptr_kind == 2) &&
            (ev.x != g_wl.last_ptr_x || ev.y != g_wl.last_ptr_y)) {
            DslxEv mv = ev;
            mv.kind = 2;
            mv.t = t;
            q_push_raw(mv);
            t += 1;
        }
        g_wl.last_ev_t = t;
        g_wl.last_ptr_kind = ev.kind;
        g_wl.last_ptr_x = ev.x;
        g_wl.last_ptr_y = ev.y;
    }
    ev.t = t;
    q_push_raw(ev);
}

static void update_phys_dims(void) {
    float sc = g_wl.scale > 0.25f ? g_wl.scale : 1.0f;
    float pw = floorf(g_wl.logical_w * sc + 0.5f);
    float ph = floorf(g_wl.logical_h * sc + 0.5f);
    if (pw < 64.0f) pw = 64.0f;
    if (ph < 64.0f) ph = 64.0f;
    if (pw != g_wl.phys_w || ph != g_wl.phys_h) {
        g_wl.phys_w = pw;
        g_wl.phys_h = ph;
        g_wl.resized = 1;
        if (g_wl.viewport && g_wl.logical_w >= 1.0f && g_wl.logical_h >= 1.0f) {
            wp_viewport_set_destination(g_wl.viewport, (int32_t)g_wl.logical_w, (int32_t)g_wl.logical_h);
        } else if (g_wl.surface) {
            int32_t isc = (int32_t)floorf(sc + 0.5f);
            if (isc < 1) isc = 1;
            wl_surface_set_buffer_scale(g_wl.surface, isc);
        }
        DslxEv ev = {0};
        ev.kind = 8;
        ev.x = pw;
        ev.y = ph;
        q_push(ev);
    }
}

static void apply_cursor(void) {
    if (!g_wl.pointer || !g_wl.pointer_serial) return;
    if (g_wl.cursor_applied_serial == g_wl.pointer_serial &&
        g_wl.cursor_applied_kind == g_wl.cursor_kind) {
        return;
    }
    g_wl.cursor_applied_serial = g_wl.pointer_serial;
    g_wl.cursor_applied_kind = g_wl.cursor_kind;

    if (g_wl.cursor_kind == 1) {
        wl_pointer_set_cursor(g_wl.pointer, g_wl.pointer_serial, NULL, 0, 0);
        return;
    }
    int32_t isc = (int32_t)floorf((g_wl.scale > 0.25f ? g_wl.scale : 1.0f) + 0.5f);
    if (isc < 1) isc = 1;
    if (g_wl.cursor_theme && g_wl.cursor_theme_scale != isc) {
        wl_cursor_theme_destroy(g_wl.cursor_theme);
        g_wl.cursor_theme = NULL;
    }
    if (!g_wl.cursor_theme && g_wl.shm) {
        g_wl.cursor_theme = wl_cursor_theme_load(NULL, 24 * isc, g_wl.shm);
        g_wl.cursor_theme_scale = isc;
    }
    if (!g_wl.cursor_surface && g_wl.compositor) {
        g_wl.cursor_surface = wl_compositor_create_surface(g_wl.compositor);
    }
    if (!g_wl.cursor_theme || !g_wl.cursor_surface) return;

    const char *names[3] = {"left_ptr", "default", NULL};
    if (g_wl.cursor_kind == 2) { names[0] = "fleur"; names[1] = "move"; names[2] = "grabbing"; }
    else if (g_wl.cursor_kind == 3) { names[0] = "hand2"; names[1] = "pointer"; names[2] = "left_ptr"; }
    else if (g_wl.cursor_kind == 4) { names[0] = "crosshair"; names[1] = "cross"; names[2] = "left_ptr"; }

    struct wl_cursor *cur = NULL;
    for (int i = 0; i < 3 && names[i] && !cur; i++) {
        cur = wl_cursor_theme_get_cursor(g_wl.cursor_theme, names[i]);
    }
    if (!cur || cur->image_count == 0) return;
    struct wl_cursor_image *img = cur->images[0];
    struct wl_buffer *buf = wl_cursor_image_get_buffer(img);
    if (!buf) return;
    wl_surface_set_buffer_scale(g_wl.cursor_surface, isc);
    wl_surface_attach(g_wl.cursor_surface, buf, 0, 0);
    wl_surface_damage(g_wl.cursor_surface, 0, 0, (int32_t)img->width, (int32_t)img->height);
    wl_surface_commit(g_wl.cursor_surface);
    wl_pointer_set_cursor(g_wl.pointer, g_wl.pointer_serial, g_wl.cursor_surface,
                          (int32_t)img->hotspot_x / isc, (int32_t)img->hotspot_y / isc);
}

/* ---- xdg-shell listeners ---- */
static void xdg_wm_base_ping(void *data, struct xdg_wm_base *wm, uint32_t serial) {
    (void)data;
    xdg_wm_base_pong(wm, serial);
}
static const struct xdg_wm_base_listener xdg_wm_base_l = { .ping = xdg_wm_base_ping };

static void xdg_surface_configure(void *data, struct xdg_surface *surf, uint32_t serial) {
    (void)data;
    xdg_surface_ack_configure(surf, serial);
    g_wl.configured = 1;
    update_phys_dims();
    if (g_wl.surface) wl_surface_commit(g_wl.surface);
}
static const struct xdg_surface_listener xdg_surface_l = { .configure = xdg_surface_configure };

static void xdg_toplevel_configure(void *data, struct xdg_toplevel *tl, int32_t w, int32_t h, struct wl_array *states) {
    (void)data; (void)tl; (void)states;
    if (w > 0 && h > 0) {
        g_wl.logical_w = (float)w;
        g_wl.logical_h = (float)h;
    }
}
static void xdg_toplevel_close(void *data, struct xdg_toplevel *tl) {
    (void)data; (void)tl;
    g_wl.closing = 1;
    DslxEv ev = {0};
    ev.kind = 9;
    q_push(ev);
}
static void xdg_toplevel_configure_bounds(void *data, struct xdg_toplevel *tl, int32_t w, int32_t h) {
    (void)data; (void)tl; (void)w; (void)h;
}
static void xdg_toplevel_wm_caps(void *data, struct xdg_toplevel *tl, struct wl_array *caps) {
    (void)data; (void)tl; (void)caps;
}
static const struct xdg_toplevel_listener xdg_toplevel_l = {
    .configure = xdg_toplevel_configure,
    .close = xdg_toplevel_close,
    .configure_bounds = xdg_toplevel_configure_bounds,
    .wm_capabilities = xdg_toplevel_wm_caps,
};

/* ---- fractional-scale-v1 listener ---- */
static void frac_preferred_scale(void *data, struct wp_fractional_scale_v1 *fs, uint32_t scale) {
    (void)data; (void)fs;
    if (scale > 0) {
        g_wl.scale = (float)scale / 120.0f;
        update_phys_dims();
    }
}
static const struct wp_fractional_scale_v1_listener frac_scale_l = {
    .preferred_scale = frac_preferred_scale,
};

/* ---- wl_pointer listener ---- */
static void ptr_enter(void *data, struct wl_pointer *p, uint32_t serial, struct wl_surface *s, wl_fixed_t sx, wl_fixed_t sy) {
    (void)data; (void)p; (void)s;
    g_wl.pointer_serial = serial;
    g_wl.ptr_x = (float)wl_fixed_to_double(sx) * g_wl.scale;
    g_wl.ptr_y = (float)wl_fixed_to_double(sy) * g_wl.scale;
    apply_cursor();
}
static void ptr_leave(void *data, struct wl_pointer *p, uint32_t serial, struct wl_surface *s) {
    (void)data; (void)p; (void)serial; (void)s;
    if (!g_wl.ptr_buttons) {
        DslxEv ev = {0};
        ev.kind = 14;
        ev.dev = 0;
        ev.id = 1;
        q_push(ev);
    }
}
static void ptr_motion(void *data, struct wl_pointer *p, uint32_t time, wl_fixed_t sx, wl_fixed_t sy) {
    (void)data; (void)p;
    g_wl.ptr_x = (float)wl_fixed_to_double(sx) * g_wl.scale;
    g_wl.ptr_y = (float)wl_fixed_to_double(sy) * g_wl.scale;
    DslxEv ev = {0};
    ev.kind = g_wl.ptr_buttons ? 2 : 10;
    ev.dev = 0;
    ev.id = 1;
    ev.flags = (g_wl.ptr_buttons ? g_wl.ptr_down_flags : 0) | g_wl.mods;
    ev.t = time;
    ev.x = g_wl.ptr_x;
    ev.y = g_wl.ptr_y;
    ev.p = 0.5f;
    q_push(ev);
}
static void ptr_button(void *data, struct wl_pointer *p, uint32_t serial, uint32_t time, uint32_t button, uint32_t state) {
    (void)data; (void)p; (void)serial;
    uint32_t bit = 0, flag = 0;
    if (button == BTN_LEFT) { bit = 1; flag = 0; }
    else if (button == BTN_RIGHT) { bit = 2; flag = 2; }
    else if (button == BTN_MIDDLE) { bit = 4; flag = 4; }
    else return;

    int was_any = g_wl.ptr_buttons != 0;
    if (state) g_wl.ptr_buttons |= bit;
    else g_wl.ptr_buttons &= ~bit;
    int now_any = g_wl.ptr_buttons != 0;

    DslxEv ev = {0};
    ev.dev = 0;
    ev.id = 1;
    ev.t = time;
    ev.x = g_wl.ptr_x;
    ev.y = g_wl.ptr_y;
    ev.p = 0.5f;
    if (state && !was_any) {
        g_wl.ptr_down_flags = flag;
        ev.kind = 1;
        ev.flags = flag | g_wl.mods;
        q_push(ev);
    } else if (!state && !now_any) {
        ev.kind = 3;
        ev.flags = g_wl.ptr_down_flags | g_wl.mods;
        g_wl.ptr_down_flags = 0;
        q_push(ev);
    }
}
static void ptr_axis(void *data, struct wl_pointer *p, uint32_t time, uint32_t axis, wl_fixed_t value) {
    (void)data; (void)p;
    if (axis != 0) return;
    DslxEv ev = {0};
    ev.kind = 4;
    ev.dev = 0;
    ev.id = 1;
    ev.flags = g_wl.mods;
    ev.t = time;
    ev.x = g_wl.ptr_x;
    ev.y = g_wl.ptr_y;
    ev.p = (float)(-wl_fixed_to_double(value) / 15.0);
    q_push(ev);
}
static void ptr_frame(void *data, struct wl_pointer *p) { (void)data; (void)p; }
static void ptr_axis_source(void *data, struct wl_pointer *p, uint32_t s) { (void)data; (void)p; (void)s; }
static void ptr_axis_stop(void *data, struct wl_pointer *p, uint32_t t, uint32_t a) { (void)data; (void)p; (void)t; (void)a; }
static void ptr_axis_discrete(void *data, struct wl_pointer *p, uint32_t a, int32_t d) { (void)data; (void)p; (void)a; (void)d; }
static void ptr_axis_value120(void *data, struct wl_pointer *p, uint32_t a, int32_t v) { (void)data; (void)p; (void)a; (void)v; }
static void ptr_axis_rel_dir(void *data, struct wl_pointer *p, uint32_t a, uint32_t d) { (void)data; (void)p; (void)a; (void)d; }

static const struct wl_pointer_listener ptr_l = {
    .enter = ptr_enter,
    .leave = ptr_leave,
    .motion = ptr_motion,
    .button = ptr_button,
    .axis = ptr_axis,
    .frame = ptr_frame,
    .axis_source = ptr_axis_source,
    .axis_stop = ptr_axis_stop,
    .axis_discrete = ptr_axis_discrete,
    .axis_value120 = ptr_axis_value120,
    .axis_relative_direction = ptr_axis_rel_dir,
};

/* ---- wl_keyboard listener (xkbcommon) ---- */
static void kb_keymap(void *data, struct wl_keyboard *kb, uint32_t format, int32_t fd, uint32_t size) {
    (void)data; (void)kb;
    if (format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1 || size == 0) {
        if (fd >= 0) close(fd);
        return;
    }
    char *map = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (map == MAP_FAILED) return;
    if (!g_wl.xkb_ctx) g_wl.xkb_ctx = xkb_context_new(0);
    if (g_wl.xkb_state) { xkb_state_unref(g_wl.xkb_state); g_wl.xkb_state = NULL; }
    if (g_wl.xkb_keymap) { xkb_keymap_unref(g_wl.xkb_keymap); g_wl.xkb_keymap = NULL; }
    g_wl.xkb_keymap = xkb_keymap_new_from_string(g_wl.xkb_ctx, map, 1, 0);
    munmap(map, size);
    if (g_wl.xkb_keymap) g_wl.xkb_state = xkb_state_new(g_wl.xkb_keymap);
}
static void kb_enter(void *data, struct wl_keyboard *kb, uint32_t serial, struct wl_surface *s, struct wl_array *keys) {
    (void)data; (void)kb; (void)serial; (void)s; (void)keys;
}
static void kb_leave(void *data, struct wl_keyboard *kb, uint32_t serial, struct wl_surface *s) {
    (void)data; (void)kb; (void)serial; (void)s;
    g_wl.mods = 0;
}
static void kb_key(void *data, struct wl_keyboard *kb, uint32_t serial, uint32_t time, uint32_t key, uint32_t state) {
    (void)data; (void)kb; (void)serial;
    if (!g_wl.xkb_state) return;
    uint32_t xkb_code = key + 8;
    uint32_t sym = xkb_state_key_get_one_sym(g_wl.xkb_state, xkb_code);
    DslxEv ev = {0};
    ev.kind = state ? 5 : 6;
    ev.flags = g_wl.mods;
    ev.key = sym; /* Blood wayland.blood translates XKB keysym -> Drawslop VK code */
    ev.t = time;
    q_push(ev);

    if (state == 1) {
        uint32_t ch = xkb_state_key_get_utf32(g_wl.xkb_state, xkb_code);
        if (ch >= 32 && !(g_wl.mods & 8)) {
            DslxEv cev = {0};
            cev.kind = 13;
            cev.flags = g_wl.mods;
            cev.key = ch;
            cev.t = time;
            q_push(cev);
        } else if ((ch == 8 || ch == 13 || ch == 27) && !(g_wl.mods & 8)) {
            DslxEv cev = {0};
            cev.kind = 13;
            cev.flags = g_wl.mods;
            cev.key = ch;
            cev.t = time;
            q_push(cev);
        }
    }
}
static void kb_modifiers(void *data, struct wl_keyboard *kb, uint32_t serial, uint32_t dep, uint32_t lat, uint32_t lock, uint32_t group) {
    (void)data; (void)kb; (void)serial;
    if (!g_wl.xkb_state) return;
    xkb_state_update_mask(g_wl.xkb_state, dep, lat, lock, 0, 0, group);
    uint32_t m = 0;
    if (xkb_state_mod_name_is_active(g_wl.xkb_state, "Control", 8) > 0) m |= 8;
    if (xkb_state_mod_name_is_active(g_wl.xkb_state, "Shift", 8) > 0) m |= 16;
    if (xkb_state_mod_name_is_active(g_wl.xkb_state, "Mod1", 8) > 0) m |= 32;
    g_wl.mods = m;
}
static void kb_repeat_info(void *data, struct wl_keyboard *kb, int32_t rate, int32_t delay) {
    (void)data; (void)kb; (void)rate; (void)delay;
}
static const struct wl_keyboard_listener kb_l = {
    .keymap = kb_keymap,
    .enter = kb_enter,
    .leave = kb_leave,
    .key = kb_key,
    .modifiers = kb_modifiers,
    .repeat_info = kb_repeat_info,
};

/* ---- wl_touch listener ---- */
static void touch_down(void *data, struct wl_touch *t, uint32_t serial, uint32_t time, struct wl_surface *s, int32_t id, wl_fixed_t x, wl_fixed_t y) {
    (void)data; (void)t; (void)serial; (void)s;
    DslxEv ev = {0};
    ev.kind = 1; ev.dev = 2; ev.id = (uint32_t)(id + 1); ev.flags = g_wl.mods; ev.t = time;
    ev.x = (float)wl_fixed_to_double(x) * g_wl.scale;
    ev.y = (float)wl_fixed_to_double(y) * g_wl.scale;
    ev.p = 0.5f;
    q_push(ev);
}
static void touch_up(void *data, struct wl_touch *t, uint32_t serial, uint32_t time, int32_t id) {
    (void)data; (void)t; (void)serial;
    DslxEv ev = {0};
    ev.kind = 3; ev.dev = 2; ev.id = (uint32_t)(id + 1); ev.flags = g_wl.mods; ev.t = time;
    ev.p = 0.5f;
    q_push(ev);
}
static void touch_motion(void *data, struct wl_touch *t, uint32_t time, int32_t id, wl_fixed_t x, wl_fixed_t y) {
    (void)data; (void)t;
    DslxEv ev = {0};
    ev.kind = 2; ev.dev = 2; ev.id = (uint32_t)(id + 1); ev.flags = g_wl.mods; ev.t = time;
    ev.x = (float)wl_fixed_to_double(x) * g_wl.scale;
    ev.y = (float)wl_fixed_to_double(y) * g_wl.scale;
    ev.p = 0.5f;
    q_push(ev);
}
static void touch_frame(void *data, struct wl_touch *t) { (void)data; (void)t; }
static void touch_cancel(void *data, struct wl_touch *t) {
    (void)data; (void)t;
    DslxEv ev = {0};
    ev.kind = 11; ev.dev = 2; ev.flags = 128;
    q_push(ev);
}
static void touch_shape(void *data, struct wl_touch *t, int32_t id, wl_fixed_t maj, wl_fixed_t min) { (void)data; (void)t; (void)id; (void)maj; (void)min; }
static void touch_orient(void *data, struct wl_touch *t, int32_t id, wl_fixed_t o) { (void)data; (void)t; (void)id; (void)o; }

static const struct wl_touch_listener touch_l = {
    .down = touch_down,
    .up = touch_up,
    .motion = touch_motion,
    .frame = touch_frame,
    .cancel = touch_cancel,
    .shape = touch_shape,
    .orientation = touch_orient,
};

/* ---- tablet-v2 stylus listener (pressure, tilt, rotation, eraser, barrel) ---- */
static void tool_type(void *data, struct zwp_tablet_tool_v2 *tool, uint32_t type) {
    (void)data; (void)tool;
    g_wl.pen_is_eraser = (type == ZWP_TABLET_TOOL_V2_TYPE_ERASER) ? 1 : 0;
}
static void tool_hw_serial(void *d, struct zwp_tablet_tool_v2 *t, uint32_t hi, uint32_t lo) { (void)d;(void)t;(void)hi;(void)lo; }
static void tool_hw_id(void *d, struct zwp_tablet_tool_v2 *t, uint32_t hi, uint32_t lo) { (void)d;(void)t;(void)hi;(void)lo; }
static void tool_cap(void *d, struct zwp_tablet_tool_v2 *t, uint32_t c) { (void)d;(void)t;(void)c; }
static void tool_done(void *d, struct zwp_tablet_tool_v2 *t) { (void)d;(void)t; }
static void tool_removed(void *d, struct zwp_tablet_tool_v2 *t) { (void)d;(void)t; }
static void tool_prox_in(void *d, struct zwp_tablet_tool_v2 *t, uint32_t serial, struct zwp_tablet_v2 *tab, struct wl_surface *s) {
    (void)d; (void)t; (void)serial; (void)tab; (void)s;
    g_wl.pen_in_prox = 1;
    g_wl.pen_p = 0.0f;
}
static void tool_prox_out(void *d, struct zwp_tablet_tool_v2 *t) {
    (void)d; (void)t;
    g_wl.pen_in_prox = 0;
    g_wl.pen_down = 0;
    DslxEv ev = {0};
    ev.kind = 14; ev.dev = 1; ev.id = 1;
    q_push(ev);
}
static void tool_down(void *d, struct zwp_tablet_tool_v2 *t, uint32_t serial) {
    (void)d; (void)t; (void)serial;
    g_wl.pen_down = 1;
    g_wl.pen_pending_kind = 1;
    g_wl.pen_dirty = 1;
}
static void tool_up(void *d, struct zwp_tablet_tool_v2 *t) {
    (void)d; (void)t;
    g_wl.pen_down = 0;
    g_wl.pen_pending_kind = 3;
    g_wl.pen_dirty = 1;
}
static void tool_motion(void *d, struct zwp_tablet_tool_v2 *t, wl_fixed_t x, wl_fixed_t y) {
    (void)d; (void)t;
    g_wl.pen_x = (float)wl_fixed_to_double(x) * g_wl.scale;
    g_wl.pen_y = (float)wl_fixed_to_double(y) * g_wl.scale;
    g_wl.pen_dirty = 1;
}
static void tool_pressure(void *d, struct zwp_tablet_tool_v2 *t, uint32_t p) {
    (void)d; (void)t;
    g_wl.pen_p = (float)p / 65535.0f;
    g_wl.pen_dirty = 1;
}
static void tool_distance(void *d, struct zwp_tablet_tool_v2 *t, uint32_t dist) { (void)d;(void)t;(void)dist; }
static void tool_tilt(void *d, struct zwp_tablet_tool_v2 *t, wl_fixed_t tx, wl_fixed_t ty) {
    (void)d; (void)t;
    g_wl.pen_tx = (float)wl_fixed_to_double(tx);
    g_wl.pen_ty = (float)wl_fixed_to_double(ty);
    g_wl.pen_dirty = 1;
}
static void tool_rotation(void *d, struct zwp_tablet_tool_v2 *t, wl_fixed_t rot) {
    (void)d; (void)t;
    g_wl.pen_tw = (float)wl_fixed_to_double(rot);
    g_wl.pen_dirty = 1;
}
static void tool_slider(void *d, struct zwp_tablet_tool_v2 *t, int32_t pos) { (void)d;(void)t;(void)pos; }
static void tool_wheel(void *d, struct zwp_tablet_tool_v2 *t, wl_fixed_t deg, int32_t clicks) { (void)d;(void)t;(void)deg;(void)clicks; }
static void tool_button(void *d, struct zwp_tablet_tool_v2 *t, uint32_t serial, uint32_t button, uint32_t state) {
    (void)d; (void)t; (void)serial;
    if (button == BTN_STYLUS || button == BTN_STYLUS2) {
        if (state) g_wl.pen_barrel = 2;
        else g_wl.pen_barrel = 0;
    }
}
static void tool_frame(void *d, struct zwp_tablet_tool_v2 *t, uint32_t time) {
    (void)d; (void)t;
    if (!g_wl.pen_dirty) return;
    DslxEv ev = {0};
    ev.kind = g_wl.pen_pending_kind ? g_wl.pen_pending_kind : (g_wl.pen_down ? 2 : 10);
    ev.dev = 1;
    ev.id = 1;
    ev.flags = (g_wl.pen_is_eraser ? 1u : 0u) | g_wl.pen_barrel | g_wl.mods;
    ev.t = time;
    ev.x = g_wl.pen_x;
    ev.y = g_wl.pen_y;
    ev.p = g_wl.pen_down ? (g_wl.pen_p > 0.0f ? g_wl.pen_p : 0.5f) : 0.0f;
    ev.tx = g_wl.pen_tx;
    ev.ty = g_wl.pen_ty;
    ev.tw = g_wl.pen_tw;
    g_wl.pen_pending_kind = 0;
    g_wl.pen_dirty = 0;
    q_push(ev);
}

static const struct zwp_tablet_tool_v2_listener tool_l = {
    .type = tool_type,
    .hardware_serial = tool_hw_serial,
    .hardware_id_wacom = tool_hw_id,
    .capability = tool_cap,
    .done = tool_done,
    .removed = tool_removed,
    .proximity_in = tool_prox_in,
    .proximity_out = tool_prox_out,
    .down = tool_down,
    .up = tool_up,
    .motion = tool_motion,
    .pressure = tool_pressure,
    .distance = tool_distance,
    .tilt = tool_tilt,
    .rotation = tool_rotation,
    .slider = tool_slider,
    .wheel = tool_wheel,
    .button = tool_button,
    .frame = tool_frame,
};

static void tseat_tablet_added(void *d, struct zwp_tablet_seat_v2 *s, struct zwp_tablet_v2 *tab) { (void)d;(void)s;(void)tab; }
static void tseat_tool_added(void *d, struct zwp_tablet_seat_v2 *s, struct zwp_tablet_tool_v2 *tool) {
    (void)d; (void)s;
    g_wl.tablet_tool = tool;
    zwp_tablet_tool_v2_add_listener(tool, &tool_l, NULL);
}
static void tseat_pad_added(void *d, struct zwp_tablet_seat_v2 *s, struct zwp_tablet_pad_v2 *pad) { (void)d;(void)s;(void)pad; }
static const struct zwp_tablet_seat_v2_listener tablet_seat_l = {
    .tablet_added = tseat_tablet_added,
    .tool_added = tseat_tool_added,
    .pad_added = tseat_pad_added,
};

/* ---- wl_seat & wl_registry ---- */
static void seat_capabilities(void *data, struct wl_seat *seat, uint32_t caps) {
    (void)data;
    if ((caps & WL_SEAT_CAPABILITY_POINTER) && !g_wl.pointer) {
        g_wl.pointer = wl_seat_get_pointer(seat);
        wl_pointer_add_listener(g_wl.pointer, &ptr_l, NULL);
    }
    if ((caps & WL_SEAT_CAPABILITY_KEYBOARD) && !g_wl.keyboard) {
        g_wl.keyboard = wl_seat_get_keyboard(seat);
        wl_keyboard_add_listener(g_wl.keyboard, &kb_l, NULL);
    }
    if ((caps & WL_SEAT_CAPABILITY_TOUCH) && !g_wl.touch) {
        g_wl.touch = wl_seat_get_touch(seat);
        wl_touch_add_listener(g_wl.touch, &touch_l, NULL);
    }
}
static void seat_name(void *data, struct wl_seat *seat, const char *name) { (void)data;(void)seat;(void)name; }
static const struct wl_seat_listener seat_l = {
    .capabilities = seat_capabilities,
    .name = seat_name,
};

static void reg_global(void *data, struct wl_registry *reg, uint32_t name, const char *iface, uint32_t version) {
    (void)data;
    if (strcmp(iface, wl_compositor_interface.name) == 0) {
        uint32_t v = version < 4 ? version : 4;
        g_wl.compositor = wl_registry_bind(reg, name, &wl_compositor_interface, v);
    } else if (strcmp(iface, wl_shm_interface.name) == 0) {
        g_wl.shm = wl_registry_bind(reg, name, &wl_shm_interface, 1);
    } else if (strcmp(iface, xdg_wm_base_interface.name) == 0) {
        uint32_t v = version < 2 ? version : 2;
        g_wl.xdg_wm_base = wl_registry_bind(reg, name, &xdg_wm_base_interface, v);
        xdg_wm_base_add_listener(g_wl.xdg_wm_base, &xdg_wm_base_l, NULL);
    } else if (strcmp(iface, wl_seat_interface.name) == 0) {
        uint32_t v = version < 5 ? version : 5;
        g_wl.seat = wl_registry_bind(reg, name, &wl_seat_interface, v);
        wl_seat_add_listener(g_wl.seat, &seat_l, NULL);
    } else if (strcmp(iface, wp_viewporter_interface.name) == 0) {
        g_wl.viewporter = wl_registry_bind(reg, name, &wp_viewporter_interface, 1);
    } else if (strcmp(iface, wp_fractional_scale_manager_v1_interface.name) == 0) {
        g_wl.frac_mgr = wl_registry_bind(reg, name, &wp_fractional_scale_manager_v1_interface, 1);
    } else if (strcmp(iface, zwp_tablet_manager_v2_interface.name) == 0) {
        g_wl.tablet_mgr = wl_registry_bind(reg, name, &zwp_tablet_manager_v2_interface, 1);
    }
}
static void reg_global_remove(void *data, struct wl_registry *reg, uint32_t name) { (void)data;(void)reg;(void)name; }
static const struct wl_registry_listener reg_l = {
    .global = reg_global,
    .global_remove = reg_global_remove,
};

/* ---- Public Wayland C shim API ---- */
int32_t dslx_wl_open(uint32_t init_w, uint32_t init_h) {
    memset(&g_wl, 0, sizeof(g_wl));
    g_wl.logical_w = init_w > 0 ? (float)init_w : 1280.0f;
    g_wl.logical_h = init_h > 0 ? (float)init_h : 800.0f;
    g_wl.scale = 1.0f;
    g_wl.t0_ns = mono_ns();

    g_wl.display = wl_display_connect(NULL);
    if (!g_wl.display) return 0;

    g_wl.registry = wl_display_get_registry(g_wl.display);
    wl_registry_add_listener(g_wl.registry, &reg_l, NULL);
    wl_display_roundtrip(g_wl.display);

    if (!g_wl.compositor || !g_wl.xdg_wm_base) {
        dslx_wl_close();
        return 0;
    }

    g_wl.surface = wl_compositor_create_surface(g_wl.compositor);
    if (!g_wl.surface) {
        dslx_wl_close();
        return 0;
    }

    if (g_wl.viewporter) {
        g_wl.viewport = wp_viewporter_get_viewport(g_wl.viewporter, g_wl.surface);
    }
    if (g_wl.frac_mgr) {
        g_wl.frac_scale = wp_fractional_scale_manager_v1_get_fractional_scale(g_wl.frac_mgr, g_wl.surface);
        wp_fractional_scale_v1_add_listener(g_wl.frac_scale, &frac_scale_l, NULL);
    }
    if (g_wl.tablet_mgr && g_wl.seat) {
        g_wl.tablet_seat = zwp_tablet_manager_v2_get_tablet_seat(g_wl.tablet_mgr, g_wl.seat);
        zwp_tablet_seat_v2_add_listener(g_wl.tablet_seat, &tablet_seat_l, NULL);
    }

    g_wl.xdg_surface = xdg_wm_base_get_xdg_surface(g_wl.xdg_wm_base, g_wl.surface);
    xdg_surface_add_listener(g_wl.xdg_surface, &xdg_surface_l, NULL);
    g_wl.xdg_toplevel = xdg_surface_get_toplevel(g_wl.xdg_surface);
    xdg_toplevel_add_listener(g_wl.xdg_toplevel, &xdg_toplevel_l, NULL);
    xdg_toplevel_set_title(g_wl.xdg_toplevel, "Drawslop");
    xdg_toplevel_set_app_id(g_wl.xdg_toplevel, "drawslop");
    xdg_toplevel_set_min_size(g_wl.xdg_toplevel, 600, 600);
    wl_surface_commit(g_wl.surface);

    wl_display_roundtrip(g_wl.display);
    update_phys_dims();
    g_wl.resized = 0;
    g_wl.open = 1;
    return 1;
}

void dslx_wl_close(void) {
    if (g_wl.xkb_state) xkb_state_unref(g_wl.xkb_state);
    if (g_wl.xkb_keymap) xkb_keymap_unref(g_wl.xkb_keymap);
    if (g_wl.xkb_ctx) xkb_context_unref(g_wl.xkb_ctx);
    if (g_wl.cursor_theme) wl_cursor_theme_destroy(g_wl.cursor_theme);
    if (g_wl.cursor_surface) wl_surface_destroy(g_wl.cursor_surface);
    if (g_wl.tablet_tool) zwp_tablet_tool_v2_destroy(g_wl.tablet_tool);
    if (g_wl.tablet_seat) zwp_tablet_seat_v2_destroy(g_wl.tablet_seat);
    if (g_wl.tablet_mgr) zwp_tablet_manager_v2_destroy(g_wl.tablet_mgr);
    if (g_wl.pointer) wl_pointer_destroy(g_wl.pointer);
    if (g_wl.keyboard) wl_keyboard_destroy(g_wl.keyboard);
    if (g_wl.touch) wl_touch_destroy(g_wl.touch);
    if (g_wl.seat) wl_seat_destroy(g_wl.seat);
    if (g_wl.xdg_toplevel) xdg_toplevel_destroy(g_wl.xdg_toplevel);
    if (g_wl.xdg_surface) xdg_surface_destroy(g_wl.xdg_surface);
    if (g_wl.xdg_wm_base) xdg_wm_base_destroy(g_wl.xdg_wm_base);
    if (g_wl.frac_scale) wp_fractional_scale_v1_destroy(g_wl.frac_scale);
    if (g_wl.frac_mgr) wp_fractional_scale_manager_v1_destroy(g_wl.frac_mgr);
    if (g_wl.viewport) wp_viewport_destroy(g_wl.viewport);
    if (g_wl.viewporter) wp_viewporter_destroy(g_wl.viewporter);
    if (g_wl.surface) wl_surface_destroy(g_wl.surface);
    if (g_wl.shm) wl_shm_destroy(g_wl.shm);
    if (g_wl.compositor) wl_compositor_destroy(g_wl.compositor);
    if (g_wl.registry) wl_registry_destroy(g_wl.registry);
    if (g_wl.display) wl_display_disconnect(g_wl.display);
    if (g_ft_lib) {
        FT_Done_FreeType(g_ft_lib);
        g_ft_lib = NULL;
    }
    memset(&g_wl, 0, sizeof(g_wl));
}

uint64_t dslx_wl_display(void) { return (uint64_t)(uintptr_t)g_wl.display; }
uint64_t dslx_wl_surface(void) { return (uint64_t)(uintptr_t)g_wl.surface; }

void dslx_wl_dims(float *out_w, float *out_h, float *out_scale) {
    if (out_w) *out_w = g_wl.phys_w > 0.0f ? g_wl.phys_w : 1280.0f;
    if (out_h) *out_h = g_wl.phys_h > 0.0f ? g_wl.phys_h : 800.0f;
    if (out_scale) *out_scale = g_wl.scale > 0.0f ? g_wl.scale : 1.0f;
}

int32_t dslx_wl_take_resized(float *out_w, float *out_h, float *out_scale) {
    if (!g_wl.resized) return 0;
    g_wl.resized = 0;
    dslx_wl_dims(out_w, out_h, out_scale);
    return 1;
}

int32_t dslx_wl_is_open(void) { return g_wl.open; }
int32_t dslx_wl_is_closing(void) { return g_wl.closing; }

void dslx_wl_set_title(const uint8_t *title, size_t len) {
    if (!g_wl.xdg_toplevel) return;
    char buf[512];
    size_t n = len < sizeof(buf) - 1 ? len : sizeof(buf) - 1;
    if (n > 0 && title) memcpy(buf, title, n);
    buf[n] = '\0';
    xdg_toplevel_set_title(g_wl.xdg_toplevel, buf);
    wl_display_flush(g_wl.display);
}

void dslx_wl_set_cursor(uint32_t kind) {
    if (g_wl.cursor_kind == kind) return;
    g_wl.cursor_kind = kind;
    apply_cursor();
    if (g_wl.display) wl_display_flush(g_wl.display);
}

int32_t dslx_wl_toggle_fullscreen(void) {
    if (!g_wl.xdg_toplevel) return 0;
    g_wl.fullscreen = !g_wl.fullscreen;
    if (g_wl.fullscreen) xdg_toplevel_set_fullscreen(g_wl.xdg_toplevel, NULL);
    else xdg_toplevel_unset_fullscreen(g_wl.xdg_toplevel);
    wl_display_flush(g_wl.display);
    return 1;
}

static int32_t wl_poll_dispatch(int timeout_ms) {
    if (!g_wl.display) return -1;
    if (wl_display_dispatch_pending(g_wl.display) < 0) {
        g_wl.closing = 1;
        return -1;
    }
    while (wl_display_prepare_read(g_wl.display) != 0) {
        if (wl_display_dispatch_pending(g_wl.display) < 0) {
            g_wl.closing = 1;
            return -1;
        }
    }
    if (wl_display_flush(g_wl.display) < 0 && errno != EAGAIN) {
        wl_display_cancel_read(g_wl.display);
        g_wl.closing = 1;
        return -1;
    }
    if (g_wl.q_head != g_wl.q_tail) {
        timeout_ms = 0;
    }
    struct pollfd pfd = { .fd = wl_display_get_fd(g_wl.display), .events = POLLIN, .revents = 0 };
    int r = poll(&pfd, 1, timeout_ms);
    if (r > 0 && (pfd.revents & POLLIN)) {
        if (wl_display_read_events(g_wl.display) < 0) {
            g_wl.closing = 1;
            return -1;
        }
        int dispatched;
        do {
            dispatched = wl_display_dispatch_pending(g_wl.display);
            if (dispatched < 0) {
                g_wl.closing = 1;
                return -1;
            }
        } while (dispatched > 0);
    } else {
        wl_display_cancel_read(g_wl.display);
        if (r > 0 && (pfd.revents & (POLLERR | POLLHUP))) {
            g_wl.closing = 1;
            return -1;
        }
    }
    return 0;
}

int32_t dslx_wl_pump(uint32_t wait_ms) {
    return wl_poll_dispatch((int)wait_ms);
}

int32_t dslx_wl_peek(void) {
    return wl_poll_dispatch(0);
}

int32_t dslx_wl_pop_event(DslxEv *out) {
    if (g_wl.q_head == g_wl.q_tail) return 0;
    *out = g_wl.q[g_wl.q_head];
    g_wl.q_head = (g_wl.q_head + 1) % EV_CAP;
    return 1;
}

void dslx_wl_push_synthetic(uint32_t kind, uint32_t key) {
    DslxEv ev = {0};
    ev.kind = kind;
    ev.key = key;
    q_push(ev);
}

/* ---- Persistent host state helpers ---- */
void dslx_glyphs_store(const DslxGlyph *src, size_t count) {
    size_t n = count < (4 * 95) ? count : (4 * 95);
    if (n > 0 && src) memcpy(g_glyphs, src, n * sizeof(DslxGlyph));
}
void dslx_glyphs_load(DslxGlyph *dst, size_t count) {
    size_t n = count < (4 * 95) ? count : (4 * 95);
    if (n > 0 && dst) memcpy(dst, g_glyphs, n * sizeof(DslxGlyph));
}
int32_t dslx_opened_claim(void) {
    if (g_opened_claimed) return 0;
    g_opened_claimed = 1;
    return 1;
}
void dslx_export_timer_set(uint64_t ns) { g_export_timer_ns = ns; }
uint64_t dslx_export_timer_get(void) { return g_export_timer_ns; }

/* ---- Fontconfig + FreeType helpers ---- */
static int is_bad_ui_font_path(const char *path) {
    if (!path) return 1;
    if (strstr(path, "Math") || strstr(path, "Serif") || strstr(path, "serif") ||
        strstr(path, "TeX") || strstr(path, "Mono") || strstr(path, "Emoji") ||
        strstr(path, "Oblique") || strstr(path, "Italic")) {
        return 1;
    }
    return 0;
}

int32_t dslx_fc_find_font(int32_t weight, uint8_t *out_path, size_t out_cap) {
    if (!out_path || out_cap < 2) return 0;
    FcInit();
    static const char *const bold_specs[] = {
        "Inter:weight=semibold",
        "Noto Sans:weight=semibold",
        "Liberation Sans:style=Bold",
        "Cantarell:weight=bold",
        "DejaVu Sans:style=Bold",
        "sans-serif:weight=bold",
        NULL
    };
    static const char *const reg_specs[] = {
        "Inter:weight=regular",
        "Noto Sans:weight=regular",
        "Liberation Sans:style=Regular",
        "Cantarell:weight=regular",
        "DejaVu Sans:style=Book",
        "DejaVu Sans:style=Regular",
        "sans-serif:weight=regular",
        NULL
    };
    const char *const *specs = (weight >= 600) ? bold_specs : reg_specs;

    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; specs[i]; i++) {
            FcPattern *pat = FcNameParse((const unsigned char *)specs[i]);
            if (!pat) continue;
            FcConfigSubstitute(NULL, pat, 0);
            FcDefaultSubstitute(pat);
            int res = 0;
            FcPattern *match = FcFontMatch(NULL, pat, &res);
            FcPatternDestroy(pat);
            if (!match) continue;
            unsigned char *file = NULL;
            if (FcPatternGetString(match, "file", 0, &file) == 0 && file) {
                const char *fpath = (const char *)file;
                if (pass == 1 || !is_bad_ui_font_path(fpath)) {
                    size_t len = strlen(fpath);
                    if (len < out_cap) {
                        memcpy(out_path, fpath, len);
                        out_path[len] = '\0';
                        FcPatternDestroy(match);
                        return (int32_t)len;
                    }
                }
            }
            FcPatternDestroy(match);
        }
    }
    return 0;
}

uint64_t dslx_ft_open(const uint8_t *path, size_t path_len, uint32_t px_size) {
    if (!g_ft_lib) {
        if (FT_Init_FreeType(&g_ft_lib) != 0) return 0;
    }
    char buf[1024];
    size_t n = path_len < sizeof(buf) - 1 ? path_len : sizeof(buf) - 1;
    if (n == 0 || !path) return 0;
    memcpy(buf, path, n);
    buf[n] = '\0';

    FT_FaceRec *face = NULL;
    if (FT_New_Face(g_ft_lib, buf, 0, &face) != 0 || !face) return 0;
    FT_Set_Pixel_Sizes(face, 0, px_size > 4 ? px_size : 12);
    return (uint64_t)(uintptr_t)face;
}

void dslx_ft_close(uint64_t face_handle) {
    FT_FaceRec *face = (FT_FaceRec *)(uintptr_t)face_handle;
    if (face) FT_Done_Face(face);
}

void dslx_ft_face_metrics(uint64_t face_handle, int32_t *out_ascender, int32_t *out_height) {
    FT_FaceRec *face = (FT_FaceRec *)(uintptr_t)face_handle;
    if (!face || !face->size) {
        if (out_ascender) *out_ascender = 12;
        if (out_height) *out_height = 16;
        return;
    }
    int32_t asc = (int32_t)((face->size->metrics.ascender + 32) >> 6);
    int32_t h = (int32_t)((face->size->metrics.height + 32) >> 6);
    if (out_ascender) *out_ascender = asc > 0 ? asc : 12;
    if (out_height) *out_height = h > 0 ? h : 16;
}

int32_t dslx_ft_render_char(uint64_t face_handle, uint32_t ch, uint8_t *out_buf, size_t buf_cap, int32_t *out_metrics) {
    FT_FaceRec *face = (FT_FaceRec *)(uintptr_t)face_handle;
    if (!face || !out_metrics) return 0;
    /* FT_LOAD_RENDER = (1 << 2) = 4 */
    if (FT_Load_Char(face, (FT_ULong)ch, 4) != 0 || !face->glyph) return 0;
    FT_GlyphSlotRec *g = face->glyph;
    uint32_t bw = g->bitmap.width;
    uint32_t bh = g->bitmap.rows;
    out_metrics[0] = (int32_t)bw;
    out_metrics[1] = (int32_t)bh;
    out_metrics[2] = (int32_t)g->bitmap_left;
    out_metrics[3] = (int32_t)g->bitmap_top;
    out_metrics[4] = (int32_t)g->advance.x;
    if (bw > 0 && bh > 0 && g->bitmap.buffer && out_buf && (size_t)bw * bh <= buf_cap) {
        int pitch = g->bitmap.pitch;
        for (uint32_t y = 0; y < bh; y++) {
            const uint8_t *row = pitch >= 0
                ? g->bitmap.buffer + (size_t)y * (size_t)pitch
                : g->bitmap.buffer + (size_t)(bh - 1 - y) * (size_t)(-pitch);
            memcpy(out_buf + (size_t)y * bw, row, bw);
        }
    }
    return 1;
}

/* ---- PNG & JPEG helpers (libpng Simplified API + libturbojpeg) ---- */
#define DSLX_PNG_VERSION 1
#define DSLX_PNG_FORMAT_RGBA 3

int32_t dslx_png_probe(const uint8_t *data, size_t len, uint32_t *out_w, uint32_t *out_h) {
    dslx_png_image img;
    memset(&img, 0, sizeof(img));
    img.version = DSLX_PNG_VERSION;
    if (!png_image_begin_read_from_memory(&img, data, len)) {
        png_image_free(&img);
        return 0;
    }
    if (out_w) *out_w = img.width;
    if (out_h) *out_h = img.height;
    png_image_free(&img);
    return (img.width > 0 && img.height > 0) ? 1 : 0;
}

int32_t dslx_png_decode_rgba(const uint8_t *data, size_t len, uint8_t *out_rgba, size_t out_cap) {
    dslx_png_image img;
    memset(&img, 0, sizeof(img));
    img.version = DSLX_PNG_VERSION;
    if (!png_image_begin_read_from_memory(&img, data, len)) {
        png_image_free(&img);
        return 0;
    }
    img.format = DSLX_PNG_FORMAT_RGBA;
    size_t need = (size_t)img.width * (size_t)img.height * 4;
    if (need == 0 || need > out_cap || !out_rgba) {
        png_image_free(&img);
        return 0;
    }
    int ok = png_image_finish_read(&img, NULL, out_rgba, (int32_t)(img.width * 4), NULL);
    png_image_free(&img);
    return ok ? 1 : 0;
}

int32_t dslx_png_encode_file(const uint8_t *path, size_t path_len, uint32_t w, uint32_t h, const uint8_t *rgba, size_t rgba_len) {
    if (!path || path_len == 0 || !rgba || w == 0 || h == 0) return 0;
    if (rgba_len < (size_t)w * (size_t)h * 4) return 0;
    char pbuf[1024];
    size_t n = path_len < sizeof(pbuf) - 1 ? path_len : sizeof(pbuf) - 1;
    memcpy(pbuf, path, n);
    pbuf[n] = '\0';

    dslx_png_image img;
    memset(&img, 0, sizeof(img));
    img.version = DSLX_PNG_VERSION;
    img.width = w;
    img.height = h;
    img.format = DSLX_PNG_FORMAT_RGBA;
    int ok = png_image_write_to_file(&img, pbuf, 0, rgba, (int32_t)(w * 4), NULL);
    png_image_free(&img);
    return ok ? 1 : 0;
}

int32_t dslx_jpeg_probe(const uint8_t *data, size_t len, uint32_t *out_w, uint32_t *out_h) {
    tjhandle h = tjInitDecompress();
    if (!h) return 0;
    int w = 0, ht = 0, subsamp = 0, cs = 0;
    int r = tjDecompressHeader3(h, data, (unsigned long)len, &w, &ht, &subsamp, &cs);
    tjDestroy(h);
    if (r != 0 || w <= 0 || ht <= 0) return 0;
    if (out_w) *out_w = (uint32_t)w;
    if (out_h) *out_h = (uint32_t)ht;
    return 1;
}

int32_t dslx_jpeg_decode_rgba(const uint8_t *data, size_t len, uint8_t *out_rgba, size_t out_cap) {
    tjhandle h = tjInitDecompress();
    if (!h) return 0;
    int w = 0, ht = 0, subsamp = 0, cs = 0;
    if (tjDecompressHeader3(h, data, (unsigned long)len, &w, &ht, &subsamp, &cs) != 0 || w <= 0 || ht <= 0) {
        tjDestroy(h);
        return 0;
    }
    size_t need = (size_t)w * (size_t)ht * 4;
    if (need > out_cap || !out_rgba) {
        tjDestroy(h);
        return 0;
    }
    /* TJPF_RGBA = 7 */
    int r = tjDecompress2(h, data, (unsigned long)len, out_rgba, w, w * 4, ht, 7, 0);
    tjDestroy(h);
    return r == 0 ? 1 : 0;
}

int32_t dslx_jpeg_encode_file(const uint8_t *path, size_t path_len, uint32_t w, uint32_t h, const uint8_t *rgba, size_t rgba_len, int32_t quality) {
    if (!path || path_len == 0 || !rgba || w == 0 || h == 0) return 0;
    if (rgba_len < (size_t)w * (size_t)h * 4) return 0;
    char pbuf[1024];
    size_t n = path_len < sizeof(pbuf) - 1 ? path_len : sizeof(pbuf) - 1;
    memcpy(pbuf, path, n);
    pbuf[n] = '\0';

    tjhandle c = tjInitCompress();
    if (!c) return 0;
    unsigned char *jbuf = NULL;
    unsigned long jsize = 0;
    int q = quality < 1 ? 85 : (quality > 100 ? 100 : quality);
    /* TJPF_RGBA = 7, TJSAMP_420 = 2 */
    int r = tjCompress2(c, rgba, (int)w, (int)(w * 4), (int)h, 7, &jbuf, &jsize, 2, q, 0);
    tjDestroy(c);
    if (r != 0 || !jbuf || jsize == 0) {
        if (jbuf) tjFree(jbuf);
        return 0;
    }
    FILE *fp = fopen(pbuf, "wb");
    int ok = 0;
    if (fp) {
        ok = (fwrite(jbuf, 1, jsize, fp) == jsize) ? 1 : 0;
        fclose(fp);
    }
    tjFree(jbuf);
    return ok;
}
