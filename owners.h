#ifndef OWNERS
#define OWNERS

#include <memory>
#include <utility>
#include <sys/mman.h>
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
using LayoutPtr = std::unique_ptr<PangoLayout, FnDeleter<g_object_unref>>;
using FontDescriptionPtr = std::unique_ptr<PangoFontDescription, FnDeleter<pango_font_description_free>>;
using BufferPtr = std::unique_ptr<wl_buffer, FnDeleter<wl_buffer_destroy>>;



#endif
