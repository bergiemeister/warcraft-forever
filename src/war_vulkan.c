#include "war_vulkan.h"
#include "war_vk_abi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WAR_VK_MAX_FRAMES 2
#define WAR_VK_MAX_SWAP_IMAGES 16

static const uint32_t war_vk_vert_spv[] = {
    0x07230203u, 0x00010000u, 0x00000000u, 0x00000024u, 0x00000000u,
    0x00020011u, 0x00000001u, 0x0003000eu, 0x00000000u, 0x00000001u,
    0x0008000fu, 0x00000000u, 0x00000015u, 0x6e69616du, 0x00000000u,
    0x00000008u, 0x0000000bu, 0x0000000du, 0x00050048u, 0x00000006u,
    0x00000000u, 0x0000000bu, 0x00000000u, 0x00030047u, 0x00000006u,
    0x00000002u, 0x00040047u, 0x0000000bu, 0x0000000bu, 0x0000002au,
    0x00040047u, 0x0000000du, 0x0000001eu, 0x00000000u, 0x00020013u,
    0x00000001u, 0x00030021u, 0x00000002u, 0x00000001u, 0x00030016u,
    0x00000003u, 0x00000020u, 0x00040017u, 0x00000004u, 0x00000003u,
    0x00000002u, 0x00040017u, 0x00000005u, 0x00000003u, 0x00000004u,
    0x0003001eu, 0x00000006u, 0x00000005u, 0x00040020u, 0x00000007u,
    0x00000003u, 0x00000006u, 0x0004003bu, 0x00000007u, 0x00000008u,
    0x00000003u, 0x00040015u, 0x00000009u, 0x00000020u, 0x00000001u,
    0x00040020u, 0x0000000au, 0x00000001u, 0x00000009u, 0x0004003bu,
    0x0000000au, 0x0000000bu, 0x00000001u, 0x00040020u, 0x0000000cu,
    0x00000003u, 0x00000004u, 0x0004003bu, 0x0000000cu, 0x0000000du,
    0x00000003u, 0x00040020u, 0x0000000eu, 0x00000003u, 0x00000005u,
    0x0004002bu, 0x00000009u, 0x00000010u, 0x00000000u, 0x0004002bu,
    0x00000009u, 0x0000000fu, 0x00000001u, 0x0004002bu, 0x00000003u,
    0x00000012u, 0x40000000u, 0x0004002bu, 0x00000003u, 0x00000013u,
    0x3f800000u, 0x0004002bu, 0x00000003u, 0x00000014u, 0x00000000u,
    0x00050036u, 0x00000001u, 0x00000015u, 0x00000000u, 0x00000002u,
    0x000200f8u, 0x00000016u, 0x0004003du, 0x00000009u, 0x00000017u,
    0x0000000bu, 0x000500c7u, 0x00000009u, 0x00000018u, 0x00000017u,
    0x0000000fu, 0x000500c3u, 0x00000009u, 0x00000019u, 0x00000017u,
    0x0000000fu, 0x000500c7u, 0x00000009u, 0x0000001au, 0x00000019u,
    0x0000000fu, 0x0004006fu, 0x00000003u, 0x0000001bu, 0x00000018u,
    0x0004006fu, 0x00000003u, 0x0000001cu, 0x0000001au, 0x00050050u,
    0x00000004u, 0x0000001du, 0x0000001bu, 0x0000001cu, 0x0003003eu,
    0x0000000du, 0x0000001du, 0x00050085u, 0x00000003u, 0x0000001eu,
    0x0000001bu, 0x00000012u, 0x00050083u, 0x00000003u, 0x0000001fu,
    0x0000001eu, 0x00000013u, 0x00050085u, 0x00000003u, 0x00000020u,
    0x0000001cu, 0x00000012u, 0x00050083u, 0x00000003u, 0x00000021u,
    0x00000020u, 0x00000013u, 0x00070050u, 0x00000005u, 0x00000022u,
    0x0000001fu, 0x00000021u, 0x00000014u, 0x00000013u, 0x00050041u,
    0x0000000eu, 0x00000023u, 0x00000008u, 0x00000010u, 0x0003003eu,
    0x00000023u, 0x00000022u, 0x000100fdu, 0x00010038u
};

static const uint32_t war_vk_frag_spv[] = {
    0x07230203u, 0x00010000u, 0x00000000u, 0x00000013u, 0x00000000u,
    0x00020011u, 0x00000001u, 0x0003000eu, 0x00000000u, 0x00000001u,
    0x0007000fu, 0x00000004u, 0x0000000eu, 0x6e69616du, 0x00000000u,
    0x00000007u, 0x00000009u, 0x00030010u, 0x0000000eu, 0x00000007u,
    0x00040047u, 0x00000007u, 0x0000001eu, 0x00000000u, 0x00040047u,
    0x00000009u, 0x0000001eu, 0x00000000u, 0x00040047u, 0x0000000du,
    0x00000022u, 0x00000000u, 0x00040047u, 0x0000000du, 0x00000021u,
    0x00000000u, 0x00020013u, 0x00000001u, 0x00030021u, 0x00000002u,
    0x00000001u, 0x00030016u, 0x00000003u, 0x00000020u, 0x00040017u,
    0x00000004u, 0x00000003u, 0x00000002u, 0x00040017u, 0x00000005u,
    0x00000003u, 0x00000004u, 0x00040020u, 0x00000006u, 0x00000001u,
    0x00000004u, 0x0004003bu, 0x00000006u, 0x00000007u, 0x00000001u,
    0x00040020u, 0x00000008u, 0x00000003u, 0x00000005u, 0x0004003bu,
    0x00000008u, 0x00000009u, 0x00000003u, 0x00090019u, 0x0000000au,
    0x00000003u, 0x00000001u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000001u, 0x00000000u, 0x0003001bu, 0x0000000bu, 0x0000000au,
    0x00040020u, 0x0000000cu, 0x00000000u, 0x0000000bu, 0x0004003bu,
    0x0000000cu, 0x0000000du, 0x00000000u, 0x00050036u, 0x00000001u,
    0x0000000eu, 0x00000000u, 0x00000002u, 0x000200f8u, 0x0000000fu,
    0x0004003du, 0x00000004u, 0x00000010u, 0x00000007u, 0x0004003du,
    0x0000000bu, 0x00000011u, 0x0000000du, 0x00050057u, 0x00000005u,
    0x00000012u, 0x00000011u, 0x00000010u, 0x0003003eu, 0x00000009u,
    0x00000012u, 0x000100fdu, 0x00010038u
};

/* Sharp-bilinear fragment shader with push_constant { vec2 tex_size; vec2 scale; } */
static const uint32_t war_vk_frag_sharp_spv[] = {
    0x07230203u, 0x00010000u, 0x00000000u, 0x00000035u, 0x00000000u,
    0x00020011u, 0x00000001u, 0x0006000bu, 0x00000001u, 0x4c534c47u,
    0x6474732eu, 0x3035342eu, 0x00000000u, 0x0003000eu, 0x00000000u,
    0x00000001u, 0x0007000fu, 0x00000004u, 0x00000002u, 0x6e69616du,
    0x00000000u, 0x0000001bu, 0x0000001cu, 0x00030010u, 0x00000002u,
    0x00000007u, 0x00040047u, 0x0000001bu, 0x0000001eu, 0x00000000u,
    0x00040047u, 0x0000001cu, 0x0000001eu, 0x00000000u, 0x00040047u,
    0x0000001du, 0x00000022u, 0x00000000u, 0x00040047u, 0x0000001du,
    0x00000021u, 0x00000000u, 0x00030047u, 0x0000000bu, 0x00000002u,
    0x00050048u, 0x0000000bu, 0x00000000u, 0x00000023u, 0x00000000u,
    0x00050048u, 0x0000000bu, 0x00000001u, 0x00000023u, 0x00000008u,
    0x00020013u, 0x00000003u, 0x00030021u, 0x00000004u, 0x00000003u,
    0x00030016u, 0x00000005u, 0x00000020u, 0x00040017u, 0x00000006u,
    0x00000005u, 0x00000002u, 0x00040017u, 0x00000007u, 0x00000005u,
    0x00000004u, 0x00040015u, 0x00000008u, 0x00000020u, 0x00000001u,
    0x00090019u, 0x00000009u, 0x00000005u, 0x00000001u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000001u, 0x00000000u, 0x0003001bu,
    0x0000000au, 0x00000009u, 0x0004001eu, 0x0000000bu, 0x00000006u,
    0x00000006u, 0x00040020u, 0x0000000cu, 0x00000001u, 0x00000006u,
    0x00040020u, 0x0000000du, 0x00000003u, 0x00000007u, 0x00040020u,
    0x0000000eu, 0x00000000u, 0x0000000au, 0x00040020u, 0x0000000fu,
    0x00000009u, 0x0000000bu, 0x00040020u, 0x00000010u, 0x00000009u,
    0x00000006u, 0x0004002bu, 0x00000008u, 0x00000011u, 0x00000000u,
    0x0004002bu, 0x00000008u, 0x00000012u, 0x00000001u, 0x0004002bu,
    0x00000005u, 0x00000013u, 0x3f000000u, 0x0004002bu, 0x00000005u,
    0x00000014u, 0x00000000u, 0x0004002bu, 0x00000005u, 0x00000015u,
    0xbf000000u, 0x0004002bu, 0x00000005u, 0x00000016u, 0x3f800000u,
    0x0005002cu, 0x00000006u, 0x00000017u, 0x00000013u, 0x00000013u,
    0x0005002cu, 0x00000006u, 0x00000018u, 0x00000014u, 0x00000014u,
    0x0005002cu, 0x00000006u, 0x00000019u, 0x00000015u, 0x00000015u,
    0x0005002cu, 0x00000006u, 0x0000001au, 0x00000016u, 0x00000016u,
    0x0004003bu, 0x0000000cu, 0x0000001bu, 0x00000001u, 0x0004003bu,
    0x0000000du, 0x0000001cu, 0x00000003u, 0x0004003bu, 0x0000000eu,
    0x0000001du, 0x00000000u, 0x0004003bu, 0x0000000fu, 0x0000001eu,
    0x00000009u, 0x00050036u, 0x00000003u, 0x00000002u, 0x00000000u,
    0x00000004u, 0x000200f8u, 0x0000001fu, 0x0004003du, 0x00000006u,
    0x00000020u, 0x0000001bu, 0x00050041u, 0x00000010u, 0x00000021u,
    0x0000001eu, 0x00000011u, 0x0004003du, 0x00000006u, 0x00000022u,
    0x00000021u, 0x00050041u, 0x00000010u, 0x00000023u, 0x0000001eu,
    0x00000012u, 0x0004003du, 0x00000006u, 0x00000024u, 0x00000023u,
    0x00050085u, 0x00000006u, 0x00000025u, 0x00000020u, 0x00000022u,
    0x0006000cu, 0x00000006u, 0x00000026u, 0x00000001u, 0x00000008u,
    0x00000025u, 0x00050083u, 0x00000006u, 0x00000027u, 0x00000025u,
    0x00000026u, 0x00050085u, 0x00000006u, 0x00000028u, 0x00000027u,
    0x00000024u, 0x00050083u, 0x00000006u, 0x00000029u, 0x00000028u,
    0x00000017u, 0x0008000cu, 0x00000006u, 0x0000002au, 0x00000001u,
    0x0000002bu, 0x00000029u, 0x00000019u, 0x00000018u, 0x00050083u,
    0x00000006u, 0x0000002bu, 0x00000027u, 0x0000001au, 0x00050085u,
    0x00000006u, 0x0000002cu, 0x0000002bu, 0x00000024u, 0x00050081u,
    0x00000006u, 0x0000002du, 0x0000002cu, 0x00000017u, 0x0008000cu,
    0x00000006u, 0x0000002eu, 0x00000001u, 0x0000002bu, 0x0000002du,
    0x00000018u, 0x00000017u, 0x00050081u, 0x00000006u, 0x0000002fu,
    0x00000026u, 0x00000017u, 0x00050081u, 0x00000006u, 0x00000030u,
    0x0000002fu, 0x0000002au, 0x00050081u, 0x00000006u, 0x00000031u,
    0x00000030u, 0x0000002eu, 0x00050088u, 0x00000006u, 0x00000032u,
    0x00000031u, 0x00000022u, 0x0004003du, 0x0000000au, 0x00000033u,
    0x0000001du, 0x00050057u, 0x00000007u, 0x00000034u, 0x00000033u,
    0x00000032u, 0x0003003eu, 0x0000001cu, 0x00000034u, 0x000100fdu,
    0x00010038u
};

