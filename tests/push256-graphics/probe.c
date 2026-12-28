/* IvyVK 003: headless push constant correctness probe (not CTS). */
#include <vulkan/vulkan.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ST(s) .sType=VK_STRUCTURE_TYPE_##s
#define CHECK(expr) do { VkResult r_=(expr); if(r_!=VK_SUCCESS){fprintf(stderr,"ERROR %s: %d\n",#expr,r_);exit(2);} } while(0)

static uint32_t memtype(VkPhysicalDevice gpu,uint32_t bits) {
    VkPhysicalDeviceMemoryProperties p; vkGetPhysicalDeviceMemoryProperties(gpu,&p);
    const VkMemoryPropertyFlags flags=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    for(uint32_t i=0;i<p.memoryTypeCount;i++) if((bits&(1u<<i))&&(p.memoryTypes[i].propertyFlags&flags)==flags) return i;
    fprintf(stderr,"No host-visible coherent memory type\n");exit(2);
}
static int is_ivb_pci(uint32_t vendor,uint32_t device) { return vendor==0x8086 && (device==0x0152||device==0x0156||device==0x015a||device==0x0162||device==0x0166||device==0x016a); }
static int parse_u32(const char *s,unsigned *out) { if(!s||!*s||*s=='-')return 0; char *e=NULL; unsigned long v=strtoul(s,&e,10); if(!e||*e!='\0'||v>0xfffffffful)return 0; *out=(unsigned)v; return 1; }
static uint32_t value(unsigned word) { return 0x13579bdfu ^ (0x9e3779b9u * (word+1u)); }

