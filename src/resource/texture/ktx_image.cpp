#include "ktx_image.hpp"
#include <stdexcept>
#include <filesystem>
#include "common/file.hpp"
#if _WIN32
#define WIN32_LEAN_AND_MEAN
#endif

namespace {
void check_ktx_error(KTX_error_code code) {
    if ((code != KTX_SUCCESS)) {
        throw std::runtime_error(ktxErrorString(code));
    }
}
}  // namespace
namespace resource::image {
KtxImage::KtxImage(const std::string& path) {
    check_ktx_error(ktxTexture_CreateFromNamedFile(
        path.c_str(), KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &handle));
}
KtxImage::~KtxImage() {
    if (handle) {
        ktxTexture_Destroy(handle);
    }
}

}  // namespace resource::image