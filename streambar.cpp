#include <algorithm>
#include <string>
#include <string_view>
#include <random>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <poll.h>
#include <cairo.h>
#include <pango/pangocairo.h>
#include <wayland-client.h>
#include <cstring>
#include <utility>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <cmath>
#include <iostream>
#include "data_sourcer.h"
#include "formatter.h"
#include "wlr-layer-shell-unstable-v1-protocol.h"
#include "ext-workspace-v1-protocol.h"
#include "fractional-scale-v1-protocol.h"
#include "viewporter-protocol.h"
#include "owners.h"

struct Color {
	double red{};
	double green{};
	double blue{};
};

struct State {
	WlCompositorPtr compositor{};
	ZwlrLayerShellPtr layer_shell{};
	WlShmPtr shm{};
	ext_workspace_manager_v1 *ws_manager{};
	WpFractionalScaleManagerPtr fractional_scale_manager{};
	WpViewporterPtr viewporter{};
	WlSurfacePtr surface{};
	ZwlrLayerSurfacePtr layer_surface{};
	WpFractionalScalePtr fractional_scale{};
	WpViewportPtr viewport{};
	int width{};
	int height{};
	bool needs_redraw{};
	bool is_running{true};
	uint32_t scale{120};
};

constexpr uint32_t COMPOSITOR_VERSION{4}; // wl_surface.damage_buffer
constexpr uint32_t LAYER_SHELL_VERSION{1};
constexpr uint32_t SHM_VERSION{1};
constexpr uint32_t WORKSPACE_VERSION{1};
constexpr uint32_t FRACTIONAL_SCALE_VERSION{1};
constexpr uint32_t VIEWPORTER_VERSION{1};
constexpr uint32_t BAR_HEIGHT = 30;
constexpr int PADDING = 10;
constexpr int SPACING = 8;
constexpr Color BACKGROUND { 0.102, 0.106, 0.149 };
constexpr Color FOREGROUND { 0.753, 0.792, 0.961 };
constexpr Color DIM { 0.337, 0.373, 0.537 };
constexpr Color ACTIVE { 0.478, 0.635, 0.969 };

enum class Alignment {
	Left,
	Right,
	Center,
};

struct Module {
	std::function<std::string()> update;
	std::string cache;
	std::chrono::milliseconds interval;
	std::chrono::steady_clock::time_point deadline;
	Alignment position{Alignment::Right};
};

std::vector<Module> modules;

struct Workspace {
	ext_workspace_handle_v1* ws_handle{nullptr};
	std::string name{};
	uint32_t state{};
};

std::vector<std::unique_ptr<Workspace>> workspaces;

void update_modules(State& state) {
	const auto now = std::chrono::steady_clock::now();
	for (auto& module : modules) {
		if (module.deadline > now) continue;
		std::string new_value = module.update();
		if (new_value != module.cache) {
			state.needs_redraw = true;
			module.cache = std::move(new_value);
		}
		module.deadline += module.interval;
		if (module.deadline <= now) {
			module.deadline = now + module.interval;
		}	
	}
}

void ws_handle_name(void *data, ext_workspace_handle_v1*, const char *name) {
	auto* ws{static_cast<Workspace*>(data)};
	ws->name = name;
}
void ws_handle_state(void *data, ext_workspace_handle_v1*, uint32_t state) {
	auto* ws{static_cast<Workspace*>(data)};
	ws->state = state;
}
void ws_handle_removed(void *data, ext_workspace_handle_v1 *handle) {
	ext_workspace_handle_v1_destroy(handle);
	std::erase_if(workspaces, [data](const std::unique_ptr<Workspace>& entry) { return entry.get() == data; });
}
void ws_handle_id(void*, ext_workspace_handle_v1*, const char*) {
}
void ws_handle_coordinates(void*, ext_workspace_handle_v1*, wl_array*) {
}
void ws_handle_capabilities(void*, ext_workspace_handle_v1*, uint32_t) {
}