typedef struct {
    VkCommandBuffer cmd;
    VkSemaphore img_avail_sem;
    VkFence in_flight_fence;
    VkBuffer staging_buf;
    VkDeviceMemory staging_mem;
    void *staging_mapped;
    VkDeviceSize staging_size;
    VkImage tex_image;
    VkDeviceMemory tex_mem;
    VkImageView tex_view;
    VkDescriptorSet desc_set;
    int tex_w;
    int tex_h;
    int tex_initialized;
} WarVkFrame;

struct WarVulkan {
    SDL_Window *window;
    int library_loaded;
    PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;

    PFN_vkCreateInstance vkCreateInstance;
    PFN_vkDestroyInstance vkDestroyInstance;
    PFN_vkEnumeratePhysicalDevices vkEnumeratePhysicalDevices;
    PFN_vkGetPhysicalDeviceProperties vkGetPhysicalDeviceProperties;
    PFN_vkGetPhysicalDeviceQueueFamilyProperties vkGetPhysicalDeviceQueueFamilyProperties;
    PFN_vkGetPhysicalDeviceMemoryProperties vkGetPhysicalDeviceMemoryProperties;
    PFN_vkCreateDevice vkCreateDevice;
    PFN_vkDestroyDevice vkDestroyDevice;
    PFN_vkGetDeviceQueue vkGetDeviceQueue;
    PFN_vkDeviceWaitIdle vkDeviceWaitIdle;
    PFN_vkDestroySurfaceKHR vkDestroySurfaceKHR;
    PFN_vkGetPhysicalDeviceSurfaceSupportKHR vkGetPhysicalDeviceSurfaceSupportKHR;
    PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR vkGetPhysicalDeviceSurfaceCapabilitiesKHR;
    PFN_vkGetPhysicalDeviceSurfaceFormatsKHR vkGetPhysicalDeviceSurfaceFormatsKHR;
    PFN_vkGetPhysicalDeviceSurfacePresentModesKHR vkGetPhysicalDeviceSurfacePresentModesKHR;
    PFN_vkCreateSwapchainKHR vkCreateSwapchainKHR;
    PFN_vkDestroySwapchainKHR vkDestroySwapchainKHR;
    PFN_vkGetSwapchainImagesKHR vkGetSwapchainImagesKHR;
    PFN_vkAcquireNextImageKHR vkAcquireNextImageKHR;
    PFN_vkQueuePresentKHR vkQueuePresentKHR;
    PFN_vkCreateImageView vkCreateImageView;
    PFN_vkDestroyImageView vkDestroyImageView;
    PFN_vkCreateImage vkCreateImage;
    PFN_vkDestroyImage vkDestroyImage;
    PFN_vkGetImageMemoryRequirements vkGetImageMemoryRequirements;
    PFN_vkBindImageMemory vkBindImageMemory;
    PFN_vkCreateBuffer vkCreateBuffer;
    PFN_vkDestroyBuffer vkDestroyBuffer;
    PFN_vkGetBufferMemoryRequirements vkGetBufferMemoryRequirements;
    PFN_vkBindBufferMemory vkBindBufferMemory;
    PFN_vkAllocateMemory vkAllocateMemory;
    PFN_vkFreeMemory vkFreeMemory;
    PFN_vkMapMemory vkMapMemory;
    PFN_vkUnmapMemory vkUnmapMemory;
    PFN_vkCreateSampler vkCreateSampler;
    PFN_vkDestroySampler vkDestroySampler;
    PFN_vkCreateRenderPass vkCreateRenderPass;
    PFN_vkDestroyRenderPass vkDestroyRenderPass;
    PFN_vkCreateFramebuffer vkCreateFramebuffer;
    PFN_vkDestroyFramebuffer vkDestroyFramebuffer;
    PFN_vkCreateShaderModule vkCreateShaderModule;
    PFN_vkDestroyShaderModule vkDestroyShaderModule;
    PFN_vkCreateDescriptorSetLayout vkCreateDescriptorSetLayout;
    PFN_vkDestroyDescriptorSetLayout vkDestroyDescriptorSetLayout;
    PFN_vkCreatePipelineLayout vkCreatePipelineLayout;
    PFN_vkDestroyPipelineLayout vkDestroyPipelineLayout;
    PFN_vkCreateGraphicsPipelines vkCreateGraphicsPipelines;
    PFN_vkDestroyPipeline vkDestroyPipeline;
    PFN_vkCreateDescriptorPool vkCreateDescriptorPool;
    PFN_vkDestroyDescriptorPool vkDestroyDescriptorPool;
    PFN_vkAllocateDescriptorSets vkAllocateDescriptorSets;
    PFN_vkUpdateDescriptorSets vkUpdateDescriptorSets;
    PFN_vkCreateCommandPool vkCreateCommandPool;
    PFN_vkDestroyCommandPool vkDestroyCommandPool;
    PFN_vkAllocateCommandBuffers vkAllocateCommandBuffers;
    PFN_vkResetCommandBuffer vkResetCommandBuffer;
    PFN_vkBeginCommandBuffer vkBeginCommandBuffer;
    PFN_vkEndCommandBuffer vkEndCommandBuffer;
    PFN_vkCmdBeginRenderPass vkCmdBeginRenderPass;
    PFN_vkCmdEndRenderPass vkCmdEndRenderPass;
    PFN_vkCmdBindPipeline vkCmdBindPipeline;
    PFN_vkCmdBindDescriptorSets vkCmdBindDescriptorSets;
    PFN_vkCmdPushConstants vkCmdPushConstants;
    PFN_vkCmdSetViewport vkCmdSetViewport;
    PFN_vkCmdSetScissor vkCmdSetScissor;
    PFN_vkCmdDraw vkCmdDraw;
    PFN_vkCmdPipelineBarrier vkCmdPipelineBarrier;
    PFN_vkCmdCopyBufferToImage vkCmdCopyBufferToImage;
    PFN_vkCreateSemaphore vkCreateSemaphore;
    PFN_vkDestroySemaphore vkDestroySemaphore;
    PFN_vkCreateFence vkCreateFence;
    PFN_vkDestroyFence vkDestroyFence;
    PFN_vkWaitForFences vkWaitForFences;
    PFN_vkResetFences vkResetFences;
    PFN_vkQueueSubmit vkQueueSubmit;

    VkInstance instance;
    VkSurfaceKHR surface;
    VkPhysicalDevice phys_dev;
    VkPhysicalDeviceProperties dev_props;
    VkPhysicalDeviceMemoryProperties mem_props;
    uint32_t gfx_family;
    uint32_t present_family;
    VkDevice device;
    VkQueue gfx_queue;
    VkQueue present_queue;

