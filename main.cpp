#ifndef VK_USE_PLATFORM_WIN32_KHR
#define VK_USE_PLATFORM_WIN32_KHR
#endif

#include <chrono>
#include <cstdint>
#include <iostream>
#include <windows.h>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_win32.h>
#include <vulkan/vulkan_raii.hpp>
#include <optional>
#include <cmath>
#include <limits>


// function measureOpsPerSecond
#include "tools.hpp"
#include "win32.hpp"

// struct VulkanContext
// struct SwapchainResources
// struct FrameSync
#include "app.hpp"




LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == win32::windowMessage::DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

HWND createWindow(HINSTANCE hInst, uint32_t width, uint32_t height) {
    LPCSTR className = "MainWindowClass";

    WNDCLASSA wc{};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.lpszClassName = className;
    wc.hCursor       = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassA(&wc)) {
        throw std::runtime_error("Không thể đăng ký Win32 Window Class!");
    }

    HWND hwnd = CreateWindowExA(
        0,
        className,
        "Vulkan RAII Window",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        static_cast<int>(width),
        static_cast<int>(height),
        nullptr,
        nullptr,
        hInst,
        nullptr
    );

    if (!hwnd) {
        throw std::runtime_error("Không thể tạo cửa sổ Win32!");
    }

    return hwnd;
}

vk::raii::Instance createInstance(const vk::raii::Context& context) {
    uint32_t supportedApiVersion = context.enumerateInstanceVersion();

    vk::ApplicationInfo appInfo{};
    appInfo.pApplicationName   = "My Vulkan App";
    appInfo.applicationVersion = vk::makeApiVersion(1, 0, 0, 0);
    appInfo.pEngineName        = "No Engine";
    appInfo.engineVersion      = vk::makeApiVersion(1, 0, 0, 0);
    appInfo.apiVersion         = vk::ApiVersion14;

    constexpr std::array<const char*, 2> extensions{
        vk::KHRSurfaceExtensionName,
        vk::KHRWin32SurfaceExtensionName
    };

    vk::InstanceCreateInfo instanceInfo{};
    instanceInfo.pApplicationInfo        = &appInfo;
    instanceInfo.setPEnabledExtensionNames(extensions);

    return vk::raii::Instance(context, instanceInfo);
}

std::pair<vk::raii::PhysicalDevice, uint32_t> pickPhysicalDeviceAndQueue(
    const vk::raii::Instance& instance,
    const vk::raii::SurfaceKHR& surface
) {
    std::vector<vk::raii::PhysicalDevice> physicalDevices = instance.enumeratePhysicalDevices();
    if (physicalDevices.empty()) {
        throw std::runtime_error("Không tìm thấy GPU hỗ trợ Vulkan!");
    }

    for (auto& physDev : physicalDevices) {
        auto families = physDev.getQueueFamilyProperties();
        for (uint32_t i = 0; i < static_cast<uint32_t>(families.size()); ++i) {
            bool supportsGraphics = static_cast<bool>(families[i].queueFlags & vk::QueueFlagBits::eGraphics);
            bool supportsPresent  = physDev.getSurfaceSupportKHR(i, *surface) == VK_TRUE;
            if (supportsGraphics && supportsPresent) {
                return {std::move(physDev), i};
            }
        }
    }

    throw std::runtime_error("Không tìm thấy queue hỗ trợ cả Graphics và Present!");
}