const ext_workspace_handle_v1_listener ws_handle_listener = {
	.id = ws_handle_id,
	.name = ws_handle_name,
	.coordinates = ws_handle_coordinates,
	.state = ws_handle_state,
	.capabilities = ws_handle_capabilities,
	.removed = ws_handle_removed,
};

void ws_manager_workspace_group(void *data, struct ext_workspace_manager_v1*, struct ext_workspace_group_handle_v1*) {
}
void ws_manager_workspace(void *data, struct ext_workspace_manager_v1*, struct ext_workspace_handle_v1* handle) {
	auto ws{std::make_unique<Workspace>()};
	ws->ws_handle = handle;
	ext_workspace_handle_v1_add_listener(handle, &ws_handle_listener, ws.get());
	workspaces.push_back(std::move(ws));
}
void ws_manager_done(void *data, struct ext_workspace_manager_v1*) {
	State *state = static_cast<State*>(data);
	state->needs_redraw = true;
}
void ws_manager_finished(void *data, struct ext_workspace_manager_v1*) {
}

const ext_workspace_manager_v1_listener ws_manager_listener = {
	.workspace_group = ws_manager_workspace_group,
	.workspace = ws_manager_workspace,
	.done = ws_manager_done,
	.finished = ws_manager_finished,
};

void fractional_scale_preferred(void* data, wp_fractional_scale_v1*, uint32_t scale) {
	State *state = static_cast<State*>(data);
	if (state->scale == scale) return;
	state->scale = scale;
	state->needs_redraw = true;
}

const wp_fractional_scale_v1_listener fractional_scale_listener = {
	.preferred_scale = fractional_scale_preferred,
};

void global(void *data, struct wl_registry *registry, uint32_t name, const char *interface, uint32_t version) {
	State *state = static_cast<State*>(data);
	if (strcmp(interface, "wl_compositor") == 0) {
		state->compositor.reset((wl_compositor*)wl_registry_bind(registry, name, &wl_compositor_interface, std::min(version, COMPOSITOR_VERSION)));
	}
	if (strcmp(interface, "zwlr_layer_shell_v1") == 0) {
		state->layer_shell.reset((zwlr_layer_shell_v1*)wl_registry_bind(registry, name, &zwlr_layer_shell_v1_interface, std::min(version, LAYER_SHELL_VERSION)));
	}
	if (strcmp(interface, "wl_shm") == 0) {
		state->shm.reset((wl_shm*)wl_registry_bind(registry, name, &wl_shm_interface, std::min(version, SHM_VERSION)));
	}
	if (strcmp(interface, "ext_workspace_manager_v1") == 0) {
		state->ws_manager = (ext_workspace_manager_v1*)wl_registry_bind(registry, name, &ext_workspace_manager_v1_interface, std::min(version, WORKSPACE_VERSION));
		ext_workspace_manager_v1_add_listener(state->ws_manager, &ws_manager_listener, state);
	}
	if (strcmp(interface, "wp_fractional_scale_manager_v1") == 0) {
		state->fractional_scale_manager.reset((wp_fractional_scale_manager_v1*)wl_registry_bind(registry, name, &wp_fractional_scale_manager_v1_interface, std::min(version, FRACTIONAL_SCALE_VERSION)));
	}
	if (strcmp(interface, "wp_viewporter") == 0) {
		state->viewporter.reset((wp_viewporter*)wl_registry_bind(registry, name, &wp_viewporter_interface, std::min(version, VIEWPORTER_VERSION)));
	}
}

void global_remove(void *data, struct wl_registry*, uint32_t name) {
}

std::string randname() { 
	constexpr std::string_view charset{"0123456789abcdefghijklmnopqrstuvwxyz"};
	std::random_device rd{};
	static std::mt19937 engine(rd());
	std::uniform_int_distribution<std::size_t> dist(0, charset.size() - 1);
	std::string name {"/streambar_shm-"};

	for (int i = 0; i < 8; i++) {
		name += charset[dist(engine)];
	}

	return name;
}