    VkSwapchainKHR swapchain;
    VkFormat swap_format;
    VkColorSpaceKHR swap_colorspace;
    VkExtent2D swap_extent;
    uint32_t swap_image_count;
    VkImage swap_images[WAR_VK_MAX_SWAP_IMAGES];
    VkImageView swap_views[WAR_VK_MAX_SWAP_IMAGES];
    VkFramebuffer framebuffers[WAR_VK_MAX_SWAP_IMAGES];
    VkSemaphore render_done_sems[WAR_VK_MAX_SWAP_IMAGES];

    VkRenderPass render_pass;
    VkDescriptorSetLayout desc_layout;
    VkPipelineLayout pipe_layout;
    VkPipeline pipeline;
    VkPipeline pipeline_sharp;
    VkSampler sampler_nearest;
    VkSampler sampler_linear;
    VkSampler sampler;
    VkDescriptorPool desc_pool;
    VkCommandPool cmd_pool;

    WarVkFrame frames[WAR_VK_MAX_FRAMES];
    uint32_t frame_cursor;
    int frame_w;
    int frame_h;
    int scale_mode;
    int need_resize;
};

static int load_inst_fn(WarVulkan *vk, void **fn, const char *name)
{
    *fn = (void *)vk->vkGetInstanceProcAddr(vk->instance, name);
    return *fn != NULL;
}

static int find_mem_type(const WarVulkan *vk, uint32_t type_filter,
                         VkFlags props, uint32_t *out_idx)
{
    uint32_t i;

    for (i = 0; i < vk->mem_props.memoryTypeCount; i++) {
        if ((type_filter & (1u << i)) != 0 &&
            (vk->mem_props.memoryTypes[i].propertyFlags & props) == props) {
            *out_idx = i;
            return 1;
        }
    }
    return 0;
}

static void destroy_frame_texture(WarVulkan *vk, WarVkFrame *f)
{
    if (!vk->device) {
        return;
    }
    if (f->tex_view != WAR_VK_NULL_HANDLE) {
        vk->vkDestroyImageView(vk->device, f->tex_view, NULL);
        f->tex_view = WAR_VK_NULL_HANDLE;
    }
    if (f->tex_image != WAR_VK_NULL_HANDLE) {
        vk->vkDestroyImage(vk->device, f->tex_image, NULL);
        f->tex_image = WAR_VK_NULL_HANDLE;
    }
    if (f->tex_mem != WAR_VK_NULL_HANDLE) {
        vk->vkFreeMemory(vk->device, f->tex_mem, NULL);
        f->tex_mem = WAR_VK_NULL_HANDLE;
    }
    if (f->staging_buf != WAR_VK_NULL_HANDLE) {
        if (f->staging_mapped) {
            vk->vkUnmapMemory(vk->device, f->staging_mem);
            f->staging_mapped = NULL;
        }
        vk->vkDestroyBuffer(vk->device, f->staging_buf, NULL);
        f->staging_buf = WAR_VK_NULL_HANDLE;
    }
    if (f->staging_mem != WAR_VK_NULL_HANDLE) {
        vk->vkFreeMemory(vk->device, f->staging_mem, NULL);
        f->staging_mem = WAR_VK_NULL_HANDLE;
    }
    f->staging_size = 0;
    f->tex_w = 0;
    f->tex_h = 0;
    f->tex_initialized = 0;
}

static int create_frame_texture(WarVulkan *vk, WarVkFrame *f, int w, int h)
{
    VkBufferCreateInfo bci;
    VkMemoryRequirements mem_req;
    VkMemoryAllocateInfo mai;
    VkImageCreateInfo ici;
    VkImageViewCreateInfo ivci;
    VkDescriptorImageInfo dii;
    VkWriteDescriptorSet wds;
    uint32_t mem_idx = 0;
    VkDeviceSize buf_size = (VkDeviceSize)w * (VkDeviceSize)h * 4u;

    destroy_frame_texture(vk, f);
    if (w <= 0 || h <= 0) {
        return 0;
    }

    memset(&bci, 0, sizeof(bci));
    bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bci.size = buf_size;
    bci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vk->vkCreateBuffer(vk->device, &bci, NULL, &f->staging_buf) != VK_SUCCESS) {
        return 0;
    }
    vk->vkGetBufferMemoryRequirements(vk->device, f->staging_buf, &mem_req);
    if (!find_mem_type(vk, mem_req.memoryTypeBits,
                       VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                           VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                       &mem_idx)) {
        destroy_frame_texture(vk, f);
        return 0;
    }
    memset(&mai, 0, sizeof(mai));
    mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize = mem_req.size;
    mai.memoryTypeIndex = mem_idx;
    if (vk->vkAllocateMemory(vk->device, &mai, NULL, &f->staging_mem) != VK_SUCCESS ||
        vk->vkBindBufferMemory(vk->device, f->staging_buf, f->staging_mem, 0) != VK_SUCCESS ||
        vk->vkMapMemory(vk->device, f->staging_mem, 0, buf_size, 0, &f->staging_mapped) != VK_SUCCESS) {
        destroy_frame_texture(vk, f);
        return 0;
    }
    f->staging_size = buf_size;

    memset(&ici, 0, sizeof(ici));
    ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.format = VK_FORMAT_R8G8B8A8_UNORM;
    ici.extent.width = (uint32_t)w;
    ici.extent.height = (uint32_t)h;
    ici.extent.depth = 1u;
    ici.mipLevels = 1u;
    ici.arrayLayers = 1u;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vk->vkCreateImage(vk->device, &ici, NULL, &f->tex_image) != VK_SUCCESS) {
        destroy_frame_texture(vk, f);
        return 0;
    }
    vk->vkGetImageMemoryRequirements(vk->device, f->tex_image, &mem_req);
    if (!find_mem_type(vk, mem_req.memoryTypeBits,
                       VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &mem_idx)) {
        destroy_frame_texture(vk, f);
        return 0;
    }
    memset(&mai, 0, sizeof(mai));
    mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize = mem_req.size;
    mai.memoryTypeIndex = mem_idx;
    if (vk->vkAllocateMemory(vk->device, &mai, NULL, &f->tex_mem) != VK_SUCCESS ||
        vk->vkBindImageMemory(vk->device, f->tex_image, f->tex_mem, 0) != VK_SUCCESS) {
        destroy_frame_texture(vk, f);
        return 0;
    }

    memset(&ivci, 0, sizeof(ivci));
    ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    ivci.image = f->tex_image;
    ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    ivci.format = VK_FORMAT_R8G8B8A8_UNORM;
    ivci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    ivci.subresourceRange.levelCount = 1u;
    ivci.subresourceRange.layerCount = 1u;
    if (vk->vkCreateImageView(vk->device, &ivci, NULL, &f->tex_view) != VK_SUCCESS) {
        destroy_frame_texture(vk, f);
        return 0;
    }

    memset(&dii, 0, sizeof(dii));
    dii.sampler = vk->sampler;
    dii.imageView = f->tex_view;
    dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    memset(&wds, 0, sizeof(wds));
    wds.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    wds.dstSet = f->desc_set;
    wds.dstBinding = 0u;
    wds.descriptorCount = 1u;
    wds.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    wds.pImageInfo = &dii;
    vk->vkUpdateDescriptorSets(vk->device, 1u, &wds, 0u, NULL);

    f->tex_w = w;
    f->tex_h = h;
    f->tex_initialized = 0;
    return 1;
}

static void destroy_swapchain_objects(WarVulkan *vk)
{
    uint32_t i;

    for (i = 0; i < vk->swap_image_count; i++) {
        if (vk->framebuffers[i] != WAR_VK_NULL_HANDLE) {
            vk->vkDestroyFramebuffer(vk->device, vk->framebuffers[i], NULL);
            vk->framebuffers[i] = WAR_VK_NULL_HANDLE;
        }
        if (vk->swap_views[i] != WAR_VK_NULL_HANDLE) {
            vk->vkDestroyImageView(vk->device, vk->swap_views[i], NULL);
            vk->swap_views[i] = WAR_VK_NULL_HANDLE;
        }
        if (vk->render_done_sems[i] != WAR_VK_NULL_HANDLE) {
            vk->vkDestroySemaphore(vk->device, vk->render_done_sems[i], NULL);
            vk->render_done_sems[i] = WAR_VK_NULL_HANDLE;
        }
        vk->swap_images[i] = WAR_VK_NULL_HANDLE;
    }
    vk->swap_image_count = 0;
    if (vk->swapchain != WAR_VK_NULL_HANDLE) {
        vk->vkDestroySwapchainKHR(vk->device, vk->swapchain, NULL);
        vk->swapchain = WAR_VK_NULL_HANDLE;
    }
}

