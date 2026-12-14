#ifndef MUTALISK_VULKAN_TEXTURE_H_
#define MUTALISK_VULKAN_TEXTURE_H_

#include "Device.h"
#include <string>
#include <vector>

namespace mutalisk
{
namespace vulkan
{
class FrameLoop;

  // RGBA8 pixels read from an image file, row by row from the top
struct Image
{
    uint32_t width;
    uint32_t height;
    std::vector<unsigned char> pixels;
};

  // reads PNG, TGA, BMP and JPEG files; throws std::runtime_error naming the file
Image readImage(std::string const &path);

  // An RGBA8 image the shaders sample, with a full mipmap chain when asked for.
class Texture
{
  public:
    enum Mipmaps
    {
        WithoutMipmaps,
        WithMipmaps
    };

    Texture(Device const &device, FrameLoop &frames, uint32_t width, uint32_t height, void const *rgbaPixels, Mipmaps mipmaps);
    ~Texture();

    // reads PNG, TGA, BMP and JPEG files; throws std::runtime_error naming the file
    static Texture *load(Device const &device, FrameLoop &frames, std::string const &path, Mipmaps mipmaps);

    VkImageView view() const
    {
        return mView;
    }
    uint32_t width() const
    {
        return mWidth;
    }
    uint32_t height() const
    {
        return mHeight;
    }

  private:
    Texture(Texture const &);
    Texture &operator=(Texture const &);

    void createImage(Device const &device);
    void upload(Device const &device, FrameLoop &frames, void const *rgbaPixels);
    void recordMipmaps(VkCommandBuffer commands) const;

    VkDevice mDevice;
    uint32_t mWidth;
    uint32_t mHeight;
    uint32_t mMipLevels;
    VkImage mImage;
    VkDeviceMemory mMemory;
    VkImageView mView;
};

} // namespace vulkan
} // namespace mutalisk

#endif // MUTALISK_VULKAN_TEXTURE_H_