Fd create_shm() {
	int retries = 100;
	do {
		std::string file_name = randname();
		--retries;
		int fd = shm_open(file_name.c_str(), O_RDWR | O_CREAT | O_EXCL, 0600);
		if (fd >= 0) {
			shm_unlink(file_name.c_str());
			return Fd{fd};
		}
	} while (retries > 0 && errno == EEXIST);
	return {};
}		

Fd allocate_shm(size_t size) {
	Fd fd = create_shm();
	if (!fd) return {};

	int ret;
	do {
		ret = ftruncate(fd.get(), size);
	} while (ret < 0 && errno == EINTR);
	if (ret < 0) {
		return {};
	}
	return fd;
}

void wl_buffer_release(void *data, struct wl_buffer *wl_buffer) {
	wl_buffer_destroy(wl_buffer);
}

const struct wl_buffer_listener wl_buffer_listener = {
	.release = wl_buffer_release,
};

void set_color(cairo_t *cairo, Color color) {
	cairo_set_source_rgb(cairo, color.red, color.green, color.blue);
}

int measure_text(PangoLayout *layout, const std::string& text) {
	int layout_width{};

	pango_layout_set_text(layout, text.c_str(), -1);
	pango_layout_get_pixel_size(layout, &layout_width, nullptr);

	return layout_width;
}

int draw_text_at(cairo_t *cairo, PangoLayout *layout, const std::string& text, int x, int height) {
	int layout_height{};
	int layout_width{};

	pango_layout_set_text(layout, text.c_str(), -1);
	pango_layout_get_pixel_size(layout, &layout_width, &layout_height);

	cairo_move_to(cairo, x, (height - layout_height) / 2);
	pango_cairo_show_layout(cairo, layout);
	
	return layout_width;
}

void draw_text(cairo_t *cairo, PangoLayout *layout, const std::string& text, Alignment align, int width, int height) {
	int layout_width{};

	pango_layout_set_text(layout, text.c_str(), -1);
	pango_layout_get_pixel_size(layout, &layout_width, nullptr);

	int x{};
	switch (align) {
		case Alignment::Left: 
			x = PADDING;
			break;
		case Alignment::Right:
			x = width - layout_width - PADDING;
			break;
		case Alignment::Center:
			x = (width - layout_width) / 2;
			break;
	}

	draw_text_at(cairo, layout, text, x, height);
}

int group_width(PangoLayout *layout, Alignment position, int sep_width) {
	int total{};
	int count{};
	for (const auto& module : modules) {
		if (module.position == position) {
			total += measure_text(layout, module.cache);
			count++;
		}
	}
	if (count != 0) total += (count - 1) * sep_width;
	return total;
}

void draw_group(cairo_t *cairo, PangoLayout *layout, Alignment position, int start, int sep_width, int height) {
	int x = start;
	bool first{true};
	for (const auto& module : modules) {
		if (module.position == position) {
			if (!first){
				set_color(cairo, DIM);
				draw_text_at(cairo, layout, " | ", x, height);
				x += sep_width;
			} else {
				first = false;
			}
			set_color(cairo, FOREGROUND);
			x += draw_text_at(cairo, layout, module.cache, x, height);
		}
	}
}

struct wl_buffer *draw_frame(const State& state, int scaled_width, int scaled_height, int width, int height) {
	int stride = cairo_format_stride_for_width(CAIRO_FORMAT_RGB24, scaled_width);
	if (stride == -1) return NULL;
	int size { stride * scaled_height };
	
	Fd fd = allocate_shm(size);
	if (!fd) return NULL;

