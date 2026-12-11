#include "XWe/VulkanBackend.h"
#include <vulkan/vulkan.h>

#include <algorithm>
#include <cstring>
#include <new>
#include <vector>

namespace {
struct VulkanDevice {
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphics_queue = VK_NULL_HANDLE;
    uint32_t queue_family = 0;
};

void SetError(char* output, uint32_t capacity, const char* message) {
    if (output == nullptr || capacity == 0) return;
    std::strncpy(output, message, capacity - 1);
    output[capacity - 1] = '\0';
}

void Destroy(VulkanDevice* state) {
    if (!state) return;
    if (state->device != VK_NULL_HANDLE) vkDestroyDevice(state->device, nullptr);
    if (state->instance != VK_NULL_HANDLE) vkDestroyInstance(state->instance, nullptr);
    delete state;
}
}

extern "C" XWE_VK_API XWeVulkanDeviceHandle
XWeVkCreateDevice(const XWeRenderDeviceCreateDesc* create_info, XWeRenderBackendInfo* out_info, char* error_text, uint32_t error_capacity) {
    if (out_info == nullptr || out_info->struct_size < sizeof(XWeRenderBackendInfo)) {
        SetError(error_text, error_capacity, "out_info is null or has an invalid struct_size");
        return nullptr;
    }

    auto* state = new (std::nothrow) VulkanDevice{};
    if (!state) {
        SetError(error_text, error_capacity, "Out of memory");
        return nullptr;
    }

    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = (create_info && create_info->application_name[0]) ? create_info->application_name : "XWe Engine";
    app.applicationVersion = VK_MAKE_VERSION(0, 4, 5);
    app.pEngineName = "XWe";
    app.engineVersion = VK_MAKE_VERSION(0, 4, 5);
    app.apiVersion = VK_API_VERSION_1_1;

    VkInstanceCreateInfo instance_info{};
    instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance_info.pApplicationInfo = &app;
    VkResult result = vkCreateInstance(&instance_info, nullptr, &state->instance);
    if (result != VK_SUCCESS) {
        SetError(error_text, error_capacity, "vkCreateInstance failed");
        Destroy(state);
        return nullptr;
    }

    uint32_t physical_count = 0;
    result = vkEnumeratePhysicalDevices(state->instance, &physical_count, nullptr);
    if (result != VK_SUCCESS || physical_count == 0) {
        SetError(error_text, error_capacity, "No Vulkan physical devices were found");
        Destroy(state);
        return nullptr;
    }
    std::vector<VkPhysicalDevice> physical_devices(physical_count);
    result = vkEnumeratePhysicalDevices(state->instance, &physical_count, physical_devices.data());
    if (result != VK_SUCCESS) {
        SetError(error_text, error_capacity, "vkEnumeratePhysicalDevices failed");
        Destroy(state);
        return nullptr;
    }

    bool found = false;
    const char* preference = (create_info && create_info->adapter_preference[0]) ? create_info->adapter_preference : "default";
    auto preferredType = [&](VkPhysicalDeviceType type) {
        if (std::strcmp(preference,"discrete")==0 || std::strcmp(preference,"high-performance")==0) return type==VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
        if (std::strcmp(preference,"integrated")==0 || std::strcmp(preference,"low-power")==0) return type==VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU;
        if (std::strcmp(preference,"cpu")==0) return type==VK_PHYSICAL_DEVICE_TYPE_CPU;
        return true;
    };
    for (int pass=0; pass<2 && !found; ++pass) for (VkPhysicalDevice candidate : physical_devices) {
        VkPhysicalDeviceProperties candidate_properties{}; vkGetPhysicalDeviceProperties(candidate,&candidate_properties);
        if ((pass==0 && !preferredType(candidate_properties.deviceType)) || (pass==1 && preferredType(candidate_properties.deviceType))) continue;
        uint32_t family_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &family_count, nullptr);
        std::vector<VkQueueFamilyProperties> families(family_count);
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &family_count, families.data());
        for (uint32_t i = 0; i < family_count; ++i) {
            if (families[i].queueCount > 0 && (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
                state->physical = candidate;
                state->queue_family = i;
                found = true;
                break;
            }
        }
        if (found) break;
    }
    if (!found) {
        SetError(error_text, error_capacity, "No Vulkan graphics queue family is available");
        Destroy(state);
        return nullptr;
    }

    const float priority = 1.0f;
    VkDeviceQueueCreateInfo queue_info{};
    queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_info.queueFamilyIndex = state->queue_family;
    queue_info.queueCount = 1;
    queue_info.pQueuePriorities = &priority;

    VkPhysicalDeviceFeatures features{};
    VkDeviceCreateInfo device_info{};
    device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_info.queueCreateInfoCount = 1;
    device_info.pQueueCreateInfos = &queue_info;
    device_info.pEnabledFeatures = &features;
    result = vkCreateDevice(state->physical, &device_info, nullptr, &state->device);
    if (result != VK_SUCCESS) {
        SetError(error_text, error_capacity, "vkCreateDevice failed");
        Destroy(state);
        return nullptr;
    }

    vkGetDeviceQueue(state->device, state->queue_family, 0, &state->graphics_queue);

    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(state->physical, &properties);
    XWeRenderBackendInfo info{};
    info.struct_size = sizeof(info);
    info.backend = XWE_RENDER_BACKEND_VULKAN;
    info.api_major = VK_VERSION_MAJOR(properties.apiVersion);
    info.api_minor = VK_VERSION_MINOR(properties.apiVersion);
    std::strncpy(info.device_name, properties.deviceName, sizeof(info.device_name) - 1);
    *out_info = info;
    if (error_text && error_capacity) error_text[0] = '\0';
    return state;
}

extern "C" XWE_VK_API void XWeVkDestroyDevice(XWeVulkanDeviceHandle device) {
    Destroy(static_cast<VulkanDevice*>(device));
}

extern "C" XWE_VK_API const XWeRenderBackendApi* XWeGetRenderBackendApi(void) {
    static const XWeRenderBackendApi api{
        sizeof(XWeRenderBackendApi),
        XWE_RENDER_BACKEND_VULKAN,
        &XWeVkCreateDevice,
        &XWeVkDestroyDevice
    };
    return &api;
}
