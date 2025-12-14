#ifdef USE_VULKAN
#include "vk_raytracer.h"
#include <vulkan/vulkan.h>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <cstdio>

struct PushConsts {
    int   width;
    int   height;
    int   frame_count;
    int   sample_count;
    float cam_origin[4];
    float cam_lookat[4];
    float cam_vfov_deg;
    int   offset_x;
    int   offset_y;
    int   pad; 
};

static void check(VkResult r, const char* what){ if(r!=VK_SUCCESS) throw std::runtime_error(what); }

struct VkCtx {
    VkInstance instance{};
    VkPhysicalDevice phys{};
    VkDevice device{};
    uint32_t queueFam{};
    VkQueue queue{};
    VkCommandPool cpool{};
    VkCommandBuffer cmd{};
    
    // Resources that depend on size/shader
    VkShaderModule shader{};
    VkDescriptorSetLayout dsl{};
    VkPipelineLayout ppl{};
    VkPipeline pipe{};
    VkDescriptorPool dpool{};
    VkDescriptorSet dset{};
    VkBuffer buf{};
    VkDeviceMemory mem{};

    // Accumulation Buffer
    VkBuffer accumBuf{};
    VkDeviceMemory accumMem{};

    // Texture resources
    VkImage texImage{};
    VkDeviceMemory texMem{};
    VkImageView texView{};
    VkSampler texSampler{};

    // Monitor Texture resources
    VkImage monitorTexImage{};
    VkDeviceMemory monitorTexMem{};
    VkImageView monitorTexView{};
    VkSampler monitorTexSampler{};
};

static VkCtx g_ctx;
static int g_width = -1;
static int g_height = -1;