	Mmap memmap(mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd.get(), 0), size);

	if (!memmap) {
		return NULL;
	}

	auto data = static_cast<unsigned char*>(memmap.get_addr());
		
	auto pool = wl_shm_create_pool(state.shm.get(), fd.get(), size);
	WlBufferPtr buffer(wl_shm_pool_create_buffer(pool, 0, 
			scaled_width, scaled_height, stride, WL_SHM_FORMAT_XRGB8888));
	wl_shm_pool_destroy(pool);

	// start of cairo logic
	CairoSurfacePtr cairo_surface(cairo_image_surface_create_for_data(data, CAIRO_FORMAT_RGB24, scaled_width, scaled_height, stride));
	auto status_surface = cairo_surface_status(cairo_surface.get());
	if (status_surface != CAIRO_STATUS_SUCCESS) {
		// handle logic later
		return NULL;
	}
	cairo_surface_set_device_scale(cairo_surface.get(), state.scale /120.0, state.scale /120.0);
	CairoPtr cairo(cairo_create(cairo_surface.get()));
	auto status_cairo = cairo_status(cairo.get());
	if (status_cairo != CAIRO_STATUS_SUCCESS) {
		// handle logic later
		return NULL;
	}
	
	set_color(cairo.get(), BACKGROUND);
	cairo_paint(cairo.get());

	PangoLayoutPtr layout(pango_cairo_create_layout(cairo.get()));
	PangoFontDescriptionPtr font_description(pango_font_description_from_string("JetBrainsMono Nerd Font Bold 16px"));
	pango_layout_set_font_description(layout.get(), font_description.get());

	int sep_width{measure_text(layout.get(), " | ")};

	int right_total = group_width(layout.get(), Alignment::Right, sep_width);
	int center_total = group_width(layout.get(), Alignment::Center, sep_width);

	int right_start = width - PADDING - right_total;
	int center_start = (width - center_total) / 2;

	draw_group(cairo.get(), layout.get(), Alignment::Right, right_start, sep_width, height);
	draw_group(cairo.get(), layout.get(), Alignment::Center, center_start, sep_width, height);

	int running_x{PADDING};
	set_color(cairo.get(), DIM);
	for (const auto& w : workspaces) {
		if (!(w->state & EXT_WORKSPACE_HANDLE_V1_STATE_HIDDEN)) {
			if (w->state & EXT_WORKSPACE_HANDLE_V1_STATE_ACTIVE) {
				set_color(cairo.get(), ACTIVE);
			}
			int increment = draw_text_at(cairo.get(), layout.get(), w->name, running_x, height);
			running_x += increment + SPACING;
			set_color(cairo.get(), DIM);
		}
	}

	draw_group(cairo.get(), layout.get(), Alignment::Left, running_x, sep_width, height);

	cairo_surface_flush(cairo_surface.get());
	wl_buffer_add_listener(buffer.get(), &wl_buffer_listener, NULL);
	return buffer.release();
}

void present_frame(State& state) {
	if (state.width == 0 || state.height == 0) return;

	int scaled_width = static_cast<int>(std::lround((state.width * state.scale) / 120.0));
	int scaled_height = static_cast<int>(std::lround((state.height * state.scale) / 120.0));

	auto buffer = draw_frame(state, scaled_width, scaled_height, state.width, state.height);
	if (!buffer) return;
	wl_surface_attach(state.surface.get(), buffer, 0, 0);
	wl_surface_damage_buffer(state.surface.get(), 0, 0, scaled_width, scaled_height);
	if (state.viewport) wp_viewport_set_destination(state.viewport.get(), state.width, state.height);
	wl_surface_commit(state.surface.get());

	state.needs_redraw = false;
}

void layer_surface_configure(void *data, struct zwlr_layer_surface_v1 *layer_surface, uint32_t serial, uint32_t width, uint32_t height) {
	State *state = static_cast<State*>(data);
	state->width = static_cast<int>(width);
	state->height = static_cast<int>(height);
	zwlr_layer_surface_v1_ack_configure(layer_surface, serial);
	
	present_frame(*state);
}

void layer_surface_closed(void *data, zwlr_layer_surface_v1 *layer_surface) {
	State *state = static_cast<State*>(data);
	state->is_running = false;
}