std::pair<vk::raii::Device, vk::raii::Queue> createLogicalDevice(
    const vk::raii::PhysicalDevice& physicalDevice,
    uint32_t queueFamilyIndex
) {
    float queuePriority = 1.0f;
    vk::DeviceQueueCreateInfo queueCreateInfo{};
    queueCreateInfo.queueFamilyIndex = queueFamilyIndex;
    queueCreateInfo.queueCount       = 1;
    queueCreateInfo.pQueuePriorities = &queuePriority;

    constexpr std::array<const char*, 1> deviceExtensions{
        VK_KHR_SWAPCHAIN_EXTENSION_NAME
    };

    vk::PhysicalDeviceFeatures deviceFeatures{};

    vk::PhysicalDeviceDynamicRenderingFeatures dynamicRenderingFeature{};
    dynamicRenderingFeature.dynamicRendering = vk::True;

    vk::DeviceCreateInfo deviceCreateInfo{};
    deviceCreateInfo.pNext                   = &dynamicRenderingFeature;
    deviceCreateInfo.queueCreateInfoCount    = 1;
    deviceCreateInfo.pQueueCreateInfos       = &queueCreateInfo;
    deviceCreateInfo.enabledExtensionCount   = 1;
    deviceCreateInfo.setPEnabledExtensionNames(deviceExtensions);
    deviceCreateInfo.pEnabledFeatures        = &deviceFeatures;

    vk::raii::Device device(physicalDevice, deviceCreateInfo);
    vk::raii::Queue queue(device, queueFamilyIndex, 0);
    return {std::move(device), std::move(queue)};
}

SwapchainResources createSwapchainAndViews(
    const vk::raii::PhysicalDevice& physicalDevice,
    const vk::raii::Device& device,
    const vk::raii::SurfaceKHR& surface,
    uint32_t fallbackWidth,
    uint32_t fallbackHeight
) {
    vk::SurfaceCapabilitiesKHR caps = physicalDevice.getSurfaceCapabilitiesKHR(*surface);
    std::vector<vk::SurfaceFormatKHR> formats = physicalDevice.getSurfaceFormatsKHR(*surface);
    std::vector<vk::PresentModeKHR> presentModes = physicalDevice.getSurfacePresentModesKHR(*surface);

    vk::SurfaceFormatKHR chosenFormat = formats.front();
    for (const auto& fmt : formats) {
        if (fmt.format == vk::Format::eB8G8R8A8Srgb && fmt.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear) {
            chosenFormat = fmt;
            break;
        }
    }

    vk::PresentModeKHR chosenPresentMode = vk::PresentModeKHR::eFifo;
    for (const auto& mode : presentModes) {
        if (mode == vk::PresentModeKHR::eMailbox) {
            chosenPresentMode = mode;
            break;
        }
    }

    vk::Extent2D extent = caps.currentExtent;
    if (extent.width == UINT32_MAX) {
        extent.width  = std::clamp(fallbackWidth, caps.minImageExtent.width, caps.maxImageExtent.width);
        extent.height = std::clamp(fallbackHeight, caps.minImageExtent.height, caps.maxImageExtent.height);
    }

    uint32_t imageCount = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount) {
        imageCount = caps.maxImageCount;
    }

    vk::SwapchainCreateInfoKHR swapchainInfo{};
    swapchainInfo.surface          = *surface;
    swapchainInfo.minImageCount    = imageCount;
    swapchainInfo.imageFormat      = chosenFormat.format;
    swapchainInfo.imageColorSpace  = chosenFormat.colorSpace;
    swapchainInfo.imageExtent      = extent;
    swapchainInfo.imageArrayLayers = 1;
    swapchainInfo.imageUsage       = vk::ImageUsageFlagBits::eColorAttachment;
    swapchainInfo.imageSharingMode = vk::SharingMode::eExclusive;
    swapchainInfo.preTransform     = caps.currentTransform;
    swapchainInfo.compositeAlpha   = vk::CompositeAlphaFlagBitsKHR::eOpaque;
    swapchainInfo.presentMode      = chosenPresentMode;
    swapchainInfo.clipped          = vk::True;

    vk::raii::SwapchainKHR swapchain(device, swapchainInfo);
    std::vector<vk::Image> images = swapchain.getImages();

    std::vector<vk::raii::ImageView> imageViews;
    imageViews.reserve(images.size());
    for (vk::Image img : images) {
        vk::ImageViewCreateInfo viewInfo{};
        viewInfo.image                           = img;
        viewInfo.viewType                        = vk::ImageViewType::e2D;
        viewInfo.format                          = chosenFormat.format;
        viewInfo.subresourceRange.aspectMask     = vk::ImageAspectFlagBits::eColor;
        viewInfo.subresourceRange.baseMipLevel   = 0;
        viewInfo.subresourceRange.levelCount     = 1;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount     = 1;
        imageViews.emplace_back(device, viewInfo);
    }

    return SwapchainResources{extent, std::move(swapchain), std::move(images), std::move(imageViews)};
}

