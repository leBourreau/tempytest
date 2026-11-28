#pragma once

#ifdef WIN32
#define VK_USE_PLATFORM_WIN32_KHR
#endif
#ifdef __APPLE__
#define VK_USE_PLATFORM_METAL_EXT
#endif
#include <vulkan/vulkan.hpp>

inline constexpr uint32_t MAX_BINDLESS_TEXTURES = 16384;
inline constexpr const char* IMAGE_NOT_FOUND = "./assets/textures/not_found.jpg";