int main() {

	WlDisplayPtr display(wl_display_connect(NULL));
	if (!display) {
		std::cerr << "streambar: wayland display connection failed" << std::endl;
		return 1;
	}

	WlRegistryPtr registry(wl_display_get_registry(display.get()));

	State state{};

	wl_registry_listener listener;
	listener.global = global;
	listener.global_remove = global_remove;
	wl_registry_add_listener(registry.get(), &listener, &state);

	wl_display_roundtrip(display.get());
	
	if (!state.compositor) {
		std::cerr << "streambar: compositor doesn't support wl_compositor" << std::endl;
		return 1;
	}
	if (!state.layer_shell) {
		std::cerr << "streambar: compositor doesn't support wlr-layer-shell" << std::endl;
		return 1;
	}
	if (!state.shm) {
		std::cerr << "streambar: compositor doesn't support wl_shm" << std::endl;
		return 1;
	}

	state.surface.reset(wl_compositor_create_surface(state.compositor.get()));

	if (state.fractional_scale_manager && state.viewporter) {
		state.fractional_scale.reset(wp_fractional_scale_manager_v1_get_fractional_scale(state.fractional_scale_manager.get(), state.surface.get()));
		state.viewport.reset(wp_viewporter_get_viewport(state.viewporter.get(), state.surface.get()));

		wp_fractional_scale_v1_add_listener(state.fractional_scale.get(), &fractional_scale_listener, &state);
	}
	
	state.layer_surface.reset(zwlr_layer_shell_v1_get_layer_surface(state.layer_shell.get(), state.surface.get(), NULL, ZWLR_LAYER_SHELL_V1_LAYER_TOP, "streambar"));

	zwlr_layer_surface_v1_listener layer_surface_listener;
	layer_surface_listener.configure = layer_surface_configure;
	layer_surface_listener.closed = layer_surface_closed;
	zwlr_layer_surface_v1_add_listener(state.layer_surface.get(), &layer_surface_listener, &state);

	zwlr_layer_surface_v1_set_anchor(state.layer_surface.get(), ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT | ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
	zwlr_layer_surface_v1_set_size(state.layer_surface.get(), 0, BAR_HEIGHT);
	zwlr_layer_surface_v1_set_exclusive_zone(state.layer_surface.get(), BAR_HEIGHT);
	
	modules.push_back(Module {
		.update = [] { 
			return net_format(net_get());
		},
		.interval{5000},
	});

	modules.push_back(Module {
		.update = [prev = cpu_get()] () mutable { 
			CpuTimes cur = cpu_get();
			std::string result = cpu_format(prev, cur);
			prev = cur;
			return "CPU: " + result;
		},
		.interval{1000},
	});

	modules.push_back(Module {
		.update = [] { 
			return "Mem: " + mem_format(mem_get());
		},
		.interval{2000},
	});

	modules.push_back(Module {
		.update = [] { 
			return "Disk: " + disk_format(disk_get());
		},
		.interval{30000},
	});

	modules.push_back(Module {
		.update = [] { 
			return clock_format(time_get());
		},
		.interval{1000},
		.position = Alignment::Center,
	});

	update_modules(state);

	wl_surface_commit(state.surface.get());

	wl_display_roundtrip(display.get());

	auto wl_fd = wl_display_get_fd(display.get());

	pollfd pfd{ .fd = wl_fd, .events = POLLIN, .revents = 0 };

	while(state.is_running) {
		update_modules(state);

		while (wl_display_prepare_read(display.get()) != 0) {
			wl_display_dispatch_pending(display.get());
		}

		if (state.needs_redraw) {
			present_frame(state);
		}

		std::chrono::steady_clock::time_point earliest{std::chrono::steady_clock::time_point::max()};
		for (const auto& module : modules) {
			if (module.deadline < earliest) earliest = module.deadline;
		}

		auto until_next = std::chrono::ceil<std::chrono::milliseconds>(earliest - std::chrono::steady_clock::now());
		int timeout_ms = static_cast<int>(std::max<long long>(until_next.count(), 0));

		wl_display_flush(display.get());
		int ready = poll(&pfd, 1, timeout_ms);
		if (ready == -1) {
			wl_display_cancel_read(display.get());
			break;
		} else if (ready == 0) { 
			wl_display_cancel_read(display.get());
		} else {
			if (wl_display_read_events(display.get()) == -1) {
				break;
			}
		}

		wl_display_dispatch_pending(display.get());
	}

	return 0;
}
