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