static int create_render_pass_and_pipeline(WarVulkan *vk)
{
    VkAttachmentDescription att;
    VkAttachmentReference ref;
    VkSubpassDescription sub;
    VkSubpassDependency dep;
    VkRenderPassCreateInfo rpci;
    VkShaderModule vert_mod = WAR_VK_NULL_HANDLE;
    VkShaderModule frag_mod = WAR_VK_NULL_HANDLE;
    VkShaderModule frag_sharp_mod = WAR_VK_NULL_HANDLE;
    VkShaderModuleCreateInfo smci;
    VkDescriptorSetLayoutBinding dslb;
    VkDescriptorSetLayoutCreateInfo dslci;
    VkPushConstantRange pcr;
    VkPipelineLayoutCreateInfo plci;
    VkPipelineShaderStageCreateInfo stages[2];
    VkPipelineVertexInputStateCreateInfo vi;
    VkPipelineInputAssemblyStateCreateInfo ia;
    VkPipelineViewportStateCreateInfo vp;
    VkPipelineRasterizationStateCreateInfo rs;
    VkPipelineMultisampleStateCreateInfo ms;
    VkPipelineColorBlendAttachmentState cba;
    VkPipelineColorBlendStateCreateInfo cb;
    uint32_t dyn_states[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo ds;
    VkGraphicsPipelineCreateInfo gpci;

    memset(&att, 0, sizeof(att));
    att.format = vk->swap_format;
    att.samples = VK_SAMPLE_COUNT_1_BIT;
    att.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    att.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    att.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    att.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    att.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    att.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    memset(&ref, 0, sizeof(ref));
    ref.attachment = 0u;
    ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    memset(&sub, 0, sizeof(sub));
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1u;
    sub.pColorAttachments = &ref;

    memset(&dep, 0, sizeof(dep));
    dep.srcSubpass = VK_SUBPASS_EXTERNAL;
    dep.dstSubpass = 0u;
    dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    memset(&rpci, 0, sizeof(rpci));
    rpci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rpci.attachmentCount = 1u;
    rpci.pAttachments = &att;
    rpci.subpassCount = 1u;
    rpci.pSubpasses = &sub;
    rpci.dependencyCount = 1u;
    rpci.pDependencies = &dep;
    if (vk->vkCreateRenderPass(vk->device, &rpci, NULL, &vk->render_pass) != VK_SUCCESS) {
        return 0;
    }

    memset(&dslb, 0, sizeof(dslb));
    dslb.binding = 0u;
    dslb.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    dslb.descriptorCount = 1u;
    dslb.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    memset(&dslci, 0, sizeof(dslci));
    dslci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    dslci.bindingCount = 1u;
    dslci.pBindings = &dslb;
    if (vk->vkCreateDescriptorSetLayout(vk->device, &dslci, NULL, &vk->desc_layout) != VK_SUCCESS) {
        return 0;
    }

    memset(&pcr, 0, sizeof(pcr));
    pcr.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    pcr.offset = 0u;
    pcr.size = 16u;

    memset(&plci, 0, sizeof(plci));
    plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plci.setLayoutCount = 1u;
    plci.pSetLayouts = &vk->desc_layout;
    plci.pushConstantRangeCount = 1u;
    plci.pPushConstantRanges = &pcr;
    if (vk->vkCreatePipelineLayout(vk->device, &plci, NULL, &vk->pipe_layout) != VK_SUCCESS) {
        return 0;
    }

    memset(&smci, 0, sizeof(smci));
    smci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    smci.codeSize = sizeof(war_vk_vert_spv);
    smci.pCode = war_vk_vert_spv;
    if (vk->vkCreateShaderModule(vk->device, &smci, NULL, &vert_mod) != VK_SUCCESS) {
        return 0;
    }
    smci.codeSize = sizeof(war_vk_frag_spv);
    smci.pCode = war_vk_frag_spv;
    if (vk->vkCreateShaderModule(vk->device, &smci, NULL, &frag_mod) != VK_SUCCESS) {
        vk->vkDestroyShaderModule(vk->device, vert_mod, NULL);
        return 0;
    }
    smci.codeSize = sizeof(war_vk_frag_sharp_spv);
    smci.pCode = war_vk_frag_sharp_spv;
    if (vk->vkCreateShaderModule(vk->device, &smci, NULL, &frag_sharp_mod) != VK_SUCCESS) {
        vk->vkDestroyShaderModule(vk->device, frag_mod, NULL);
        vk->vkDestroyShaderModule(vk->device, vert_mod, NULL);
        return 0;
    }

    memset(stages, 0, sizeof(stages));
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert_mod;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag_mod;
    stages[1].pName = "main";

    memset(&vi, 0, sizeof(vi));
    vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    memset(&ia, 0, sizeof(ia));
    ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    memset(&vp, 0, sizeof(vp));
    vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1u;
    vp.scissorCount = 1u;
    memset(&rs, 0, sizeof(rs));
    rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_CLOCKWISE;
    rs.lineWidth = 1.0f;
    memset(&ms, 0, sizeof(ms));
    ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    memset(&cba, 0, sizeof(cba));
    cba.colorWriteMask = VK_COLOR_COMPONENT_ALL;
    memset(&cb, 0, sizeof(cb));
    cb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cb.logicOp = VK_LOGIC_OP_COPY;
    cb.attachmentCount = 1u;
    cb.pAttachments = &cba;
    memset(&ds, 0, sizeof(ds));
    ds.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    ds.dynamicStateCount = 2u;
    ds.pDynamicStates = dyn_states;

    memset(&gpci, 0, sizeof(gpci));
    gpci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    gpci.stageCount = 2u;
    gpci.pStages = stages;
    gpci.pVertexInputState = &vi;
    gpci.pInputAssemblyState = &ia;
    gpci.pViewportState = &vp;
    gpci.pRasterizationState = &rs;
    gpci.pMultisampleState = &ms;
    gpci.pColorBlendState = &cb;
    gpci.pDynamicState = &ds;
    gpci.layout = vk->pipe_layout;
    gpci.renderPass = vk->render_pass;
    gpci.basePipelineIndex = -1;

    if (vk->vkCreateGraphicsPipelines(vk->device, WAR_VK_NULL_HANDLE, 1u,
                                      &gpci, NULL, &vk->pipeline) != VK_SUCCESS) {
        vk->vkDestroyShaderModule(vk->device, frag_sharp_mod, NULL);
        vk->vkDestroyShaderModule(vk->device, frag_mod, NULL);
        vk->vkDestroyShaderModule(vk->device, vert_mod, NULL);
        return 0;
    }
    stages[1].module = frag_sharp_mod;
    if (vk->vkCreateGraphicsPipelines(vk->device, WAR_VK_NULL_HANDLE, 1u,
                                      &gpci, NULL,
                                      &vk->pipeline_sharp) != VK_SUCCESS) {
        vk->vkDestroyPipeline(vk->device, vk->pipeline, NULL);
        vk->pipeline = WAR_VK_NULL_HANDLE;
        vk->vkDestroyShaderModule(vk->device, frag_sharp_mod, NULL);
        vk->vkDestroyShaderModule(vk->device, frag_mod, NULL);
        vk->vkDestroyShaderModule(vk->device, vert_mod, NULL);
        return 0;
    }
    vk->vkDestroyShaderModule(vk->device, frag_sharp_mod, NULL);
    vk->vkDestroyShaderModule(vk->device, frag_mod, NULL);
    vk->vkDestroyShaderModule(vk->device, vert_mod, NULL);
    return 1;
}

static int create_swapchain(WarVulkan *vk)
{
    VkSurfaceCapabilitiesKHR caps;
    VkSurfaceFormatKHR formats[32];
    uint32_t fmt_count = 32;
    VkPresentModeKHR modes[16];
    uint32_t mode_count = 16;
    VkSurfaceFormatKHR chosen_fmt;
    VkPresentModeKHR chosen_mode = VK_PRESENT_MODE_FIFO_KHR;
    VkExtent2D extent;
    uint32_t img_count;
    VkSwapchainCreateInfoKHR sci;
    uint32_t q_indices[2];
    uint32_t i;

    if (vk->vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
            vk->phys_dev, vk->surface, &caps) != VK_SUCCESS) {
        return 0;
    }
    if (caps.currentExtent.width != 0xffffffffu) {
        extent = caps.currentExtent;
    } else {
        int dw = 0;
        int dh = 0;

        SDL_Vulkan_GetDrawableSize(vk->window, &dw, &dh);
        if (dw <= 0 || dh <= 0) {
            return 0;
        }
        extent.width = (uint32_t)dw;
        extent.height = (uint32_t)dh;
        if (extent.width < caps.minImageExtent.width) {
            extent.width = caps.minImageExtent.width;
        } else if (extent.width > caps.maxImageExtent.width) {
            extent.width = caps.maxImageExtent.width;
        }
        if (extent.height < caps.minImageExtent.height) {
            extent.height = caps.minImageExtent.height;
        } else if (extent.height > caps.maxImageExtent.height) {
            extent.height = caps.maxImageExtent.height;
        }
    }
    if (extent.width == 0 || extent.height == 0) {
        return 0;
    }

    if (vk->vkGetPhysicalDeviceSurfaceFormatsKHR(
            vk->phys_dev, vk->surface, &fmt_count, formats) != VK_SUCCESS &&
        fmt_count == 0) {
        return 0;
    }
    if (fmt_count > 32) {
        fmt_count = 32;
    }
    chosen_fmt = formats[0];
    for (i = 0; i < fmt_count; i++) {
        if ((formats[i].format == VK_FORMAT_B8G8R8A8_UNORM ||
             formats[i].format == VK_FORMAT_R8G8B8A8_UNORM) &&
            formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosen_fmt = formats[i];
            break;
        }
    }

    vk->vkGetPhysicalDeviceSurfacePresentModesKHR(
        vk->phys_dev, vk->surface, &mode_count, modes);
    if (mode_count > 16) {
        mode_count = 16;
    }
    for (i = 0; i < mode_count; i++) {
        if (modes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
            chosen_mode = VK_PRESENT_MODE_MAILBOX_KHR;
            break;
        }
    }

    vk->swap_format = chosen_fmt.format;
    vk->swap_colorspace = chosen_fmt.colorSpace;
    vk->swap_extent = extent;

    if (vk->render_pass == WAR_VK_NULL_HANDLE) {
        if (!create_render_pass_and_pipeline(vk)) {
            return 0;
        }
    }

    img_count = caps.minImageCount + 1u;
    if (caps.maxImageCount > 0 && img_count > caps.maxImageCount) {
        img_count = caps.maxImageCount;
    }
    if (img_count > WAR_VK_MAX_SWAP_IMAGES) {
        img_count = WAR_VK_MAX_SWAP_IMAGES;
    }

    memset(&sci, 0, sizeof(sci));
    sci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    sci.surface = vk->surface;
    sci.minImageCount = img_count;
    sci.imageFormat = chosen_fmt.format;
    sci.imageColorSpace = chosen_fmt.colorSpace;
    sci.imageExtent = extent;
    sci.imageArrayLayers = 1u;
    sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (vk->gfx_family != vk->present_family) {
        q_indices[0] = vk->gfx_family;
        q_indices[1] = vk->present_family;
        sci.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        sci.queueFamilyIndexCount = 2u;
        sci.pQueueFamilyIndices = q_indices;
    } else {
        sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }
    sci.preTransform = caps.currentTransform;
    sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sci.presentMode = chosen_mode;
    sci.clipped = VK_TRUE;

    if (vk->vkCreateSwapchainKHR(vk->device, &sci, NULL, &vk->swapchain) != VK_SUCCESS) {
        return 0;
    }
    img_count = WAR_VK_MAX_SWAP_IMAGES;
    if (vk->vkGetSwapchainImagesKHR(vk->device, vk->swapchain, &img_count,
                                    vk->swap_images) != VK_SUCCESS ||
        img_count == 0) {
        destroy_swapchain_objects(vk);
        return 0;
    }
    vk->swap_image_count = img_count;

    for (i = 0; i < vk->swap_image_count; i++) {
        VkImageViewCreateInfo ivci;
        VkFramebufferCreateInfo fbci;
        VkSemaphoreCreateInfo semci;

        memset(&ivci, 0, sizeof(ivci));
        ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        ivci.image = vk->swap_images[i];
        ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        ivci.format = vk->swap_format;
        ivci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        ivci.subresourceRange.levelCount = 1u;
        ivci.subresourceRange.layerCount = 1u;
        if (vk->vkCreateImageView(vk->device, &ivci, NULL, &vk->swap_views[i]) != VK_SUCCESS) {
            destroy_swapchain_objects(vk);
            return 0;
        }

        memset(&fbci, 0, sizeof(fbci));
        fbci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fbci.renderPass = vk->render_pass;
        fbci.attachmentCount = 1u;
        fbci.pAttachments = &vk->swap_views[i];
        fbci.width = vk->swap_extent.width;
        fbci.height = vk->swap_extent.height;
        fbci.layers = 1u;
        if (vk->vkCreateFramebuffer(vk->device, &fbci, NULL, &vk->framebuffers[i]) != VK_SUCCESS) {
            destroy_swapchain_objects(vk);
            return 0;
        }

        memset(&semci, 0, sizeof(semci));
        semci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        if (vk->vkCreateSemaphore(vk->device, &semci, NULL,
                                  &vk->render_done_sems[i]) != VK_SUCCESS) {
            destroy_swapchain_objects(vk);
            return 0;
        }
    }
    vk->need_resize = 0;
    return 1;
}

