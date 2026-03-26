#define GLFW_INCLUDE_VULKAN
#include <glfw/glfw3.h>
#include <VkBootstrap.h>
#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>
#include <glm/glm.hpp>
#include <vector>
#include <fstream>
#include <string>

struct Vertex {
    glm::vec4 pos;
    glm::vec4 normal;
    glm::vec4 color;
    glm::vec4 emission;
};

std::vector<Vertex> vertices;
std::vector<uint32_t> indices;

void addQuad(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 col, glm::vec3 em) {
    uint32_t base = vertices.size();
    glm::vec3 n = glm::normalize(glm::cross(p1 - p0, p2 - p0));
    vertices.push_back({ glm::vec4(p0, 1.0f), glm::vec4(n, 0.0f), glm::vec4(col, 0.0f), glm::vec4(em, 0.0f) });
    vertices.push_back({ glm::vec4(p1, 1.0f), glm::vec4(n, 0.0f), glm::vec4(col, 0.0f), glm::vec4(em, 0.0f) });
    vertices.push_back({ glm::vec4(p2, 1.0f), glm::vec4(n, 0.0f), glm::vec4(col, 0.0f), glm::vec4(em, 0.0f) });
    vertices.push_back({ glm::vec4(p3, 1.0f), glm::vec4(n, 0.0f), glm::vec4(col, 0.0f), glm::vec4(em, 0.0f) });
    indices.insert(indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
}

void buildScene() {
    glm::vec3 W = { 0.73f, 0.73f, 0.73f }, R = { 0.65f, 0.05f, 0.05f }, G = { 0.12f, 0.45f, 0.15f };
    glm::vec3 L = { 15.0f, 15.0f, 15.0f }, Z = { 0.0f, 0.0f, 0.0f };
    addQuad({ -1,-1,-1 }, { 1,-1,-1 }, { 1, 1,-1 }, { -1, 1,-1 }, W, Z);
    addQuad({ -1,-1, 1 }, { -1,-1,-1 }, { -1, 1,-1 }, { -1, 1, 1 }, R, Z);
    addQuad({ 1,-1,-1 }, { 1,-1, 1 }, { 1, 1, 1 }, { 1, 1,-1 }, G, Z);
    addQuad({ -1,-1, 1 }, { 1,-1, 1 }, { 1,-1,-1 }, { -1,-1,-1 }, W, Z);
    addQuad({ -1, 1,-1 }, { 1, 1,-1 }, { 1, 1, 1 }, { -1, 1, 1 }, W, Z);
    addQuad({ -0.3f, 0.99f, -0.3f }, { 0.3f, 0.99f, -0.3f }, { 0.3f, 0.99f, 0.3f }, { -0.3f, 0.99f, 0.3f }, Z, L);
    addQuad({ -0.5,-1,-0.5 }, { -0.1,-1,-0.6 }, { -0.1, 0.2,-0.6 }, { -0.5, 0.2,-0.5 }, W, Z);
    addQuad({ -0.1,-1,-0.6 }, { 0.0,-1,-0.2 }, { 0.0, 0.2,-0.2 }, { -0.1, 0.2,-0.6 }, W, Z);
    addQuad({ 0.0,-1,-0.2 }, { -0.4,-1,-0.1 }, { -0.4, 0.2,-0.1 }, { 0.0, 0.2,-0.2 }, W, Z);
    addQuad({ -0.4,-1,-0.1 }, { -0.5,-1,-0.5 }, { -0.5, 0.2,-0.5 }, { -0.4, 0.2,-0.1 }, W, Z);
    addQuad({ -0.5, 0.2,-0.5 }, { -0.1, 0.2,-0.6 }, { 0.0, 0.2,-0.2 }, { -0.4, 0.2,-0.1 }, W, Z);
    addQuad({ 0.1,-1,0.1 }, { 0.5,-1,0.0 }, { 0.5,-0.4,0.0 }, { 0.1,-0.4,0.1 }, W, Z);
    addQuad({ 0.5,-1,0.0 }, { 0.6,-1,0.4 }, { 0.6,-0.4,0.4 }, { 0.5,-0.4,0.0 }, W, Z);
    addQuad({ 0.6,-1,0.4 }, { 0.2,-1,0.5 }, { 0.2,-0.4,0.5 }, { 0.6,-0.4,0.4 }, W, Z);
    addQuad({ 0.2,-1,0.5 }, { 0.1,-1,0.1 }, { 0.1,-0.4,0.1 }, { 0.2,-0.4,0.5 }, W, Z);
    addQuad({ 0.1,-0.4,0.1 }, { 0.5,-0.4,0.0 }, { 0.6,-0.4,0.4 }, { 0.2,-0.4,0.5 }, W, Z);
}

std::vector<char> readFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file: " + filename);
    }
    const auto end = file.tellg();
    if (end <= 0) {
        throw std::runtime_error("Invalid file size: " + filename);
    }
    size_t fileSize = static_cast<size_t>(end);
    std::vector<char> buffer(fileSize);
    file.seekg(0);
    file.read(buffer.data(), fileSize);
    return buffer;
}