FrameSync createFrameSync(const vk::raii::Device& device, uint32_t queueFamilyIndex) {
    vk::CommandPoolCreateInfo poolInfo{};
    poolInfo.flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
    poolInfo.queueFamilyIndex = queueFamilyIndex;
    vk::raii::CommandPool commandPool(device, poolInfo);

    vk::CommandBufferAllocateInfo allocInfo{};
    allocInfo.commandPool        = *commandPool;
    allocInfo.level              = vk::CommandBufferLevel::ePrimary;
    allocInfo.commandBufferCount = 1;
    std::vector<vk::raii::CommandBuffer> commandBuffers = device.allocateCommandBuffers(allocInfo);

    vk::raii::Semaphore imageAvailable(device, vk::SemaphoreCreateInfo{});
    vk::raii::Semaphore renderFinished(device, vk::SemaphoreCreateInfo{});

    vk::FenceCreateInfo fenceInfo{};
    fenceInfo.flags = vk::FenceCreateFlagBits::eSignaled;
    vk::raii::Fence inFlightFence(device, fenceInfo);

    return FrameSync{
        std::move(commandPool),
        std::move(commandBuffers),
        std::move(imageAvailable),
        std::move(renderFinished),
        std::move(inFlightFence)
    };
}

void renderFrame(
    const vk::raii::Device& device,
    const vk::raii::Queue& queue,
    SwapchainResources& sc,
    FrameSync& sync,
    float elapsedSeconds
) {
    device.waitForFences({*sync.inFlightFence}, vk::True, UINT64_MAX);
    device.resetFences({*sync.inFlightFence});

    auto [acqResult, imageIndex] = sc.swapchain.acquireNextImage(UINT64_MAX, *sync.imageAvailable, nullptr);
    if (acqResult == vk::Result::eErrorOutOfDateKHR) {
        return;
    }

    vk::raii::CommandBuffer& cmd = sync.commandBuffers.front();
    cmd.reset();
    cmd.begin(vk::CommandBufferBeginInfo{});

    vk::ImageMemoryBarrier2 toAttachment{};
    toAttachment.srcStageMask     = vk::PipelineStageFlagBits2::eColorAttachmentOutput;
    toAttachment.srcAccessMask    = vk::AccessFlagBits2::eNone;
    toAttachment.dstStageMask     = vk::PipelineStageFlagBits2::eColorAttachmentOutput;
    toAttachment.dstAccessMask    = vk::AccessFlagBits2::eColorAttachmentWrite;
    toAttachment.oldLayout        = vk::ImageLayout::eUndefined;
    toAttachment.newLayout        = vk::ImageLayout::eColorAttachmentOptimal;
    toAttachment.image            = sc.images[imageIndex];
    toAttachment.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};

    vk::DependencyInfo depToAttachment{};
    depToAttachment.imageMemoryBarrierCount = 1;
    depToAttachment.pImageMemoryBarriers    = &toAttachment;
    cmd.pipelineBarrier2(depToAttachment);

    vk::ClearColorValue clearColor{
        std::array<float, 4>{0.5f + 0.5f * std::sin(elapsedSeconds), 0.25f, 0.45f, 1.0f}
    };

    vk::RenderingAttachmentInfo colorAttachment{};
    colorAttachment.imageView   = *sc.imageViews[imageIndex];
    colorAttachment.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
    colorAttachment.loadOp      = vk::AttachmentLoadOp::eClear;
    colorAttachment.storeOp     = vk::AttachmentStoreOp::eStore;
    colorAttachment.clearValue  = clearColor;

    vk::RenderingInfo renderingInfo{};
    renderingInfo.renderArea           = vk::Rect2D{{0, 0}, sc.extent};
    renderingInfo.layerCount           = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments    = &colorAttachment;

    cmd.beginRendering(renderingInfo);
    cmd.endRendering();

    vk::ImageMemoryBarrier2 toPresent{};
    toPresent.srcStageMask     = vk::PipelineStageFlagBits2::eColorAttachmentOutput;
    toPresent.srcAccessMask    = vk::AccessFlagBits2::eColorAttachmentWrite;
    toPresent.dstStageMask     = vk::PipelineStageFlagBits2::eNone;
    toPresent.dstAccessMask    = vk::AccessFlagBits2::eNone;
    toPresent.oldLayout        = vk::ImageLayout::eColorAttachmentOptimal;
    toPresent.newLayout        = vk::ImageLayout::ePresentSrcKHR;
    toPresent.image            = sc.images[imageIndex];
    toPresent.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};

    vk::DependencyInfo depToPresent{};
    depToPresent.imageMemoryBarrierCount = 1;
    depToPresent.pImageMemoryBarriers    = &toPresent;
    cmd.pipelineBarrier2(depToPresent);

    cmd.end();

    vk::PipelineStageFlags waitStage = vk::PipelineStageFlagBits::eColorAttachmentOutput;
    vk::SubmitInfo submitInfo{};
    submitInfo.waitSemaphoreCount   = 1;
    submitInfo.pWaitSemaphores      = &(*sync.imageAvailable);
    submitInfo.pWaitDstStageMask    = &waitStage;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers      = &(*cmd);
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores    = &(*sync.renderFinished);

    queue.submit({submitInfo}, *sync.inFlightFence);

    vk::PresentInfoKHR presentInfo{};
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores    = &(*sync.renderFinished);
    presentInfo.swapchainCount     = 1;
    presentInfo.pSwapchains        = &(*sc.swapchain);
    presentInfo.pImageIndices      = &imageIndex;

    queue.presentKHR(presentInfo);
}

