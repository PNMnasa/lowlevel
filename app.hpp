#pragma once

struct VulkanContext {
    vk::raii::Context context;
    vk::raii::Instance instance;
    vk::raii::SurfaceKHR surface;
    vk::raii::PhysicalDevice physicalDevice;
    uint32_t queueFamilyIndex = 0;
    vk::raii::Device device;
    vk::raii::Queue queue;
};

struct SwapchainResources {
    vk::Extent2D extent{};
    vk::raii::SwapchainKHR swapchain;
    std::vector<vk::Image> images;
    std::vector<vk::raii::ImageView> imageViews;
};

struct FrameSync {
    vk::raii::CommandPool commandPool;
    std::vector<vk::raii::CommandBuffer> commandBuffers;
    vk::raii::Semaphore imageAvailable;
    vk::raii::Semaphore renderFinished;
    vk::raii::Fence inFlightFence;
};