#ifndef OWNERS
#define OWNERS

#include <memory>
#include <cairo.h>
#include <pango/pangocairo.h>
#include <wayland-client.h>

template<auto Fn>
struct FnDeleter {
	void operator()(auto* p) const noexcept {
		Fn(p);
	}
};

using CairoSurfacePtr = std::unique_ptr<cairo_surface_t, FnDeleter<cairo_surface_destroy>>;
using CairoPtr = std::unique_ptr<cairo_t, FnDeleter<cairo_destroy>>;
using LayoutPtr = std::unique_ptr<PangoLayout, FnDeleter<g_object_unref>>;
using FontDescriptionPtr = std::unique_ptr<PangoFontDescription, FnDeleter<pango_font_description_free>>;
using BufferPtr = std::unique_ptr<wl_buffer, FnDeleter<wl_buffer_destroy>>;



#endif