static int recreate_swapchain(WarVulkan *vk)
{
    int dw = 0;
    int dh = 0;

    SDL_Vulkan_GetDrawableSize(vk->window, &dw, &dh);
    if (dw <= 0 || dh <= 0) {
        vk->need_resize = 1;
        return 0;
    }
    vk->need_resize = 1;
    vk->vkDeviceWaitIdle(vk->device);
    destroy_swapchain_objects(vk);
    return create_swapchain(vk);
}

static int load_vulkan_functions(WarVulkan *vk)
{
    int ok = 1;

    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyInstance, "vkDestroyInstance");
    ok &= load_inst_fn(vk, (void **)&vk->vkEnumeratePhysicalDevices, "vkEnumeratePhysicalDevices");
    ok &= load_inst_fn(vk, (void **)&vk->vkGetPhysicalDeviceProperties, "vkGetPhysicalDeviceProperties");
    ok &= load_inst_fn(vk, (void **)&vk->vkGetPhysicalDeviceQueueFamilyProperties, "vkGetPhysicalDeviceQueueFamilyProperties");
    ok &= load_inst_fn(vk, (void **)&vk->vkGetPhysicalDeviceMemoryProperties, "vkGetPhysicalDeviceMemoryProperties");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateDevice, "vkCreateDevice");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyDevice, "vkDestroyDevice");
    ok &= load_inst_fn(vk, (void **)&vk->vkGetDeviceQueue, "vkGetDeviceQueue");
    ok &= load_inst_fn(vk, (void **)&vk->vkDeviceWaitIdle, "vkDeviceWaitIdle");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroySurfaceKHR, "vkDestroySurfaceKHR");
    ok &= load_inst_fn(vk, (void **)&vk->vkGetPhysicalDeviceSurfaceSupportKHR, "vkGetPhysicalDeviceSurfaceSupportKHR");
    ok &= load_inst_fn(vk, (void **)&vk->vkGetPhysicalDeviceSurfaceCapabilitiesKHR, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
    ok &= load_inst_fn(vk, (void **)&vk->vkGetPhysicalDeviceSurfaceFormatsKHR, "vkGetPhysicalDeviceSurfaceFormatsKHR");
    ok &= load_inst_fn(vk, (void **)&vk->vkGetPhysicalDeviceSurfacePresentModesKHR, "vkGetPhysicalDeviceSurfacePresentModesKHR");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateSwapchainKHR, "vkCreateSwapchainKHR");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroySwapchainKHR, "vkDestroySwapchainKHR");
    ok &= load_inst_fn(vk, (void **)&vk->vkGetSwapchainImagesKHR, "vkGetSwapchainImagesKHR");
    ok &= load_inst_fn(vk, (void **)&vk->vkAcquireNextImageKHR, "vkAcquireNextImageKHR");
    ok &= load_inst_fn(vk, (void **)&vk->vkQueuePresentKHR, "vkQueuePresentKHR");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateImageView, "vkCreateImageView");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyImageView, "vkDestroyImageView");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateImage, "vkCreateImage");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyImage, "vkDestroyImage");
    ok &= load_inst_fn(vk, (void **)&vk->vkGetImageMemoryRequirements, "vkGetImageMemoryRequirements");
    ok &= load_inst_fn(vk, (void **)&vk->vkBindImageMemory, "vkBindImageMemory");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateBuffer, "vkCreateBuffer");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyBuffer, "vkDestroyBuffer");
    ok &= load_inst_fn(vk, (void **)&vk->vkGetBufferMemoryRequirements, "vkGetBufferMemoryRequirements");
    ok &= load_inst_fn(vk, (void **)&vk->vkBindBufferMemory, "vkBindBufferMemory");
    ok &= load_inst_fn(vk, (void **)&vk->vkAllocateMemory, "vkAllocateMemory");
    ok &= load_inst_fn(vk, (void **)&vk->vkFreeMemory, "vkFreeMemory");
    ok &= load_inst_fn(vk, (void **)&vk->vkMapMemory, "vkMapMemory");
    ok &= load_inst_fn(vk, (void **)&vk->vkUnmapMemory, "vkUnmapMemory");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateSampler, "vkCreateSampler");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroySampler, "vkDestroySampler");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateRenderPass, "vkCreateRenderPass");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyRenderPass, "vkDestroyRenderPass");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateFramebuffer, "vkCreateFramebuffer");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyFramebuffer, "vkDestroyFramebuffer");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateShaderModule, "vkCreateShaderModule");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyShaderModule, "vkDestroyShaderModule");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateDescriptorSetLayout, "vkCreateDescriptorSetLayout");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyDescriptorSetLayout, "vkDestroyDescriptorSetLayout");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreatePipelineLayout, "vkCreatePipelineLayout");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyPipelineLayout, "vkDestroyPipelineLayout");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateGraphicsPipelines, "vkCreateGraphicsPipelines");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyPipeline, "vkDestroyPipeline");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateDescriptorPool, "vkCreateDescriptorPool");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyDescriptorPool, "vkDestroyDescriptorPool");
    ok &= load_inst_fn(vk, (void **)&vk->vkAllocateDescriptorSets, "vkAllocateDescriptorSets");
    ok &= load_inst_fn(vk, (void **)&vk->vkUpdateDescriptorSets, "vkUpdateDescriptorSets");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateCommandPool, "vkCreateCommandPool");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyCommandPool, "vkDestroyCommandPool");
    ok &= load_inst_fn(vk, (void **)&vk->vkAllocateCommandBuffers, "vkAllocateCommandBuffers");
    ok &= load_inst_fn(vk, (void **)&vk->vkResetCommandBuffer, "vkResetCommandBuffer");
    ok &= load_inst_fn(vk, (void **)&vk->vkBeginCommandBuffer, "vkBeginCommandBuffer");
    ok &= load_inst_fn(vk, (void **)&vk->vkEndCommandBuffer, "vkEndCommandBuffer");
    ok &= load_inst_fn(vk, (void **)&vk->vkCmdBeginRenderPass, "vkCmdBeginRenderPass");
    ok &= load_inst_fn(vk, (void **)&vk->vkCmdEndRenderPass, "vkCmdEndRenderPass");
    ok &= load_inst_fn(vk, (void **)&vk->vkCmdBindPipeline, "vkCmdBindPipeline");
    ok &= load_inst_fn(vk, (void **)&vk->vkCmdBindDescriptorSets, "vkCmdBindDescriptorSets");
    ok &= load_inst_fn(vk, (void **)&vk->vkCmdPushConstants, "vkCmdPushConstants");
    ok &= load_inst_fn(vk, (void **)&vk->vkCmdSetViewport, "vkCmdSetViewport");
    ok &= load_inst_fn(vk, (void **)&vk->vkCmdSetScissor, "vkCmdSetScissor");
    ok &= load_inst_fn(vk, (void **)&vk->vkCmdDraw, "vkCmdDraw");
    ok &= load_inst_fn(vk, (void **)&vk->vkCmdPipelineBarrier, "vkCmdPipelineBarrier");
    ok &= load_inst_fn(vk, (void **)&vk->vkCmdCopyBufferToImage, "vkCmdCopyBufferToImage");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateSemaphore, "vkCreateSemaphore");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroySemaphore, "vkDestroySemaphore");
    ok &= load_inst_fn(vk, (void **)&vk->vkCreateFence, "vkCreateFence");
    ok &= load_inst_fn(vk, (void **)&vk->vkDestroyFence, "vkDestroyFence");
    ok &= load_inst_fn(vk, (void **)&vk->vkWaitForFences, "vkWaitForFences");
    ok &= load_inst_fn(vk, (void **)&vk->vkResetFences, "vkResetFences");
    ok &= load_inst_fn(vk, (void **)&vk->vkQueueSubmit, "vkQueueSubmit");
    return ok;
}

