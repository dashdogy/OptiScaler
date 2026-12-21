#pragma once

#include <windows.h>
#include <nvsdk_ngx_defs.h>
#include <vulkan/vulkan_core.h>
#include <iterator>

// Older Vulkan applications require this symbol before they will initialize NGX.
// Never initiate a driver load from discovery. The fallback mirrors this host's
// supersampling requirements and keeps both arrays alive for the caller.
namespace LegacyVulkan
{
using Query = NVSDK_NGX_Result (NVSDK_CONV *)(unsigned int*, const char***, unsigned int*, const char***);

// A startup scan only borrows GetModuleHandle's result. Its original owner
// can unload it later. Only the proxy's own LoadLibrary reference protects
// the native query and the extension strings it returns for the caller.
inline Query OwnedQuery(Query query, HMODULE owner, HMODULE proxy, bool borrowed) noexcept
{
    if (borrowed || !query || !owner || owner == proxy)
        return nullptr;
    MEMORY_BASIC_INFORMATION entry {};
    if (VirtualQuery(reinterpret_cast<const void*>(query), &entry, sizeof(entry)) != sizeof(entry) ||
        entry.AllocationBase != owner || entry.Type != MEM_IMAGE || entry.State != MEM_COMMIT ||
        (entry.Protect != PAGE_EXECUTE_READ && entry.Protect != PAGE_EXECUTE))
        return nullptr;
    return query;
}

inline NVSDK_NGX_Result Requirements(Query native, Query self, bool useExtensions,
                                     unsigned int* instanceCount, const char*** instances,
                                     unsigned int* deviceCount, const char*** devices)
{
    static const char* instanceNames[] = { VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME,
                                           VK_KHR_EXTERNAL_MEMORY_CAPABILITIES_EXTENSION_NAME,
                                           VK_KHR_EXTERNAL_SEMAPHORE_CAPABILITIES_EXTENSION_NAME };
    static const char* deviceNames[] = { VK_NVX_BINARY_IMPORT_EXTENSION_NAME, VK_NVX_IMAGE_VIEW_HANDLE_EXTENSION_NAME,
                                         VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME };

    unsigned int ni = 0, nd = 0;
    const char** pi = nullptr;
    const char** pd = nullptr;
    NVSDK_NGX_Result result = NVSDK_NGX_Result_Success;
    if (native)
    {
        result = native == self ? NVSDK_NGX_Result_FAIL_InvalidParameter : native(&ni, &pi, &nd, &pd);
        if (NVSDK_NGX_SUCCEED(result) && ((ni && !pi) || (nd && !pd)))
            result = NVSDK_NGX_Result_FAIL_InvalidParameter;
        if (NVSDK_NGX_FAILED(result))
            ni = nd = 0;
    }
    else if (useExtensions)
    {
        ni = static_cast<unsigned int>(std::size(instanceNames));
        nd = static_cast<unsigned int>(std::size(deviceNames));
        pi = instanceNames;
        pd = deviceNames;
    }

    if (instanceCount) *instanceCount = ni;
    if (deviceCount) *deviceCount = nd;
    if (instances) *instances = ni ? pi : nullptr;
    if (devices) *devices = nd ? pd : nullptr;
    return result;
}
} // namespace LegacyVulkan