void runApp() {
    HINSTANCE hInst = GetModuleHandleA(nullptr);
    constexpr uint32_t width = 640;
    constexpr uint32_t height = 360;

    HWND hwnd = createWindow(hInst, width, height);

    vk::raii::Context context;
    vk::raii::Instance instance = createInstance(context);

    vk::Win32SurfaceCreateInfoKHR surfaceInfo{};
    surfaceInfo.hinstance = hInst;
    surfaceInfo.hwnd      = hwnd;
    vk::raii::SurfaceKHR surface(instance, surfaceInfo);

    auto [physicalDevice, queueFamilyIndex] = pickPhysicalDeviceAndQueue(instance, surface);
    auto [device, queue] = createLogicalDevice(physicalDevice, queueFamilyIndex);

    SwapchainResources swapchainRes = createSwapchainAndViews(physicalDevice, device, surface, width, height);
    FrameSync frameSync = createFrameSync(device, queueFamilyIndex);

    bool running = true;
    const auto t0 = std::chrono::steady_clock::now();

    while (running) {
        MSG msg{};
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (!running) {
            break;
        }

        RECT rect{};
        GetClientRect(hwnd, &rect);
        const LONG winW = rect.right - rect.left;
        const LONG winH = rect.bottom - rect.top;
        if (winW <= 0 || winH <= 0) {
            Sleep(10);
            continue;
        }

        float sec = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count();
        renderFrame(device, queue, swapchainRes, frameSync, sec);
    }

    device.waitIdle();
}

int main() {
    try {
        runApp();
        return EXIT_SUCCESS;
    } catch (const vk::SystemError& err) {
        std::cerr << "Vulkan error: " << err.what() << std::endl;
    } catch (const std::exception& err) {
        std::cerr << "Error: " << err.what() << std::endl;
    } catch (...) {
        std::cerr << "Unknown error" << std::endl;
    }
    return EXIT_FAILURE;
}