static int create_sampler(WarVulkan *vk, int linear, VkSampler *out_sampler)
{
    VkSamplerCreateInfo sci;

    memset(&sci, 0, sizeof(sci));
    sci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sci.magFilter = linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    sci.minFilter = linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.anisotropyEnable = VK_FALSE;
    sci.maxAnisotropy = 1.0f;
    sci.compareEnable = VK_FALSE;
    sci.compareOp = VK_COMPARE_OP_ALWAYS;
    sci.minLod = 0.0f;
    sci.maxLod = 0.0f;
    sci.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    sci.unnormalizedCoordinates = VK_FALSE;
    return vk->vkCreateSampler(vk->device, &sci, NULL, out_sampler) ==
           VK_SUCCESS;
}

static int pick_physical_device(WarVulkan *vk)
{
    VkPhysicalDevice devs[16];
    uint32_t dev_count = 16;
    uint32_t best_score = 0;
    uint32_t i;

    if (vk->vkEnumeratePhysicalDevices(vk->instance, &dev_count, devs) != VK_SUCCESS &&
        dev_count == 0) {
        return 0;
    }
    if (dev_count > 16) {
        dev_count = 16;
    }
    for (i = 0; i < dev_count; i++) {
        VkQueueFamilyProperties qprops[32];
        uint32_t qcount = 32;
        uint32_t gfx_idx = ~0u;
        uint32_t pres_idx = ~0u;
        uint32_t fmt_count = 0;
        uint32_t mode_count = 0;
        VkPhysicalDeviceProperties props;
        uint32_t q;
        uint32_t score;

        vk->vkGetPhysicalDeviceProperties(devs[i], &props);
        vk->vkGetPhysicalDeviceQueueFamilyProperties(devs[i], &qcount, qprops);
        if (qcount > 32) {
            qcount = 32;
        }
        for (q = 0; q < qcount; q++) {
            VkBool32 present_ok = VK_FALSE;

            if ((qprops[q].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0 &&
                gfx_idx == ~0u) {
                gfx_idx = q;
            }
            vk->vkGetPhysicalDeviceSurfaceSupportKHR(devs[i], q, vk->surface,
                                                     &present_ok);
            if (present_ok && pres_idx == ~0u) {
                pres_idx = q;
            }
            if ((qprops[q].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0 &&
                present_ok) {
                gfx_idx = q;
                pres_idx = q;
                break;
            }
        }
        if (gfx_idx == ~0u || pres_idx == ~0u) {
            continue;
        }
        vk->vkGetPhysicalDeviceSurfaceFormatsKHR(devs[i], vk->surface,
                                                 &fmt_count, NULL);
        vk->vkGetPhysicalDeviceSurfacePresentModesKHR(devs[i], vk->surface,
                                                      &mode_count, NULL);
        if (fmt_count == 0 || mode_count == 0) {
            continue;
        }
        /* deviceType: 2 = discrete GPU, 1 = integrated GPU */
        score = (props.deviceType == 2u) ? 1000u
                                         : (props.deviceType == 1u ? 500u : 100u);
        if (score > best_score) {
            best_score = score;
            vk->phys_dev = devs[i];
            vk->dev_props = props;
            vk->gfx_family = gfx_idx;
            vk->present_family = pres_idx;
        }
    }
    if (!vk->phys_dev) {
        return 0;
    }
    vk->vkGetPhysicalDeviceMemoryProperties(vk->phys_dev, &vk->mem_props);
    return 1;
}

WarVulkan *war_vulkan_create(SDL_Window *window, int frame_w, int frame_h)
{
    WarVulkan *vk;
    const char *exts[16];
    unsigned int ext_count = 16;
    VkApplicationInfo app;
    VkInstanceCreateInfo ici;
    VkDeviceQueueCreateInfo qcis[2];
    VkDeviceCreateInfo dci;
    const char *dev_exts[1] = {"VK_KHR_swapchain"};
    float qprio = 1.0f;
    uint32_t q_count = 1u;
    VkDescriptorPoolSize dps;
    VkDescriptorPoolCreateInfo dpci;
    VkCommandPoolCreateInfo cpci;
    uint32_t i;

    if (!window || frame_w <= 0 || frame_h <= 0) {
        return NULL;
    }
    vk = (WarVulkan *)calloc(1, sizeof(*vk));
    if (!vk) {
        return NULL;
    }
    vk->window = window;
    vk->frame_w = frame_w;
    vk->frame_h = frame_h;

    if (SDL_Vulkan_LoadLibrary(NULL) != 0) {
        fprintf(stderr, "vulkan: SDL_Vulkan_LoadLibrary failed: %s\n",
                SDL_GetError());
        free(vk);
        return NULL;
    }
    vk->library_loaded = 1;
    vk->vkGetInstanceProcAddr =
        (PFN_vkGetInstanceProcAddr)SDL_Vulkan_GetVkGetInstanceProcAddr();
    if (!vk->vkGetInstanceProcAddr) {
        fprintf(stderr, "vulkan: SDL_Vulkan_GetVkGetInstanceProcAddr failed\n");
        war_vulkan_destroy(vk);
        return NULL;
    }
    vk->vkCreateInstance = (PFN_vkCreateInstance)vk->vkGetInstanceProcAddr(
        NULL, "vkCreateInstance");
    if (!vk->vkCreateInstance) {
        fprintf(stderr, "vulkan: vkCreateInstance unavailable\n");
        war_vulkan_destroy(vk);
        return NULL;
    }
    if (!SDL_Vulkan_GetInstanceExtensions(window, &ext_count, exts) ||
        ext_count == 0) {
        fprintf(stderr, "vulkan: SDL_Vulkan_GetInstanceExtensions failed: %s\n",
                SDL_GetError());
        war_vulkan_destroy(vk);
        return NULL;
    }

    memset(&app, 0, sizeof(app));
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "Warcraft Orc & Humans Forever";
    app.applicationVersion = VK_MAKE_VERSION(0, 3, 3);
    app.pEngineName = "WarcraftForever";
    app.engineVersion = VK_MAKE_VERSION(0, 2, 0);
    app.apiVersion = VK_API_VERSION_1_0;

    memset(&ici, 0, sizeof(ici));
    ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo = &app;
    ici.enabledExtensionCount = ext_count;
    ici.ppEnabledExtensionNames = exts;
    if (vk->vkCreateInstance(&ici, NULL, &vk->instance) != VK_SUCCESS) {
        fprintf(stderr, "vulkan: vkCreateInstance failed\n");
        war_vulkan_destroy(vk);
        return NULL;
    }
    if (!load_vulkan_functions(vk)) {
        fprintf(stderr, "vulkan: failed to load required Vulkan functions\n");
        war_vulkan_destroy(vk);
        return NULL;
    }
    if (!SDL_Vulkan_CreateSurface(window, vk->instance, &vk->surface)) {
        fprintf(stderr, "vulkan: SDL_Vulkan_CreateSurface failed: %s\n",
                SDL_GetError());
        war_vulkan_destroy(vk);
        return NULL;
    }
    if (!pick_physical_device(vk)) {
        fprintf(stderr, "vulkan: no suitable Vulkan GPU found\n");
        war_vulkan_destroy(vk);
        return NULL;
    }

    memset(qcis, 0, sizeof(qcis));
    qcis[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qcis[0].queueFamilyIndex = vk->gfx_family;
    qcis[0].queueCount = 1u;
    qcis[0].pQueuePriorities = &qprio;
    if (vk->present_family != vk->gfx_family) {
        qcis[1].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        qcis[1].queueFamilyIndex = vk->present_family;
        qcis[1].queueCount = 1u;
        qcis[1].pQueuePriorities = &qprio;
        q_count = 2u;
    }

    memset(&dci, 0, sizeof(dci));
    dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dci.queueCreateInfoCount = q_count;
    dci.pQueueCreateInfos = qcis;
    dci.enabledExtensionCount = 1u;
    dci.ppEnabledExtensionNames = dev_exts;
    if (vk->vkCreateDevice(vk->phys_dev, &dci, NULL, &vk->device) != VK_SUCCESS) {
        fprintf(stderr, "vulkan: vkCreateDevice failed\n");
        war_vulkan_destroy(vk);
        return NULL;
    }
    vk->vkGetDeviceQueue(vk->device, vk->gfx_family, 0u, &vk->gfx_queue);
    vk->vkGetDeviceQueue(vk->device, vk->present_family, 0u, &vk->present_queue);

    if (!create_swapchain(vk)) {
        fprintf(stderr, "vulkan: create_swapchain failed\n");
        war_vulkan_destroy(vk);
        return NULL;
    }

    if (!create_sampler(vk, 0, &vk->sampler_nearest) ||
        !create_sampler(vk, 1, &vk->sampler_linear)) {
        war_vulkan_destroy(vk);
        return NULL;
    }
    vk->scale_mode = WAR_VK_SCALE_OFF;
    vk->sampler = vk->sampler_nearest;

    memset(&dps, 0, sizeof(dps));
    dps.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    dps.descriptorCount = WAR_VK_MAX_FRAMES;
    memset(&dpci, 0, sizeof(dpci));
    dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    dpci.maxSets = WAR_VK_MAX_FRAMES;
    dpci.poolSizeCount = 1u;
    dpci.pPoolSizes = &dps;
    if (vk->vkCreateDescriptorPool(vk->device, &dpci, NULL, &vk->desc_pool) != VK_SUCCESS) {
        war_vulkan_destroy(vk);
        return NULL;
    }

    memset(&cpci, 0, sizeof(cpci));
    cpci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cpci.queueFamilyIndex = vk->gfx_family;
    if (vk->vkCreateCommandPool(vk->device, &cpci, NULL, &vk->cmd_pool) != VK_SUCCESS) {
        war_vulkan_destroy(vk);
        return NULL;
    }

    for (i = 0; i < WAR_VK_MAX_FRAMES; i++) {
        VkCommandBufferAllocateInfo cbai;
        VkDescriptorSetAllocateInfo dsai;
        VkSemaphoreCreateInfo semci;
        VkFenceCreateInfo fci;

        memset(&cbai, 0, sizeof(cbai));
        cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        cbai.commandPool = vk->cmd_pool;
        cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cbai.commandBufferCount = 1u;
        if (vk->vkAllocateCommandBuffers(vk->device, &cbai, &vk->frames[i].cmd) != VK_SUCCESS) {
            war_vulkan_destroy(vk);
            return NULL;
        }

        memset(&dsai, 0, sizeof(dsai));
        dsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        dsai.descriptorPool = vk->desc_pool;
        dsai.descriptorSetCount = 1u;
        dsai.pSetLayouts = &vk->desc_layout;
        if (vk->vkAllocateDescriptorSets(vk->device, &dsai, &vk->frames[i].desc_set) != VK_SUCCESS) {
            war_vulkan_destroy(vk);
            return NULL;
        }

        memset(&semci, 0, sizeof(semci));
        semci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        if (vk->vkCreateSemaphore(vk->device, &semci, NULL, &vk->frames[i].img_avail_sem) != VK_SUCCESS) {
            war_vulkan_destroy(vk);
            return NULL;
        }

        memset(&fci, 0, sizeof(fci));
        fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        if (vk->vkCreateFence(vk->device, &fci, NULL, &vk->frames[i].in_flight_fence) != VK_SUCCESS) {
            war_vulkan_destroy(vk);
            return NULL;
        }

        if (!create_frame_texture(vk, &vk->frames[i], frame_w, frame_h)) {
            war_vulkan_destroy(vk);
            return NULL;
        }
    }

    fprintf(stderr, "vulkan: initialized GPU=%s swapchain=%ux%u\n",
            vk->dev_props.deviceName, vk->swap_extent.width,
            vk->swap_extent.height);
    return vk;
}

void war_vulkan_destroy(WarVulkan *vk)
{
    uint32_t i;

    if (!vk) {
        return;
    }
    if (vk->device) {
        vk->vkDeviceWaitIdle(vk->device);
        for (i = 0; i < WAR_VK_MAX_FRAMES; i++) {
            destroy_frame_texture(vk, &vk->frames[i]);
            if (vk->frames[i].in_flight_fence != WAR_VK_NULL_HANDLE) {
                vk->vkDestroyFence(vk->device, vk->frames[i].in_flight_fence, NULL);
            }
            if (vk->frames[i].img_avail_sem != WAR_VK_NULL_HANDLE) {
                vk->vkDestroySemaphore(vk->device, vk->frames[i].img_avail_sem, NULL);
            }
        }
        destroy_swapchain_objects(vk);
        if (vk->cmd_pool != WAR_VK_NULL_HANDLE) {
            vk->vkDestroyCommandPool(vk->device, vk->cmd_pool, NULL);
        }
        if (vk->desc_pool != WAR_VK_NULL_HANDLE) {
            vk->vkDestroyDescriptorPool(vk->device, vk->desc_pool, NULL);
        }
        if (vk->sampler_nearest != WAR_VK_NULL_HANDLE) {
            vk->vkDestroySampler(vk->device, vk->sampler_nearest, NULL);
        }
        if (vk->sampler_linear != WAR_VK_NULL_HANDLE) {
            vk->vkDestroySampler(vk->device, vk->sampler_linear, NULL);
        }
        vk->sampler = WAR_VK_NULL_HANDLE;
        if (vk->pipeline_sharp != WAR_VK_NULL_HANDLE) {
            vk->vkDestroyPipeline(vk->device, vk->pipeline_sharp, NULL);
        }
        if (vk->pipeline != WAR_VK_NULL_HANDLE) {
            vk->vkDestroyPipeline(vk->device, vk->pipeline, NULL);
        }
        if (vk->pipe_layout != WAR_VK_NULL_HANDLE) {
            vk->vkDestroyPipelineLayout(vk->device, vk->pipe_layout, NULL);
        }
        if (vk->desc_layout != WAR_VK_NULL_HANDLE) {
            vk->vkDestroyDescriptorSetLayout(vk->device, vk->desc_layout, NULL);
        }
        if (vk->render_pass != WAR_VK_NULL_HANDLE) {
            vk->vkDestroyRenderPass(vk->device, vk->render_pass, NULL);
        }
        vk->vkDestroyDevice(vk->device, NULL);
    }
    if (vk->instance && vk->surface != WAR_VK_NULL_HANDLE &&
        vk->vkDestroySurfaceKHR) {
        vk->vkDestroySurfaceKHR(vk->instance, vk->surface, NULL);
    }
    if (vk->instance && vk->vkDestroyInstance) {
        vk->vkDestroyInstance(vk->instance, NULL);
    }
    if (vk->library_loaded) {
        SDL_Vulkan_UnloadLibrary();
    }
    free(vk);
}

int war_vulkan_resize_surface(WarVulkan *vk)
{
    if (!vk) {
        return 0;
    }
    vk->need_resize = 1;
    return recreate_swapchain(vk);
}

int war_vulkan_set_frame_size(WarVulkan *vk, int frame_w, int frame_h)
{
    uint32_t i;

    if (!vk || frame_w <= 0 || frame_h <= 0) {
        return 0;
    }
    if (vk->frame_w == frame_w && vk->frame_h == frame_h) {
        return 1;
    }
    vk->vkDeviceWaitIdle(vk->device);
    vk->frame_w = frame_w;
    vk->frame_h = frame_h;
    for (i = 0; i < WAR_VK_MAX_FRAMES; i++) {
        if (!create_frame_texture(vk, &vk->frames[i], frame_w, frame_h)) {
            return 0;
        }
    }
    return 1;
}

int war_vulkan_set_scale_mode(WarVulkan *vk, int scale_mode)
{
    int clamped = scale_mode;
    int want_linear;
    int was_linear;
    uint32_t i;

    if (!vk || !vk->device) {
        return 0;
    }
    if (clamped < WAR_VK_SCALE_OFF || clamped > WAR_VK_SCALE_SHARP) {
        clamped = WAR_VK_SCALE_OFF;
    }
    was_linear = (vk->scale_mode == WAR_VK_SCALE_SHARP);
    want_linear = (clamped == WAR_VK_SCALE_SHARP);
    vk->scale_mode = clamped;
    if (was_linear == want_linear) {
        return 1;
    }
    vk->vkDeviceWaitIdle(vk->device);
    vk->sampler = want_linear ? vk->sampler_linear : vk->sampler_nearest;
    for (i = 0; i < WAR_VK_MAX_FRAMES; i++) {
        VkDescriptorImageInfo dii;
        VkWriteDescriptorSet wds;

        if (vk->frames[i].tex_view == WAR_VK_NULL_HANDLE ||
            vk->frames[i].desc_set == WAR_VK_NULL_HANDLE) {
            continue;
        }
        memset(&dii, 0, sizeof(dii));
        dii.sampler = vk->sampler;
        dii.imageView = vk->frames[i].tex_view;
        dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        memset(&wds, 0, sizeof(wds));
        wds.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        wds.dstSet = vk->frames[i].desc_set;
        wds.dstBinding = 0u;
        wds.descriptorCount = 1u;
        wds.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        wds.pImageInfo = &dii;
        vk->vkUpdateDescriptorSets(vk->device, 1u, &wds, 0u, NULL);
    }
    return 1;
}

int war_vulkan_scale_mode(const WarVulkan *vk)
{
    return vk ? vk->scale_mode : WAR_VK_SCALE_OFF;
}

int war_vulkan_present(WarVulkan *vk, const void *rgba_pixels, int pitch,
                       int frame_w, int frame_h, const SDL_Rect *dest_rect)
{
    WarVkFrame *f;
    uint32_t image_index = 0;
    VkResult res;
    const unsigned char *src;
    unsigned char *dst;
    int row;
    int win_w = 0;
    int win_h = 0;
    int draw_w = 0;
    int draw_h = 0;
    VkCommandBufferBeginInfo cbbi;
    VkImageMemoryBarrier barrier;
    VkBufferImageCopy region;
    VkRenderPassBeginInfo rpbi;
    VkClearValue clear_val;
    VkViewport vp;
    VkRect2D sc;
    VkFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si;
    VkPresentInfoKHR pi;

    if (!vk || !rgba_pixels || frame_w <= 0 || frame_h <= 0 ||
        pitch < frame_w * 4) {
        return 0;
    }
    SDL_Vulkan_GetDrawableSize(vk->window, &draw_w, &draw_h);
    if (draw_w > 0 && draw_h > 0 &&
        ((uint32_t)draw_w != vk->swap_extent.width ||
         (uint32_t)draw_h != vk->swap_extent.height)) {
        vk->need_resize = 1;
    }
    if (vk->need_resize) {
        if (!recreate_swapchain(vk)) {
            return 0;
        }
    }
    if (vk->frame_w != frame_w || vk->frame_h != frame_h) {
        if (!war_vulkan_set_frame_size(vk, frame_w, frame_h)) {
            return 0;
        }
    }

    f = &vk->frames[vk->frame_cursor];
    vk->vkWaitForFences(vk->device, 1u, &f->in_flight_fence, VK_TRUE,
                        UINT64_MAX);

    res = vk->vkAcquireNextImageKHR(vk->device, vk->swapchain, UINT64_MAX,
                                    f->img_avail_sem, WAR_VK_NULL_HANDLE,
                                    &image_index);
    if (res == VK_ERROR_OUT_OF_DATE_KHR) {
        recreate_swapchain(vk);
        return 0;
    }
    if (res != VK_SUCCESS && res != VK_SUBOPTIMAL_KHR) {
        return 0;
    }

    vk->vkResetFences(vk->device, 1u, &f->in_flight_fence);

    src = (const unsigned char *)rgba_pixels;
    dst = (unsigned char *)f->staging_mapped;
    for (row = 0; row < frame_h; row++) {
        memcpy(dst + (size_t)row * (size_t)frame_w * 4u,
               src + (size_t)row * (size_t)pitch, (size_t)frame_w * 4u);
    }

    vk->vkResetCommandBuffer(f->cmd, 0u);
    memset(&cbbi, 0, sizeof(cbbi));
    cbbi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    cbbi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vk->vkBeginCommandBuffer(f->cmd, &cbbi);

    memset(&barrier, 0, sizeof(barrier));
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask = 0u;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.oldLayout = f->tex_initialized
                            ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                            : VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = f->tex_image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1u;
    barrier.subresourceRange.layerCount = 1u;
    vk->vkCmdPipelineBarrier(f->cmd,
                             f->tex_initialized
                                 ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT
                                 : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                             VK_PIPELINE_STAGE_TRANSFER_BIT, 0u, 0u, NULL, 0u,
                             NULL, 1u, &barrier);

    memset(&region, 0, sizeof(region));
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1u;
    region.imageExtent.width = (uint32_t)frame_w;
    region.imageExtent.height = (uint32_t)frame_h;
    region.imageExtent.depth = 1u;
    vk->vkCmdCopyBufferToImage(f->cmd, f->staging_buf, f->tex_image,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                               &region);

    memset(&barrier, 0, sizeof(barrier));
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = f->tex_image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1u;
    barrier.subresourceRange.layerCount = 1u;
    vk->vkCmdPipelineBarrier(f->cmd, VK_PIPELINE_STAGE_TRANSFER_BIT,
                             VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0u, 0u,
                             NULL, 0u, NULL, 1u, &barrier);
    f->tex_initialized = 1;

    memset(&clear_val, 0, sizeof(clear_val));
    clear_val.color.float32[3] = 1.0f;
    memset(&rpbi, 0, sizeof(rpbi));
    rpbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpbi.renderPass = vk->render_pass;
    rpbi.framebuffer = vk->framebuffers[image_index];
    rpbi.renderArea.extent = vk->swap_extent;
    rpbi.clearValueCount = 1u;
    rpbi.pClearValues = &clear_val;
    vk->vkCmdBeginRenderPass(f->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

    vk->vkCmdBindPipeline(
        f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
        vk->scale_mode == WAR_VK_SCALE_SHARP ? vk->pipeline_sharp : vk->pipeline);
    vk->vkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                vk->pipe_layout, 0u, 1u, &f->desc_set, 0u,
                                NULL);

    SDL_GetWindowSize(vk->window, &win_w, &win_h);
    if (vk->scale_mode == WAR_VK_SCALE_INTEGER &&
        vk->swap_extent.width >= (uint32_t)frame_w &&
        vk->swap_extent.height >= (uint32_t)frame_h) {
        int sx_int = (int)vk->swap_extent.width / frame_w;
        int sy_int = (int)vk->swap_extent.height / frame_h;
        int int_scale = sx_int < sy_int ? sx_int : sy_int;
        int vw;
        int vh;

        if (int_scale < 1) {
            int_scale = 1;
        }
        vw = frame_w * int_scale;
        vh = frame_h * int_scale;
        vp.x = (float)(((int)vk->swap_extent.width - vw) / 2);
        vp.y = (float)(((int)vk->swap_extent.height - vh) / 2);
        vp.width = (float)vw;
        vp.height = (float)vh;
    } else if (dest_rect && win_w > 0 && win_h > 0) {
        float sx = (float)vk->swap_extent.width / (float)win_w;
        float sy = (float)vk->swap_extent.height / (float)win_h;
        int vx = (int)((float)dest_rect->x * sx + 0.5f);
        int vy = (int)((float)dest_rect->y * sy + 0.5f);
        int vw = (int)((float)dest_rect->w * sx + 0.5f);
        int vh = (int)((float)dest_rect->h * sy + 0.5f);

        if (vx < 0) {
            vw += vx;
            vx = 0;
        }
        if (vy < 0) {
            vh += vy;
            vy = 0;
        }
        if (vx + vw > (int)vk->swap_extent.width) {
            vw = (int)vk->swap_extent.width - vx;
        }
        if (vy + vh > (int)vk->swap_extent.height) {
            vh = (int)vk->swap_extent.height - vy;
        }
        if (vw < 1) {
            vw = 1;
        }
        if (vh < 1) {
            vh = 1;
        }
        vp.x = (float)vx;
        vp.y = (float)vy;
        vp.width = (float)vw;
        vp.height = (float)vh;
    } else {
        vp.x = 0.0f;
        vp.y = 0.0f;
        vp.width = (float)vk->swap_extent.width;
        vp.height = (float)vk->swap_extent.height;
    }
    if (vk->scale_mode == WAR_VK_SCALE_SHARP) {
        float pc[4];
        float sx = vp.width / (float)frame_w;
        float sy = vp.height / (float)frame_h;

        if (sx < 1.0f) {
            sx = 1.0f;
        } else if (sx > 1.75f) {
            sx = 1.75f;
        }
        if (sy < 1.0f) {
            sy = 1.0f;
        } else if (sy > 1.75f) {
            sy = 1.75f;
        }
        pc[0] = (float)frame_w;
        pc[1] = (float)frame_h;
        pc[2] = sx;
        pc[3] = sy;
        vk->vkCmdPushConstants(f->cmd, vk->pipe_layout,
                               VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u, pc);
    }
    vp.minDepth = 0.0f;
    vp.maxDepth = 1.0f;
    sc.offset.x = 0;
    sc.offset.y = 0;
    sc.extent = vk->swap_extent;
    vk->vkCmdSetViewport(f->cmd, 0u, 1u, &vp);
    vk->vkCmdSetScissor(f->cmd, 0u, 1u, &sc);
    vk->vkCmdDraw(f->cmd, 4u, 1u, 0u, 0u);
    vk->vkCmdEndRenderPass(f->cmd);
    vk->vkEndCommandBuffer(f->cmd);

    memset(&si, 0, sizeof(si));
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.waitSemaphoreCount = 1u;
    si.pWaitSemaphores = &f->img_avail_sem;
    si.pWaitDstStageMask = &wait_stage;
    si.commandBufferCount = 1u;
    si.pCommandBuffers = &f->cmd;
    si.signalSemaphoreCount = 1u;
    si.pSignalSemaphores = &vk->render_done_sems[image_index];
    if (vk->vkQueueSubmit(vk->gfx_queue, 1u, &si, f->in_flight_fence) != VK_SUCCESS) {
        return 0;
    }

    memset(&pi, 0, sizeof(pi));
    pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    pi.waitSemaphoreCount = 1u;
    pi.pWaitSemaphores = &vk->render_done_sems[image_index];
    pi.swapchainCount = 1u;
    pi.pSwapchains = &vk->swapchain;
    pi.pImageIndices = &image_index;
    res = vk->vkQueuePresentKHR(vk->present_queue, &pi);
    if (res == VK_ERROR_OUT_OF_DATE_KHR || res == VK_SUBOPTIMAL_KHR) {
        vk->need_resize = 1;
    }
    vk->frame_cursor = (vk->frame_cursor + 1u) % WAR_VK_MAX_FRAMES;
    return 1;
}

const char *war_vulkan_device_name(const WarVulkan *vk)
{
    return vk ? vk->dev_props.deviceName : "";
}

int war_vulkan_swapchain_width(const WarVulkan *vk)
{
    return vk ? (int)vk->swap_extent.width : 0;
}

int war_vulkan_swapchain_height(const WarVulkan *vk)
{
    return vk ? (int)vk->swap_extent.height : 0;
}