static uint32_t findMemoryType(VkPhysicalDevice phys, uint32_t typeBits, VkMemoryPropertyFlags props){
    VkPhysicalDeviceMemoryProperties mp{}; vkGetPhysicalDeviceMemoryProperties(phys, &mp);
    for(uint32_t i=0;i<mp.memoryTypeCount;++i){
        if ((typeBits & (1u<<i)) && (mp.memoryTypes[i].propertyFlags & props) == props) return i;
    }
    // Fallback: if we asked for CACHED and didn't get it, try without
    if (props & VK_MEMORY_PROPERTY_HOST_CACHED_BIT) {
         return findMemoryType(phys, typeBits, props & ~VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
    }
    throw std::runtime_error("No suitable memory type");
}

static void createTexture(VkCtx& c, const unsigned char* pixels, int w, int h,
                          VkImage& outImage, VkDeviceMemory& outMem, VkImageView& outView, VkSampler& outSampler) {
    if (outImage) return; // Already created
    if (!pixels) return; // No data

    VkDeviceSize imageSize = w * h * 4;

    // Staging buffer
    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    
    VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bci.size = imageSize;
    bci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    check(vkCreateBuffer(c.device, &bci, nullptr, &stagingBuffer), "create staging buffer");

    VkMemoryRequirements memReqs;
    vkGetBufferMemoryRequirements(c.device, stagingBuffer, &memReqs);
    VkMemoryAllocateInfo allocInfo{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocInfo.allocationSize = memReqs.size;
    allocInfo.memoryTypeIndex = findMemoryType(c.phys, memReqs.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    check(vkAllocateMemory(c.device, &allocInfo, nullptr, &stagingBufferMemory), "alloc staging memory");
    vkBindBufferMemory(c.device, stagingBuffer, stagingBufferMemory, 0);

    void* data;
    vkMapMemory(c.device, stagingBufferMemory, 0, imageSize, 0, &data);
    memcpy(data, pixels, (size_t)imageSize);
    vkUnmapMemory(c.device, stagingBufferMemory);

    // Image
    VkImageCreateInfo ici{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.extent.width = w;
    ici.extent.height = h;
    ici.extent.depth = 1;
    ici.mipLevels = 1;
    ici.arrayLayers = 1;
    ici.format = VK_FORMAT_R8G8B8A8_UNORM;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    ici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    check(vkCreateImage(c.device, &ici, nullptr, &outImage), "create image");

    vkGetImageMemoryRequirements(c.device, outImage, &memReqs);
    allocInfo.allocationSize = memReqs.size;
    allocInfo.memoryTypeIndex = findMemoryType(c.phys, memReqs.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    check(vkAllocateMemory(c.device, &allocInfo, nullptr, &outMem), "alloc image memory");
    vkBindImageMemory(c.device, outImage, outMem, 0);

    // Transition and Copy
    VkCommandBufferBeginInfo beginInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(c.cmd, &beginInfo);

    VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = outImage;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

    vkCmdPipelineBarrier(c.cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

    VkBufferImageCopy region{};
    region.bufferOffset = 0;
    region.bufferRowLength = 0;
    region.bufferImageHeight = 0;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = 1;
    region.imageOffset = {0, 0, 0};
    region.imageExtent = {(uint32_t)w, (uint32_t)h, 1};

    vkCmdCopyBufferToImage(c.cmd, stagingBuffer, outImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

    vkCmdPipelineBarrier(c.cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

    vkEndCommandBuffer(c.cmd);

    VkSubmitInfo submitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &c.cmd;
    vkQueueSubmit(c.queue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(c.queue);

    vkDestroyBuffer(c.device, stagingBuffer, nullptr);
    vkFreeMemory(c.device, stagingBufferMemory, nullptr);

    // View
    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.image = outImage;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;
    check(vkCreateImageView(c.device, &viewInfo, nullptr, &outView), "create image view");

    // Sampler
    VkSamplerCreateInfo samplerInfo{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.maxAnisotropy = 1.0f;
    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    check(vkCreateSampler(c.device, &samplerInfo, nullptr, &outSampler), "create sampler");
}

static void init_device(VkCtx& c) {
    if (c.instance) return;
    
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo=&ai;
    check(vkCreateInstance(&ici,nullptr,&c.instance), "vkCreateInstance");
    
    uint32_t n=0; vkEnumeratePhysicalDevices(c.instance,&n,nullptr); 
    std::vector<VkPhysicalDevice> devs(n); vkEnumeratePhysicalDevices(c.instance,&n,devs.data());
    c.phys = devs.at(0);
    
    uint32_t qn=0; vkGetPhysicalDeviceQueueFamilyProperties(c.phys,&qn,nullptr); 
    std::vector<VkQueueFamilyProperties> qfp(qn); vkGetPhysicalDeviceQueueFamilyProperties(c.phys,&qn,qfp.data());
    for(uint32_t i=0;i<qn;++i){ if(qfp[i].queueFlags & VK_QUEUE_COMPUTE_BIT){ c.queueFam=i; break; } }
    
    float prio=1.0f; VkDeviceQueueCreateInfo dq{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; dq.queueFamilyIndex=c.queueFam; dq.queueCount=1; dq.pQueuePriorities=&prio;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.queueCreateInfoCount=1; dci.pQueueCreateInfos=&dq;
    check(vkCreateDevice(c.phys,&dci,nullptr,&c.device), "vkCreateDevice");
    vkGetDeviceQueue(c.device,c.queueFam,0,&c.queue);

    VkCommandPoolCreateInfo cpci2{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; cpci2.queueFamilyIndex=c.queueFam; cpci2.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    check(vkCreateCommandPool(c.device,&cpci2,nullptr,&c.cpool), "vkCreateCommandPool");
    VkCommandBufferAllocateInfo cbai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; cbai.commandPool=c.cpool; cbai.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY; cbai.commandBufferCount=1;
    check(vkAllocateCommandBuffers(c.device,&cbai,&c.cmd), "vkAllocateCommandBuffers");
}

static void cleanup_resources(VkCtx& c) {
    if(c.dpool) vkDestroyDescriptorPool(c.device,c.dpool,nullptr); c.dpool=VK_NULL_HANDLE;
    if(c.pipe) vkDestroyPipeline(c.device,c.pipe,nullptr); c.pipe=VK_NULL_HANDLE;
    if(c.ppl) vkDestroyPipelineLayout(c.device,c.ppl,nullptr); c.ppl=VK_NULL_HANDLE;
    if(c.dsl) vkDestroyDescriptorSetLayout(c.device,c.dsl,nullptr); c.dsl=VK_NULL_HANDLE;
    if(c.shader) vkDestroyShaderModule(c.device,c.shader,nullptr); c.shader=VK_NULL_HANDLE;
    if(c.buf) vkDestroyBuffer(c.device,c.buf,nullptr); c.buf=VK_NULL_HANDLE;
    if(c.mem) vkFreeMemory(c.device,c.mem,nullptr); c.mem=VK_NULL_HANDLE;
    if(c.accumBuf) vkDestroyBuffer(c.device,c.accumBuf,nullptr); c.accumBuf=VK_NULL_HANDLE;
    if(c.accumMem) vkFreeMemory(c.device,c.accumMem,nullptr); c.accumMem=VK_NULL_HANDLE;
    
    // Texture cleanup (only if we want to reload it, but for now we keep it unless full cleanup)
    // Actually, let's keep texture persistent across resize unless explicitly cleared
}

static void cleanup_texture(VkCtx& c) {
    if(c.texSampler) vkDestroySampler(c.device,c.texSampler,nullptr); c.texSampler=VK_NULL_HANDLE;
    if(c.texView) vkDestroyImageView(c.device,c.texView,nullptr); c.texView=VK_NULL_HANDLE;
    if(c.texImage) vkDestroyImage(c.device,c.texImage,nullptr); c.texImage=VK_NULL_HANDLE;
    if(c.texMem) vkFreeMemory(c.device,c.texMem,nullptr); c.texMem=VK_NULL_HANDLE;

    if(c.monitorTexSampler) vkDestroySampler(c.device,c.monitorTexSampler,nullptr); c.monitorTexSampler=VK_NULL_HANDLE;
    if(c.monitorTexView) vkDestroyImageView(c.device,c.monitorTexView,nullptr); c.monitorTexView=VK_NULL_HANDLE;
    if(c.monitorTexImage) vkDestroyImage(c.device,c.monitorTexImage,nullptr); c.monitorTexImage=VK_NULL_HANDLE;
    if(c.monitorTexMem) vkFreeMemory(c.device,c.monitorTexMem,nullptr); c.monitorTexMem=VK_NULL_HANDLE;
}

static void init_resources(VkCtx& c, int byteSize, const uint32_t* spv, size_t spvSize) {
    cleanup_resources(c); // Clear old if any

    // Buffer
    VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bci.size=byteSize; bci.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    check(vkCreateBuffer(c.device,&bci,nullptr,&c.buf), "vkCreateBuffer");
    VkMemoryRequirements mr{}; vkGetBufferMemoryRequirements(c.device,c.buf,&mr);
    VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; mai.allocationSize=mr.size; 
    // Try to get CACHED memory for faster CPU readback
    mai.memoryTypeIndex = findMemoryType(c.phys,mr.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT|VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
    check(vkAllocateMemory(c.device,&mai,nullptr,&c.mem), "vkAllocateMemory");
    check(vkBindBufferMemory(c.device,c.buf,c.mem,0), "vkBindBufferMemory");

    // Accumulation Buffer (Float4 per pixel)
    VkDeviceSize accumSize = byteSize * 4; // float4 = 16 bytes, byteSize is uint = 4 bytes. So 4x size.
    VkBufferCreateInfo bci2{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bci2.size=accumSize; bci2.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    check(vkCreateBuffer(c.device,&bci2,nullptr,&c.accumBuf), "vkCreateBuffer Accum");
    VkMemoryRequirements mr2{}; vkGetBufferMemoryRequirements(c.device,c.accumBuf,&mr2);
    VkMemoryAllocateInfo mai2{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; mai2.allocationSize=mr2.size; mai2.memoryTypeIndex = findMemoryType(c.phys,mr2.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    check(vkAllocateMemory(c.device,&mai2,nullptr,&c.accumMem), "vkAllocateMemory Accum");
    check(vkBindBufferMemory(c.device,c.accumBuf,c.accumMem,0), "vkBindBufferMemory Accum");

    // Descriptor and pipeline
    VkDescriptorSetLayoutBinding bindings[4]{};
    bindings[0].binding=0; bindings[0].descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; bindings[0].descriptorCount=1; bindings[0].stageFlags=VK_SHADER_STAGE_COMPUTE_BIT;
    bindings[1].binding=1; bindings[1].descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; bindings[1].descriptorCount=1; bindings[1].stageFlags=VK_SHADER_STAGE_COMPUTE_BIT;
    bindings[2].binding=2; bindings[2].descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; bindings[2].descriptorCount=1; bindings[2].stageFlags=VK_SHADER_STAGE_COMPUTE_BIT;
    bindings[3].binding=3; bindings[3].descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; bindings[3].descriptorCount=1; bindings[3].stageFlags=VK_SHADER_STAGE_COMPUTE_BIT;

    VkDescriptorSetLayoutCreateInfo dslci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dslci.bindingCount=4; dslci.pBindings=bindings;
    check(vkCreateDescriptorSetLayout(c.device,&dslci,nullptr,&c.dsl), "vkCreateDescriptorSetLayout");
    VkPushConstantRange pcr{}; pcr.stageFlags=VK_SHADER_STAGE_COMPUTE_BIT; pcr.offset=0; pcr.size=(uint32_t)sizeof(PushConsts);
    VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; plci.setLayoutCount=1; plci.pSetLayouts=&c.dsl; plci.pushConstantRangeCount=1; plci.pPushConstantRanges=&pcr;
    check(vkCreatePipelineLayout(c.device,&plci,nullptr,&c.ppl), "vkCreatePipelineLayout");

    VkShaderModuleCreateInfo smci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; smci.codeSize=spvSize; smci.pCode=spv;
    check(vkCreateShaderModule(c.device,&smci,nullptr,&c.shader), "vkCreateShaderModule");
    VkPipelineShaderStageCreateInfo ss{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}; ss.stage=VK_SHADER_STAGE_COMPUTE_BIT; ss.module=c.shader; ss.pName="main";
    VkComputePipelineCreateInfo cpci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; cpci.stage=ss; cpci.layout=c.ppl;
    check(vkCreateComputePipelines(c.device,VK_NULL_HANDLE,1,&cpci,nullptr,&c.pipe), "vkCreateComputePipelines");

    VkDescriptorPoolSize dps[2]{}; 
    dps[0].type=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; dps[0].descriptorCount=2; // OutBuf + AccumBuf
    dps[1].type=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; dps[1].descriptorCount=2; // Skybox + Monitor

    VkDescriptorPoolCreateInfo dpci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dpci.maxSets=1; dpci.poolSizeCount=2; dpci.pPoolSizes=dps;
    check(vkCreateDescriptorPool(c.device,&dpci,nullptr,&c.dpool), "vkCreateDescriptorPool");
    VkDescriptorSetAllocateInfo dsai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; dsai.descriptorPool=c.dpool; dsai.descriptorSetCount=1; dsai.pSetLayouts=&c.dsl;
    check(vkAllocateDescriptorSets(c.device,&dsai,&c.dset), "vkAllocateDescriptorSets");
    
    VkDescriptorBufferInfo dbi{}; dbi.buffer=c.buf; dbi.offset=0; dbi.range=byteSize;
    VkDescriptorImageInfo dii{}; dii.sampler=c.texSampler; dii.imageView=c.texView; dii.imageLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkDescriptorBufferInfo dbiAccum{}; dbiAccum.buffer=c.accumBuf; dbiAccum.offset=0; dbiAccum.range=accumSize;
    VkDescriptorImageInfo diiMonitor{}; diiMonitor.sampler=c.monitorTexSampler; diiMonitor.imageView=c.monitorTexView; diiMonitor.imageLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    VkWriteDescriptorSet wds[4]{};
    wds[0].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wds[0].dstSet=c.dset; wds[0].dstBinding=0; wds[0].descriptorCount=1; wds[0].descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wds[0].pBufferInfo=&dbi;
    wds[1].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wds[1].dstSet=c.dset; wds[1].dstBinding=1; wds[1].descriptorCount=1; wds[1].descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wds[1].pImageInfo=&dii;
    wds[2].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wds[2].dstSet=c.dset; wds[2].dstBinding=2; wds[2].descriptorCount=1; wds[2].descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wds[2].pBufferInfo=&dbiAccum;
    wds[3].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wds[3].dstSet=c.dset; wds[3].dstBinding=3; wds[3].descriptorCount=1; wds[3].descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wds[3].pImageInfo=&diiMonitor;
    
    vkUpdateDescriptorSets(c.device,4,wds,0,nullptr);
}

static std::vector<uint32_t> loadSpv(){
    const char* paths[] = {
        "build/resources/shaders/raytrace.spv",
        "../build/resources/shaders/raytrace.spv",
        "resources/shaders/raytrace.spv"
    };
    FILE* f = nullptr;
    for (auto p : paths) { f = fopen(p, "rb"); if (f) break; }
    if(!f) return {};
    fseek(f,0,SEEK_END); long sz = ftell(f); fseek(f,0,SEEK_SET);
    std::vector<uint32_t> data((size_t)sz/4);
    fread(data.data(),1,(size_t)sz,f); fclose(f);
    return data;
}

bool vk_run_raytrace(int width, int height,
                     const float cam_origin3[3],
                     const float cam_lookat3[3],
                     float cam_vfov_deg,
                     int frame_count,
                     int sample_count,
                     const unsigned char* tex_data, int tex_w, int tex_h,
                     const unsigned char* monitor_tex_data, int monitor_tex_w, int monitor_tex_h,
                     std::vector<uint8_t>& rgba_out){
    const int pixelCount = width*height;
    const int byteSize = pixelCount * 4; 
    
    try {
        init_device(g_ctx);
        createTexture(g_ctx, tex_data, tex_w, tex_h, g_ctx.texImage, g_ctx.texMem, g_ctx.texView, g_ctx.texSampler);
        createTexture(g_ctx, monitor_tex_data, monitor_tex_w, monitor_tex_h, g_ctx.monitorTexImage, g_ctx.monitorTexMem, g_ctx.monitorTexView, g_ctx.monitorTexSampler);
        
        if (width != g_width || height != g_height) {
            std::vector<uint32_t> spv = loadSpv();
            if (spv.empty()) return false;
            init_resources(g_ctx, byteSize, spv.data(), spv.size()*sizeof(uint32_t));
            g_width = width;
            g_height = height;
        }

        // Tiled Dispatch to prevent TDR
        const int TILE_SIZE = 256;
        int tiles_x = (width + TILE_SIZE - 1) / TILE_SIZE;
        int tiles_y = (height + TILE_SIZE - 1) / TILE_SIZE;

        for (int ty = 0; ty < tiles_y; ++ty) {
            for (int tx = 0; tx < tiles_x; ++tx) {
                VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
                check(vkBeginCommandBuffer(g_ctx.cmd,&bi), "vkBeginCommandBuffer");
                vkCmdBindPipeline(g_ctx.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,g_ctx.pipe);
                vkCmdBindDescriptorSets(g_ctx.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,g_ctx.ppl,0,1,&g_ctx.dset,0,nullptr);
                
                PushConsts pc{};
                pc.width = width; pc.height = height;
                pc.frame_count = frame_count;
                pc.sample_count = sample_count;
                pc.cam_origin[0]=cam_origin3[0]; pc.cam_origin[1]=cam_origin3[1]; pc.cam_origin[2]=cam_origin3[2]; pc.cam_origin[3]=0.0f;
                pc.cam_lookat[0]=cam_lookat3[0]; pc.cam_lookat[1]=cam_lookat3[1]; pc.cam_lookat[2]=cam_lookat3[2]; pc.cam_lookat[3]=0.0f;
                pc.cam_vfov_deg = cam_vfov_deg;
                
                int off_x = tx * TILE_SIZE;
                int off_y = ty * TILE_SIZE;
                pc.offset_x = off_x;
                pc.offset_y = off_y;
                
                vkCmdPushConstants(g_ctx.cmd,g_ctx.ppl,VK_SHADER_STAGE_COMPUTE_BIT,0,(uint32_t)sizeof(PushConsts),&pc);
                
                int current_w = std::min(TILE_SIZE, width - off_x);
                int current_h = std::min(TILE_SIZE, height - off_y);
                
                uint32_t gx = (uint32_t)((current_w + 7)/8);
                uint32_t gy = (uint32_t)((current_h + 7)/8);
                vkCmdDispatch(g_ctx.cmd,gx,gy,1);
                check(vkEndCommandBuffer(g_ctx.cmd), "vkEndCommandBuffer");

                VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount=1; si.pCommandBuffers=&g_ctx.cmd;
                check(vkQueueSubmit(g_ctx.queue,1,&si,VK_NULL_HANDLE), "vkQueueSubmit");
                check(vkQueueWaitIdle(g_ctx.queue), "vkQueueWaitIdle");
            }
        }

        // Read back
        void* mapped=nullptr; check(vkMapMemory(g_ctx.device,g_ctx.mem,0,byteSize,0,&mapped), "vkMapMemory");
        rgba_out.resize((size_t)byteSize);
        std::memcpy(rgba_out.data(), mapped, (size_t)byteSize);
        vkUnmapMemory(g_ctx.device,g_ctx.mem);

        return true;
    } catch (const std::exception& e) {
        printf("Vulkan Error: %s\n", e.what());
        return false;
    }
}
#endif
