#ifndef OWNERS
#define OWNERS

#include <memory>
#include <utility>
#include <cairo.h>
#include <pango/pangocairo.h>
#include <wayland-client.h>
#include <unistd.h>

template<auto Fn>
struct FnDeleter {
	void operator()(auto* p) const noexcept {
		Fn(p);
	}
};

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

using CairoSurfacePtr = std::unique_ptr<cairo_surface_t, FnDeleter<cairo_surface_destroy>>;
using CairoPtr = std::unique_ptr<cairo_t, FnDeleter<cairo_destroy>>;
using LayoutPtr = std::unique_ptr<PangoLayout, FnDeleter<g_object_unref>>;
using FontDescriptionPtr = std::unique_ptr<PangoFontDescription, FnDeleter<pango_font_description_free>>;
using BufferPtr = std::unique_ptr<wl_buffer, FnDeleter<wl_buffer_destroy>>;



#endif
