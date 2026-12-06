#ifndef WAR_VULKAN_H
#define WAR_VULKAN_H

#include <SDL.h>

typedef struct WarVulkan WarVulkan;

WarVulkan *war_vulkan_create(SDL_Window *window, int frame_w, int frame_h);
void war_vulkan_destroy(WarVulkan *vk);
int war_vulkan_resize_surface(WarVulkan *vk);
int war_vulkan_set_frame_size(WarVulkan *vk, int frame_w, int frame_h);
int war_vulkan_set_filter(WarVulkan *vk, int nearest);
int war_vulkan_is_nearest(const WarVulkan *vk);
int war_vulkan_present(WarVulkan *vk, const void *rgba_pixels, int pitch,
                       int frame_w, int frame_h, const SDL_Rect *dest_rect);
const char *war_vulkan_device_name(const WarVulkan *vk);
int war_vulkan_swapchain_width(const WarVulkan *vk);
int war_vulkan_swapchain_height(const WarVulkan *vk);

#endif