struct Buffer {
    VkBuffer buf;
    VmaAllocation alloc;
    uint64_t addr;
    void* mapped;
};

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow(800, 800, "Vulkan Path Tracer", nullptr, nullptr);
    vkb::InstanceBuilder builder;
    auto vkb_inst = builder.require_api_version(1, 3, 0).build().value();
    VkSurfaceKHR surface;
    glfwCreateWindowSurface(vkb_inst.instance, window, nullptr, &surface);

    VkPhysicalDeviceBufferDeviceAddressFeatures bdaF{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES };
    bdaF.bufferDeviceAddress = VK_TRUE;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR asF{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR };
    asF.accelerationStructure = VK_TRUE;
    asF.pNext = &bdaF;
    VkPhysicalDeviceRayQueryFeaturesKHR rqF{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };
    rqF.rayQuery = VK_TRUE;
    rqF.pNext = &asF;

    auto vkb_phys = vkb::PhysicalDeviceSelector{ vkb_inst }.set_surface(surface)
        .add_required_extension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
        .add_required_extension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
        .add_required_extension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
        .add_required_extension_features(rqF).select().value();

    auto vkb_device = vkb::DeviceBuilder{ vkb_phys }.build().value();
    VkDevice device = vkb_device.device;
    VkQueue queue = vkb_device.get_queue(vkb::QueueType::graphics).value();
    uint32_t queueFamily = vkb_device.get_queue_index(vkb::QueueType::graphics).value();

    auto vkb_swapchain = vkb::SwapchainBuilder{ vkb_device }
        .add_image_usage_flags(VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        .build().value();
    auto swapchainImages = vkb_swapchain.get_images().value();

    auto vkGetAccelerationStructureBuildSizesKHR = (PFN_vkGetAccelerationStructureBuildSizesKHR)vkGetDeviceProcAddr(device, "vkGetAccelerationStructureBuildSizesKHR");
    auto vkCreateAccelerationStructureKHR = (PFN_vkCreateAccelerationStructureKHR)vkGetDeviceProcAddr(device, "vkCreateAccelerationStructureKHR");
    auto vkGetAccelerationStructureDeviceAddressKHR = (PFN_vkGetAccelerationStructureDeviceAddressKHR)vkGetDeviceProcAddr(device, "vkGetAccelerationStructureDeviceAddressKHR");
    auto vkCmdBuildAccelerationStructuresKHR = (PFN_vkCmdBuildAccelerationStructuresKHR)vkGetDeviceProcAddr(device, "vkCmdBuildAccelerationStructuresKHR");

    VmaAllocatorCreateInfo allocatorInfo{};
    allocatorInfo.physicalDevice = vkb_phys.physical_device;
    allocatorInfo.device = device;
    allocatorInfo.instance = vkb_inst.instance;
    allocatorInfo.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;
    VmaAllocator allocator;
    vmaCreateAllocator(&allocatorInfo, &allocator);

    auto createBuf = [&](size_t size, VkBufferUsageFlags usage, VmaMemoryUsage memUsage) {
        Buffer b;
        VkBufferCreateInfo info{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        info.size = size; info.usage = usage;
        VmaAllocationCreateInfo aInfo{};
        aInfo.usage = memUsage;
        if (memUsage == VMA_MEMORY_USAGE_CPU_TO_GPU) aInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;
        VmaAllocationInfo vInfo;
        vmaCreateBuffer(allocator, &info, &aInfo, &b.buf, &b.alloc, &vInfo);
        if (usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) {
            VkBufferDeviceAddressInfo addrInfo{ VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO };
            addrInfo.buffer = b.buf;
            b.addr = vkGetBufferDeviceAddress(device, &addrInfo);
        }
        b.mapped = vInfo.pMappedData;
        return b;
        };

    buildScene();
    size_t vSize = vertices.size() * sizeof(Vertex), iSize = indices.size() * sizeof(uint32_t);
    Buffer vBuf = createBuf(vSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU);
    Buffer iBuf = createBuf(iSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU);
    memcpy(vBuf.mapped, vertices.data(), vSize);
    memcpy(iBuf.mapped, indices.data(), iSize);

    VkAccelerationStructureGeometryKHR geom{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
    geom.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
    geom.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
    geom.geometry.triangles.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
    geom.geometry.triangles.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
    geom.geometry.triangles.vertexData.deviceAddress = vBuf.addr;
    geom.geometry.triangles.vertexStride = sizeof(Vertex);
    geom.geometry.triangles.maxVertex = vertices.size() - 1;
    geom.geometry.triangles.indexType = VK_INDEX_TYPE_UINT32;
    geom.geometry.triangles.indexData.deviceAddress = iBuf.addr;

    VkAccelerationStructureBuildGeometryInfoKHR buildInfo{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR };
    buildInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    buildInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    buildInfo.geometryCount = 1;
    buildInfo.pGeometries = &geom;

    uint32_t numTriangles = indices.size() / 3;
    VkAccelerationStructureBuildSizesInfoKHR sizeInfo{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
    vkGetAccelerationStructureBuildSizesKHR(device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &buildInfo, &numTriangles, &sizeInfo);

    Buffer blasBuf = createBuf(sizeInfo.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, VMA_MEMORY_USAGE_GPU_ONLY);
    VkAccelerationStructureCreateInfoKHR createInfo{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR };
    createInfo.buffer = blasBuf.buf;
    createInfo.size = sizeInfo.accelerationStructureSize;
    createInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    VkAccelerationStructureKHR blas;
    vkCreateAccelerationStructureKHR(device, &createInfo, nullptr, &blas);

    Buffer scratchBuf = createBuf(sizeInfo.buildScratchSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, VMA_MEMORY_USAGE_GPU_ONLY);
    buildInfo.dstAccelerationStructure = blas;
    buildInfo.scratchData.deviceAddress = scratchBuf.addr;

    VkAccelerationStructureBuildRangeInfoKHR rangeInfo{ numTriangles, 0, 0, 0 };
    VkAccelerationStructureBuildRangeInfoKHR* pRangeInfo = &rangeInfo;

    VkCommandPoolCreateInfo cpInfo{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    cpInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cpInfo.queueFamilyIndex = queueFamily;
    VkCommandPool cmdPool;
    vkCreateCommandPool(device, &cpInfo, nullptr, &cmdPool);
    VkCommandBufferAllocateInfo cbAllocInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    cbAllocInfo.commandPool = cmdPool;
    cbAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbAllocInfo.commandBufferCount = 1;
    VkCommandBuffer cmd;
    vkAllocateCommandBuffers(device, &cbAllocInfo, &cmd);

    VkCommandBufferBeginInfo cbbi{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    vkBeginCommandBuffer(cmd, &cbbi);
    vkCmdBuildAccelerationStructuresKHR(cmd, 1, &buildInfo, &pRangeInfo);

    VkMemoryBarrier barrier{ VK_STRUCTURE_TYPE_MEMORY_BARRIER };
    barrier.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
    barrier.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, 0, 1, &barrier, 0, nullptr, 0, nullptr);

    VkAccelerationStructureDeviceAddressInfoKHR addrInfo{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR };
    addrInfo.accelerationStructure = blas;
    VkAccelerationStructureInstanceKHR inst{};
    inst.transform = { 1,0,0,0, 0,1,0,0, 0,0,1,0 };
    inst.mask = 0xFF;
    inst.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
    inst.accelerationStructureReference = vkGetAccelerationStructureDeviceAddressKHR(device, &addrInfo);
    Buffer instBuf = createBuf(sizeof(inst), VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU);
    memcpy(instBuf.mapped, &inst, sizeof(inst));

    VkAccelerationStructureGeometryKHR tlasGeom{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
    tlasGeom.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    tlasGeom.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
    tlasGeom.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    tlasGeom.geometry.instances.data.deviceAddress = instBuf.addr;

    VkAccelerationStructureBuildGeometryInfoKHR tlasBuildInfo{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR };
    tlasBuildInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    tlasBuildInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    tlasBuildInfo.geometryCount = 1;
    tlasBuildInfo.pGeometries = &tlasGeom;

    uint32_t tlasCount = 1;
    VkAccelerationStructureBuildSizesInfoKHR tlasSizeInfo{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
    vkGetAccelerationStructureBuildSizesKHR(device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &tlasBuildInfo, &tlasCount, &tlasSizeInfo);

    Buffer tlasBuf = createBuf(tlasSizeInfo.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, VMA_MEMORY_USAGE_GPU_ONLY);
    VkAccelerationStructureCreateInfoKHR tlasCreateInfo{ VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR };
    tlasCreateInfo.buffer = tlasBuf.buf;
    tlasCreateInfo.size = tlasSizeInfo.accelerationStructureSize;
    tlasCreateInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    VkAccelerationStructureKHR tlas;
    vkCreateAccelerationStructureKHR(device, &tlasCreateInfo, nullptr, &tlas);

    Buffer tlasScratch = createBuf(tlasSizeInfo.buildScratchSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, VMA_MEMORY_USAGE_GPU_ONLY);
    tlasBuildInfo.dstAccelerationStructure = tlas;
    tlasBuildInfo.scratchData.deviceAddress = tlasScratch.addr;

    VkAccelerationStructureBuildRangeInfoKHR tlasRangeInfo{ 1, 0, 0, 0 };
    VkAccelerationStructureBuildRangeInfoKHR* pTlasRangeInfo = &tlasRangeInfo;
    vkCmdBuildAccelerationStructuresKHR(cmd, 1, &tlasBuildInfo, &pTlasRangeInfo);

    VkImage accumImg, displayImg;
    VmaAllocation accumAlloc, displayAlloc;
    VkImageView accumView, displayView;
    auto createImg = [&](VkFormat format, VkImageUsageFlags usage, VkImage& img, VmaAllocation& alloc, VkImageView& view) {
        VkImageCreateInfo imgInfo{ VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
        imgInfo.imageType = VK_IMAGE_TYPE_2D;
        imgInfo.format = format;
        imgInfo.extent = { 800, 800, 1 };
        imgInfo.mipLevels = 1;
        imgInfo.arrayLayers = 1;
        imgInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imgInfo.usage = usage;
        VmaAllocationCreateInfo aInfo{};
        aInfo.usage = VMA_MEMORY_USAGE_GPU_ONLY;
        vmaCreateImage(allocator, &imgInfo, &aInfo, &img, &alloc, nullptr);
        VkImageViewCreateInfo vInfo{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
        vInfo.image = img;
        vInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vInfo.format = format;
        vInfo.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        vkCreateImageView(device, &vInfo, nullptr, &view);
        };

    createImg(VK_FORMAT_R32G32B32A32_SFLOAT, VK_IMAGE_USAGE_STORAGE_BIT, accumImg, accumAlloc, accumView);
    createImg(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, displayImg, displayAlloc, displayView);

    VkImageMemoryBarrier imb[2] = {};
    imb[0].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    imb[0].newLayout = VK_IMAGE_LAYOUT_GENERAL;
    imb[0].image = accumImg;
    imb[0].subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    imb[0].dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    imb[1] = imb[0];
    imb[1].image = displayImg;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 2, imb);
    vkEndCommandBuffer(cmd);

    VkSubmitInfo sub{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    sub.commandBufferCount = 1;
    sub.pCommandBuffers = &cmd;
    vkQueueSubmit(queue, 1, &sub, VK_NULL_HANDLE);
    vkQueueWaitIdle(queue);

    VkDescriptorSetLayoutBinding bindings[] = {
        {0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
        {2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
        {3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
        {4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}
    };
    VkDescriptorSetLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    layoutInfo.bindingCount = 5;
    layoutInfo.pBindings = bindings;
    VkDescriptorSetLayout descLayout;
    vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &descLayout);

    VkPushConstantRange pcRange{ VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(int) };
    VkPipelineLayoutCreateInfo plInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    plInfo.setLayoutCount = 1;
    plInfo.pSetLayouts = &descLayout;
    plInfo.pushConstantRangeCount = 1;
    plInfo.pPushConstantRanges = &pcRange;
    VkPipelineLayout pipelineLayout;
    vkCreatePipelineLayout(device, &plInfo, nullptr, &pipelineLayout);

    // 注意斜杠的方向
    // 换成你电脑上真实的绝对路径
    auto code = readFile("C:/Users/ROG/Desktop/VkPathTracer/shaders/pathtracer.spv");
    VkShaderModuleCreateInfo smInfo{ VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
    smInfo.codeSize = code.size();
    smInfo.pCode = (uint32_t*)code.data();
    VkShaderModule sm;
    vkCreateShaderModule(device, &smInfo, nullptr, &sm);

    VkComputePipelineCreateInfo computePipelineInfo{ VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO };
    computePipelineInfo.stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    computePipelineInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    computePipelineInfo.stage.module = sm;
    computePipelineInfo.stage.pName = "main";
    computePipelineInfo.layout = pipelineLayout;
    VkPipeline pipeline;
    vkCreateComputePipelines(device, VK_NULL_HANDLE, 1, &computePipelineInfo, nullptr, &pipeline);

    VkDescriptorPoolSize poolSizes[] = {
        {VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1},
        {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2},
        {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2}
    };
    VkDescriptorPoolCreateInfo descPoolInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    descPoolInfo.maxSets = 1;
    descPoolInfo.poolSizeCount = 3;
    descPoolInfo.pPoolSizes = poolSizes;
    VkDescriptorPool descPool;
    vkCreateDescriptorPool(device, &descPoolInfo, nullptr, &descPool);

    VkDescriptorSetAllocateInfo allocSetInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    allocSetInfo.descriptorPool = descPool;
    allocSetInfo.descriptorSetCount = 1;
    allocSetInfo.pSetLayouts = &descLayout;
    VkDescriptorSet descSet;
    vkAllocateDescriptorSets(device, &allocSetInfo, &descSet);

    VkWriteDescriptorSetAccelerationStructureKHR asWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR };
    asWrite.accelerationStructureCount = 1;
    asWrite.pAccelerationStructures = &tlas;
    VkDescriptorImageInfo accumImgInfo{ VK_NULL_HANDLE, accumView, VK_IMAGE_LAYOUT_GENERAL };
    VkDescriptorImageInfo displayImgInfo{ VK_NULL_HANDLE, displayView, VK_IMAGE_LAYOUT_GENERAL };
    VkDescriptorBufferInfo vBufInfo{ vBuf.buf, 0, VK_WHOLE_SIZE };
    VkDescriptorBufferInfo iBufInfo{ iBuf.buf, 0, VK_WHOLE_SIZE };
    VkWriteDescriptorSet writes[] = {
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, &asWrite, descSet, 0, 0, 1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, nullptr, nullptr, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, descSet, 1, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &accumImgInfo, nullptr, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, descSet, 2, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &displayImgInfo, nullptr, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, descSet, 3, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &vBufInfo, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, descSet, 4, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &iBufInfo, nullptr}
    };
    vkUpdateDescriptorSets(device, 5, writes, 0, nullptr);

    VkSemaphore imgSem, renderSem;
    VkSemaphoreCreateInfo semInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    vkCreateSemaphore(device, &semInfo, nullptr, &imgSem);
    vkCreateSemaphore(device, &semInfo, nullptr, &renderSem);

    int frame = 0;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        uint32_t imageIndex;
        vkAcquireNextImageKHR(device, vkb_swapchain.swapchain, UINT64_MAX, imgSem, VK_NULL_HANDLE, &imageIndex);

        vkResetCommandBuffer(cmd, 0);
        vkBeginCommandBuffer(cmd, &cbbi);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout, 0, 1, &descSet, 0, nullptr);
        vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(int), &frame);
        vkCmdDispatch(cmd, 800 / 16, 800 / 16, 1);

        VkImageMemoryBarrier barriers[2] = {};
        barriers[0].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barriers[0].oldLayout = VK_IMAGE_LAYOUT_GENERAL;
        barriers[0].newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        barriers[0].srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        barriers[0].dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        barriers[0].image = displayImg;
        barriers[0].subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

        barriers[1].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barriers[1].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        barriers[1].newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barriers[1].srcAccessMask = 0;
        barriers[1].dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barriers[1].image = swapchainImages[imageIndex];
        barriers[1].subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 2, barriers);

        VkImageBlit blit{};
        blit.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        blit.srcOffsets[1] = { 800, 800, 1 };
        blit.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        blit.dstOffsets[1] = { 800, 800, 1 };
        vkCmdBlitImage(cmd, displayImg, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, swapchainImages[imageIndex], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_NEAREST);

        barriers[0].oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        barriers[0].newLayout = VK_IMAGE_LAYOUT_GENERAL;
        barriers[0].srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        barriers[0].dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT;

        barriers[1].oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barriers[1].newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        barriers[1].srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barriers[1].dstAccessMask = 0;

        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 2, barriers);

        vkEndCommandBuffer(cmd);

        VkSubmitInfo submit{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
        VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        submit.waitSemaphoreCount = 1;
        submit.pWaitSemaphores = &imgSem;
        submit.pWaitDstStageMask = &waitStage;
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &cmd;
        submit.signalSemaphoreCount = 1;
        submit.pSignalSemaphores = &renderSem;
        vkQueueSubmit(queue, 1, &submit, VK_NULL_HANDLE);

        VkPresentInfoKHR present{ VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
        present.waitSemaphoreCount = 1;
        present.pWaitSemaphores = &renderSem;
        present.swapchainCount = 1;
        present.pSwapchains = &vkb_swapchain.swapchain;
        present.pImageIndices = &imageIndex;
        vkQueuePresentKHR(queue, &present);

        vkQueueWaitIdle(queue);
        frame++;
    }

    vkDeviceWaitIdle(device);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}