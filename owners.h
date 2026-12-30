#ifndef OWNERS
#define OWNERS

#include <memory>
#include <utility>
#include <sys/mman.h>
#include <cairo.h>
#include <pango/pangocairo.h>
#include <wayland-client.h>
#include <unistd.h>
#include "wlr-layer-shell-unstable-v1-protocol.h"
#include "fractional-scale-v1-protocol.h"
#include "viewporter-protocol.h"

template<auto Fn>
struct FnDeleter {
	void operator()(auto* p) const noexcept {
		Fn(p);
	}
};

// this project binds layer shell version 1, which doesn't offer a destroy
// request (it was only offered in version 3), so below is a wrapper
// which handles cleaning up the client-side wl_proxy. There is nothing
// sent over to the compositor-side but that is fine since all that gets
// cleaned up on disconnect.
//
// reminder: switch to the layer shell destroy if a version 3 bump happens
inline void layer_shell_proxy_destroy(zwlr_layer_shell_v1 *layer_shell) {
	wl_proxy *layer_shell_proxy = reinterpret_cast<wl_proxy*>(layer_shell);
	wl_proxy_destroy(layer_shell_proxy);
}

class Fd {
	private:
		int fd_{-1};	
	public:
		Fd() = default;

		explicit Fd(int fd) : fd_{fd} {}

		~Fd() {
			if (fd_ >= 0) close(fd_);
		}

		Fd(const Fd&) = delete;
		Fd& operator=(const Fd&) = delete;
		
		Fd(Fd&& other) noexcept : fd_{std::exchange(other.fd_, -1)} {}
		Fd& operator=(Fd&& other) noexcept {
			if (this == &other) return *this; 
			if (fd_ >= 0) close(fd_);
			fd_ = std::exchange(other.fd_, -1);
			return *this;
		}

		int get() const noexcept {
			return fd_;
		}

		explicit operator bool() const noexcept {
			return (fd_ >= 0);
		}
};

class Mmap {
	private: 
		void *addr_{MAP_FAILED};
		std::size_t size_{0};
	public:
		Mmap() = default;

		explicit Mmap(void * addr, std::size_t size) : addr_{addr}, size_{size} {}

		~Mmap() {
			if (addr_ != MAP_FAILED) munmap(addr_, size_);
		}

		Mmap(const Mmap&) = delete;
		Mmap& operator=(const Mmap&) = delete;

		Mmap(Mmap&& other) noexcept : addr_{std::exchange(other.addr_, MAP_FAILED)}, size_{std::exchange(other.size_, 0)} {}
		Mmap& operator=(Mmap&& other) noexcept {
			if (this == &other) return *this;
			if (addr_ != MAP_FAILED) munmap(addr_, size_);
			addr_ = std::exchange(other.addr_, MAP_FAILED);
			size_ = std::exchange(other.size_, 0);
			return *this;
		}

		void* get_addr() const noexcept {
			return addr_;
		}

		std::size_t get_size() const noexcept {
			return size_;
		}

		explicit operator bool() const noexcept {
			return (addr_ != MAP_FAILED);
		}
};

using CairoSurfacePtr = std::unique_ptr<cairo_surface_t, FnDeleter<cairo_surface_destroy>>;
using CairoPtr = std::unique_ptr<cairo_t, FnDeleter<cairo_destroy>>;

using PangoLayoutPtr = std::unique_ptr<PangoLayout, FnDeleter<g_object_unref>>;
using PangoFontDescriptionPtr = std::unique_ptr<PangoFontDescription, FnDeleter<pango_font_description_free>>;

using WlBufferPtr = std::unique_ptr<wl_buffer, FnDeleter<wl_buffer_destroy>>;
using WlDisplayPtr = std::unique_ptr<wl_display, FnDeleter<wl_display_disconnect>>;
using WlRegistryPtr = std::unique_ptr<wl_registry, FnDeleter<wl_registry_destroy>>;
using WlCompositorPtr = std::unique_ptr<wl_compositor, FnDeleter<wl_compositor_destroy>>;
using WlShmPtr = std::unique_ptr<wl_shm, FnDeleter<wl_shm_destroy>>;
using ZwlrLayerShellPtr = std::unique_ptr<zwlr_layer_shell_v1, FnDeleter<layer_shell_proxy_destroy>>;
using ZwlrLayerSurfacePtr = std::unique_ptr<zwlr_layer_surface_v1, FnDeleter<zwlr_layer_surface_v1_destroy>>;
using WlSurfacePtr = std::unique_ptr<wl_surface, FnDeleter<wl_surface_destroy>>;
using WpFractionalScaleManagerPtr = std::unique_ptr<wp_fractional_scale_manager_v1, FnDeleter<wp_fractional_scale_manager_v1_destroy>>;
using WpFractionalScalePtr = std::unique_ptr<wp_fractional_scale_v1, FnDeleter<wp_fractional_scale_v1_destroy>>;
using WpViewporterPtr = std::unique_ptr<wp_viewporter, FnDeleter<wp_viewporter_destroy>>;
using WpViewportPtr = std::unique_ptr<wp_viewport, FnDeleter<wp_viewport_destroy>>;

#endif
