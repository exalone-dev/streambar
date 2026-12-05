#include <iostream>
#include <wayland-client.h>
#include <cstring>
#include "data_sourcer.h"
#include "wlr-layer-shell-unstable-v1-protocol.h"

zwlr_layer_shell_v1 *layer_shell_ptr;
wl_compositor *compositor_ptr;
wl_shm *shm_ptr;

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

    return 0;
}
