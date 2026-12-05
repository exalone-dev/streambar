#include <iostream>
#include <wayland-client.h>
#include <cstring>
#include "data_sourcer.h"
#include "wlr-layer-shell-unstable-v1-protocol.h"

zwlr_layer_shell_v1 *layer_shell_ptr;
wl_compositor *compositor_ptr;
wl_shm *shm_ptr;
uint32_t width;
uint32_t height;
bool is_running = true;
const uint32_t BAR_HEIGHT = 30;

void global(void *data, struct wl_registry *registry, uint32_t name, const char *interface, uint32_t version) {
    if (strcmp(interface, "wl_compositor") == 0) {
	compositor_ptr = (wl_compositor*)wl_registry_bind(registry, name, &wl_compositor_interface, version);
    }
    if (strcmp(interface, "zwlr_layer_shell_v1") == 0) {
	layer_shell_ptr = (zwlr_layer_shell_v1*)wl_registry_bind(registry, name, &zwlr_layer_shell_v1_interface, version);
    }
    if (strcmp(interface, "wl_shm") == 0) {
	shm_ptr = (wl_shm*)wl_registry_bind(registry, name, &wl_shm_interface, version);
    }
}

void global_remove(void *data, struct wl_registry*, uint32_t name) {
     
}

void layer_surface_configure(void *data, struct zwlr_layer_surface_v1 *layer_surface, uint32_t serial, uint32_t width, uint32_t height) {
    zwlr_layer_surface_v1_ack_configure(layer_surface, serial);
    ::width = width;
    ::height = height;
}

void layer_surface_closed(void *data, zwlr_layer_surface_v1 *layer_surface) {
    is_running = false;
}

int main() {

    auto display = wl_display_connect(NULL);
    if (!display) return 1;

    auto registry = wl_display_get_registry(display);

    wl_registry_listener listener;
    listener.global = global;
    listener.global_remove = global_remove;
    wl_registry_add_listener(registry, &listener, NULL);

    wl_display_roundtrip(display);
    
    if (!compositor_ptr) return 1;
    if (!layer_shell_ptr) return 1;
    if (!shm_ptr) return 1;

    auto surface = wl_compositor_create_surface(compositor_ptr);
    
    auto layer_surface = zwlr_layer_shell_v1_get_layer_surface(layer_shell_ptr, surface, NULL, ZWLR_LAYER_SHELL_V1_LAYER_TOP, "streambar");

    zwlr_layer_surface_v1_listener layer_surface_listener;
    layer_surface_listener.configure = layer_surface_configure;
    layer_surface_listener.closed = layer_surface_closed;
    zwlr_layer_surface_v1_add_listener(layer_surface, &layer_surface_listener, NULL);

    zwlr_layer_surface_v1_set_anchor(layer_surface, ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT | ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
    zwlr_layer_surface_v1_set_size(layer_surface, 0, BAR_HEIGHT);
    zwlr_layer_surface_v1_set_exclusive_zone(layer_surface, BAR_HEIGHT);

    wl_surface_commit(surface);

    wl_display_roundtrip(display);

    while(wl_display_dispatch(display) != -1 && is_running) {

    }

    zwlr_layer_surface_v1_destroy(layer_surface);
    wl_surface_destroy(surface);
    wl_display_disconnect(display);

    return 0;
}
