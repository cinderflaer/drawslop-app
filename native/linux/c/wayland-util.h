/* Minimal Wayland protocol ABI declarations for wayland-scanner private-code C output. */
#pragma once
#include <stdint.h>
#include <stddef.h>

#ifndef WL_EXPORT
#define WL_EXPORT __attribute__((visibility("default")))
#endif

struct wl_interface;
struct wl_object;

struct wl_message {
    const char *name;
    const char *signature;
    const struct wl_interface **types;
};

struct wl_interface {
    const char *name;
    int version;
    int method_count;
    const struct wl_message *methods;
    int event_count;
    const struct wl_message *events;
};

struct wl_list {
    struct wl_list *prev;
    struct wl_list *next;
};

struct wl_array {
    size_t size;
    size_t alloc;
    void *data;
};

typedef int32_t wl_fixed_t;

static inline double wl_fixed_to_double(wl_fixed_t f) {
    return (double)f / 256.0;
}

static inline int wl_fixed_to_int(wl_fixed_t f) {
    return f / 256;
}

static inline wl_fixed_t wl_fixed_from_double(double d) {
    return (wl_fixed_t)(d * 256.0);
}

static inline wl_fixed_t wl_fixed_from_int(int i) {
    return (wl_fixed_t)(i * 256);
}

union wl_argument {
    int32_t i;
    uint32_t u;
    wl_fixed_t f;
    const char *s;
    struct wl_object *o;
    uint32_t n;
    struct wl_array *a;
    int32_t h;
};