static VkShaderModule shader(VkDevice dev,const char *path) {
    FILE *f=fopen(path,"rb");if(!f){perror(path);exit(2);}
    if(fseek(f,0,SEEK_END))exit(2);
    long n=ftell(f);
    if(n<=0||n%4||fseek(f,0,SEEK_SET))exit(2);
    uint32_t *p=malloc((size_t)n);
    if(!p||fread(p,1,(size_t)n,f)!=(size_t)n)exit(2);
    fclose(f);
    VkShaderModuleCreateInfo ci={ST(SHADER_MODULE_CREATE_INFO),.codeSize=(size_t)n,.pCode=p};
    VkShaderModule m;CHECK(vkCreateShaderModule(dev,&ci,NULL,&m));free(p);return m;
}
int main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    const int library = argc == 7 && !strcmp(argv[6], "--empty-library");
    if(argc!=6 && !library){fprintf(stderr,"Usage: %s vs|fs offset size vertex.spv fragment.spv [--empty-library]\n",argv[0]);return 2;}
    int vs=!strcmp(argv[1],"vs");
    if(!vs&&strcmp(argv[1],"fs"))return 2;
    unsigned offset=0,size=0; if(!parse_u32(argv[2],&offset)||!parse_u32(argv[3],&size))return 2;
    if(!((offset==0&&(size==128||size==256))||(offset==128&&size==128)))return 2;
    VkShaderStageFlags stage=vs?VK_SHADER_STAGE_VERTEX_BIT:VK_SHADER_STAGE_FRAGMENT_BIT;
    const unsigned width=size/16,height=2,words=size/4;
    VkApplicationInfo app={ST(APPLICATION_INFO),.pApplicationName="IvyVK graphics push probe",.apiVersion=VK_API_VERSION_1_2};
    VkInstanceCreateInfo ici={ST(INSTANCE_CREATE_INFO),.pApplicationInfo=&app};VkInstance inst;CHECK(vkCreateInstance(&ici,NULL,&inst));
    uint32_t n=0;CHECK(vkEnumeratePhysicalDevices(inst,&n,NULL));if(n!=1){fprintf(stderr,"Select exactly one ICD\n");return 2;}
    VkPhysicalDevice gpu;CHECK(vkEnumeratePhysicalDevices(inst,&n,&gpu));VkPhysicalDeviceProperties props;vkGetPhysicalDeviceProperties(gpu,&props);
    printf("GPU: %s (PCI %04x:%04x) | maxPushConstantsSize=%u | stage=%s offset=%u size=%u\n",props.deviceName,props.vendorID,props.deviceID,props.limits.maxPushConstantsSize,argv[1],offset,size);
    if(!is_ivb_pci(props.vendorID,props.deviceID)){fprintf(stderr,"Unexpected GPU; refusing probe\n");vkDestroyInstance(inst,NULL);return 2;}
    if(offset+size>props.limits.maxPushConstantsSize){puts("SKIP: range exceeds advertised limit");vkDestroyInstance(inst,NULL);return 77;}
    const VkFormat format=VK_FORMAT_R32G32B32A32_UINT;
    VkFormatProperties fp;vkGetPhysicalDeviceFormatProperties(gpu,format,&fp);
    VkFormatFeatureFlags needed=VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT|VK_FORMAT_FEATURE_TRANSFER_SRC_BIT;
    if((fp.optimalTilingFeatures&needed)!=needed){puts("SKIP: integer color attachment unavailable");vkDestroyInstance(inst,NULL);return 77;}
    n=0;vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,NULL);VkQueueFamilyProperties *qs=calloc(n,sizeof(*qs));if(!qs)return 2;vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,qs);
    uint32_t qf=0;while(qf<n&&!(qs[qf].queueFlags&VK_QUEUE_GRAPHICS_BIT))qf++;free(qs);if(qf==n)return 2;
    const char *extension = VK_KHR_PIPELINE_LIBRARY_EXTENSION_NAME;
    if (library) {
        uint32_t count = 0;
        CHECK(vkEnumerateDeviceExtensionProperties(gpu, NULL, &count, NULL));
        VkExtensionProperties *props_list = calloc(count, sizeof(*props_list));
        if (count && !props_list) return 2;
        if (count)
            CHECK(vkEnumerateDeviceExtensionProperties(gpu, NULL, &count, props_list));
        unsigned revision = 0;
        for (uint32_t i = 0; i < count; ++i)
            if (!strcmp(props_list[i].extensionName, extension))
                revision = props_list[i].specVersion;
        free(props_list);
        if (!revision) {
            puts("SKIP: VK_KHR_pipeline_library unavailable");
            vkDestroyInstance(inst, NULL);
            return 77;
        }
        printf("VK_KHR_pipeline_library revision %u, empty library list\n", revision);
    }
    float pr=1;VkDeviceQueueCreateInfo qi={ST(DEVICE_QUEUE_CREATE_INFO),.queueFamilyIndex=qf,.queueCount=1,.pQueuePriorities=&pr};VkDeviceCreateInfo di={ST(DEVICE_CREATE_INFO),.queueCreateInfoCount=1,.pQueueCreateInfos=&qi,
        .enabledExtensionCount=library ? 1u : 0u,
        .ppEnabledExtensionNames=library ? &extension : NULL};VkDevice dev;CHECK(vkCreateDevice(gpu,&di,NULL,&dev));VkQueue queue;vkGetDeviceQueue(dev,qf,0,&queue);
    VkImageCreateInfo ii={ST(IMAGE_CREATE_INFO),.imageType=VK_IMAGE_TYPE_2D,.format=format,.extent={width,height,1},.mipLevels=1,.arrayLayers=1,.samples=VK_SAMPLE_COUNT_1_BIT,.tiling=VK_IMAGE_TILING_OPTIMAL,.usage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED};
    VkImage image;CHECK(vkCreateImage(dev,&ii,NULL,&image));VkMemoryRequirements mr;vkGetImageMemoryRequirements(dev,image,&mr);
    VkPhysicalDeviceMemoryProperties mp;vkGetPhysicalDeviceMemoryProperties(gpu,&mp);uint32_t mt=0;while(mt<mp.memoryTypeCount&&!(mr.memoryTypeBits&(1u<<mt)))mt++;if(mt==mp.memoryTypeCount)return 2;
    VkMemoryAllocateInfo ai={ST(MEMORY_ALLOCATE_INFO),.allocationSize=mr.size,.memoryTypeIndex=mt};VkDeviceMemory im;CHECK(vkAllocateMemory(dev,&ai,NULL,&im));CHECK(vkBindImageMemory(dev,image,im,0));
    VkImageViewCreateInfo vi={ST(IMAGE_VIEW_CREATE_INFO),.image=image,.viewType=VK_IMAGE_VIEW_TYPE_2D,.format=format,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};VkImageView view;CHECK(vkCreateImageView(dev,&vi,NULL,&view));
    VkBufferCreateInfo bi={ST(BUFFER_CREATE_INFO),.size=2*size,.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE};VkBuffer buf;CHECK(vkCreateBuffer(dev,&bi,NULL,&buf));vkGetBufferMemoryRequirements(dev,buf,&mr);
    ai.allocationSize=mr.size;ai.memoryTypeIndex=memtype(gpu,mr.memoryTypeBits);VkDeviceMemory bm;CHECK(vkAllocateMemory(dev,&ai,NULL,&bm));CHECK(vkBindBufferMemory(dev,buf,bm,0));void *map;CHECK(vkMapMemory(dev,bm,0,VK_WHOLE_SIZE,0,&map));memset(map,0xcd,2*size);
    VkAttachmentDescription ad={.format=format,.samples=VK_SAMPLE_COUNT_1_BIT,.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR,.storeOp=VK_ATTACHMENT_STORE_OP_STORE,.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE,.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED,.finalLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentReference ar={0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};VkSubpassDescription sp={.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS,.colorAttachmentCount=1,.pColorAttachments=&ar};
    VkRenderPassCreateInfo ri={ST(RENDER_PASS_CREATE_INFO),.attachmentCount=1,.pAttachments=&ad,.subpassCount=1,.pSubpasses=&sp};VkRenderPass rp;CHECK(vkCreateRenderPass(dev,&ri,NULL,&rp));
    VkFramebufferCreateInfo fbi={ST(FRAMEBUFFER_CREATE_INFO),.renderPass=rp,.attachmentCount=1,.pAttachments=&view,.width=width,.height=height,.layers=1};VkFramebuffer fb;CHECK(vkCreateFramebuffer(dev,&fbi,NULL,&fb));
    VkPushConstantRange range={stage,offset,size};VkPipelineLayoutCreateInfo pli={ST(PIPELINE_LAYOUT_CREATE_INFO),.pushConstantRangeCount=1,.pPushConstantRanges=&range};VkPipelineLayout pl;CHECK(vkCreatePipelineLayout(dev,&pli,NULL,&pl));
    VkShaderModule vert=shader(dev,argv[4]),frag=shader(dev,argv[5]);
    VkPipelineShaderStageCreateInfo ss[2]={{ST(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_VERTEX_BIT,.module=vert,.pName="main"},{ST(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_FRAGMENT_BIT,.module=frag,.pName="main"}};
    VkPipelineVertexInputStateCreateInfo vin={ST(PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO)};
    VkPipelineInputAssemblyStateCreateInfo ia={ST(PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO),.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkViewport vp={0,0,(float)width,2,0,1};VkRect2D sc={{0,0},{width,2}};
    VkPipelineViewportStateCreateInfo vps={ST(PIPELINE_VIEWPORT_STATE_CREATE_INFO),.viewportCount=1,.pViewports=&vp,.scissorCount=1,.pScissors=&sc};
    VkPipelineRasterizationStateCreateInfo rs={ST(PIPELINE_RASTERIZATION_STATE_CREATE_INFO),.polygonMode=VK_POLYGON_MODE_FILL,.cullMode=VK_CULL_MODE_NONE,.frontFace=VK_FRONT_FACE_COUNTER_CLOCKWISE,.lineWidth=1};
    VkPipelineMultisampleStateCreateInfo ms={ST(PIPELINE_MULTISAMPLE_STATE_CREATE_INFO),.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT};
    VkPipelineColorBlendAttachmentState ba={.colorWriteMask=VK_COLOR_COMPONENT_R_BIT|VK_COLOR_COMPONENT_G_BIT|VK_COLOR_COMPONENT_B_BIT|VK_COLOR_COMPONENT_A_BIT};
    VkPipelineColorBlendStateCreateInfo cb={ST(PIPELINE_COLOR_BLEND_STATE_CREATE_INFO),.attachmentCount=1,.pAttachments=&ba};
    VkDynamicState dyn=VK_DYNAMIC_STATE_SCISSOR;VkPipelineDynamicStateCreateInfo dy={ST(PIPELINE_DYNAMIC_STATE_CREATE_INFO),.dynamicStateCount=1,.pDynamicStates=&dyn};
    VkPipelineLibraryCreateInfoKHR empty = {ST(PIPELINE_LIBRARY_CREATE_INFO_KHR)};
    VkGraphicsPipelineCreateInfo gi={ST(GRAPHICS_PIPELINE_CREATE_INFO),
        .pNext=library ? &empty : NULL,.stageCount=2,.pStages=ss,.pVertexInputState=&vin,.pInputAssemblyState=&ia,.pViewportState=&vps,.pRasterizationState=&rs,.pMultisampleState=&ms,.pColorBlendState=&cb,.pDynamicState=&dy,.layout=pl,.renderPass=rp,.subpass=0};
    VkPipeline pipe;CHECK(vkCreateGraphicsPipelines(dev,VK_NULL_HANDLE,1,&gi,NULL,&pipe));
    VkCommandPoolCreateInfo cpi={ST(COMMAND_POOL_CREATE_INFO),.queueFamilyIndex=qf};VkCommandPool cp;CHECK(vkCreateCommandPool(dev,&cpi,NULL,&cp));VkCommandBufferAllocateInfo ca={ST(COMMAND_BUFFER_ALLOCATE_INFO),.commandPool=cp,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};VkCommandBuffer cmd;CHECK(vkAllocateCommandBuffers(dev,&ca,&cmd));VkCommandBufferBeginInfo begin={ST(COMMAND_BUFFER_BEGIN_INFO),.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};CHECK(vkBeginCommandBuffer(cmd,&begin));
    uint32_t data[64],tail[4];for(unsigned j=0;j<words;j++)data[j]=value(offset/4+j);for(unsigned j=0;j<4;j++)tail[j]=data[words-4+j]^0xa5a5a5a5u;
    VkClearValue clear={.color={.uint32={0xcdcdcdcdu,0xcdcdcdcdu,0xcdcdcdcdu,0xcdcdcdcdu}}};
    VkRenderPassBeginInfo rb={ST(RENDER_PASS_BEGIN_INFO),.renderPass=rp,.framebuffer=fb,.renderArea={{0,0},{width,2}},.clearValueCount=1,.pClearValues=&clear};
    vkCmdBeginRenderPass(cmd,&rb,VK_SUBPASS_CONTENTS_INLINE);vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipe);
    vkCmdPushConstants(cmd,pl,stage,offset,size,data);sc.extent.height=1;vkCmdSetScissor(cmd,0,1,&sc);vkCmdDraw(cmd,6,width,0,0);
    vkCmdPushConstants(cmd,pl,stage,offset+size-16,16,tail);sc.offset.y=1;vkCmdSetScissor(cmd,0,1,&sc);vkCmdDraw(cmd,6,width,0,0);vkCmdEndRenderPass(cmd);
    VkImageMemoryBarrier ib={ST(IMAGE_MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT,.oldLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.image=image,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,0,NULL,1,&ib);
    VkBufferImageCopy copy={.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={width,2,1}};
    vkCmdCopyImageToBuffer(cmd,image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,buf,1,&copy);
    VkMemoryBarrier mb={ST(MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,NULL,0,NULL);CHECK(vkEndCommandBuffer(cmd));
    VkFenceCreateInfo fi={ST(FENCE_CREATE_INFO)};VkFence fence;CHECK(vkCreateFence(dev,&fi,NULL,&fence));VkSubmitInfo sub={ST(SUBMIT_INFO),.commandBufferCount=1,.pCommandBuffers=&cmd};CHECK(vkQueueSubmit(queue,1,&sub,fence));CHECK(vkWaitForFences(dev,1,&fence,VK_TRUE,5000000000ull));
    unsigned errors=0;const uint32_t *out=map;for(unsigned r=0;r<2;r++){unsigned bad=0;for(unsigned j=0;j<words;j++){uint32_t want=(r&&j>=words-4)?tail[j-(words-4)]:data[j];if(out[r*words+j]!=want){if(bad<12)printf("row=%u byte=%u got=%08x expected=%08x FAIL\n",r,offset+j*4,out[r*words+j],want);bad++;}}printf("draw %u: %u/%u values correct (%s)\n",r,words-bad,words,r?"partial tail update":"full upload");errors+=bad;}
    vkDestroyFence(dev,fence,NULL);vkDestroyCommandPool(dev,cp,NULL);vkDestroyPipeline(dev,pipe,NULL);vkDestroyShaderModule(dev,vert,NULL);vkDestroyShaderModule(dev,frag,NULL);vkDestroyPipelineLayout(dev,pl,NULL);vkDestroyFramebuffer(dev,fb,NULL);vkDestroyRenderPass(dev,rp,NULL);vkDestroyImageView(dev,view,NULL);vkDestroyImage(dev,image,NULL);vkFreeMemory(dev,im,NULL);vkUnmapMemory(dev,bm);vkDestroyBuffer(dev,buf,NULL);vkFreeMemory(dev,bm,NULL);vkDestroyDevice(dev,NULL);vkDestroyInstance(inst,NULL);printf("RESULT: %s\n",errors?"FAIL":"PASS");return errors?1:0;
}
