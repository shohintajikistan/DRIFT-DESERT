#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
namespace shohin {
class FilamentRenderer {
public:
 FilamentRenderer() noexcept; ~FilamentRenderer();
 FilamentRenderer(const FilamentRenderer&)=delete;
 FilamentRenderer& operator=(const FilamentRenderer&)=delete;
 bool initialize(void* nativeWindow,const void* materialPackage,std::size_t packageSize) noexcept;
 void resize(std::uint32_t width,std::uint32_t height) noexcept;
 void renderFrame() noexcept; void shutdown() noexcept;
 [[nodiscard]] bool ready() const noexcept;
private: struct Impl; std::unique_ptr<Impl> impl_;
};
}
