#include <iostream>
#include <wayland-client.h>
#include "data_sourcer.h"

void global(void *data, struct wl_registry*, uint32_t name, const char *interface, uint32_t version) {
    std::cout << interface;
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

    

    return 0;
}
