/* IvyVK Patch 002: runtime coordinates, distinct 2x2 texels, headless correctness probe. */
#include <vulkan/vulkan.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define ST(s) .sType=VK_STRUCTURE_TYPE_##s
#define CHECK(expr) do { VkResult r_=(expr); if(r_!=VK_SUCCESS){fprintf(stderr,"ERROR %s: %d\n",#expr,r_);exit(2);} } while(0)
static VkPhysicalDevice gpu;
static VkDevice dev;
static uint32_t memtype(uint32_t bits, VkMemoryPropertyFlags flags) {
    VkPhysicalDeviceMemoryProperties p; vkGetPhysicalDeviceMemoryProperties(gpu,&p);
    for(uint32_t i=0;i<p.memoryTypeCount;i++) if((bits&(1u<<i)) && (p.memoryTypes[i].propertyFlags&flags)==flags) return i;
    fprintf(stderr,"No matching memory type\n"); exit(2);
}
static VkDeviceMemory alloc(VkMemoryRequirements r,VkMemoryPropertyFlags flags) {
    VkDeviceMemory m; VkMemoryAllocateInfo a={ST(MEMORY_ALLOCATE_INFO),.allocationSize=r.size,.memoryTypeIndex=memtype(r.memoryTypeBits,flags)};
    CHECK(vkAllocateMemory(dev,&a,NULL,&m)); return m;
}
int main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    if(argc!=4 || (strcmp(argv[1],"float")&&strcmp(argv[1],"uint")&&strcmp(argv[1],"sint")) || (strcmp(argv[2],"standard")&&strcmp(argv[2],"custom"))) {
        fprintf(stderr,"Usage: %s float|uint|sint standard|custom shader.spv\n",argv[0]); return 2;
    }
    int kind=!strcmp(argv[1],"float")?0:!strcmp(argv[1],"uint")?1:2;
    int custom=!strcmp(argv[2],"custom");
    VkFormat format=kind==0?VK_FORMAT_R32G32B32A32_SFLOAT:kind==1?VK_FORMAT_R32G32B32A32_UINT:VK_FORMAT_R32G32B32A32_SINT;
    VkClearColorValue border={0}, inside={0};
    if(kind==0){float b[]={0.125f,0.375f,0.625f,0.875f}; for(int i=0;i<4;i++){border.float32[i]=custom?b[i]:1.0f;inside.float32[i]=0.5f;}}
    else if(kind==1){uint32_t b[]={17,257,65537,123456789};for(int i=0;i<4;i++){border.uint32[i]=custom?b[i]:1;inside.uint32[i]=42;}}
    else {int32_t b[]={-17,257,-65537,123456789};for(int i=0;i<4;i++){border.int32[i]=custom?b[i]:1;inside.int32[i]=-42;}}
    if(custom){fprintf(stderr,"This matrix only tests standard colors.\n");return 2;}
    const float coords[8][2]={{0.25f,0.25f},{0.75f,0.25f},{0.25f,0.75f},{0.75f,0.75f},
                             {-0.25f,0.25f},{1.25f,0.75f},{0.25f,-0.25f},{0.75f,1.25f}};
    VkClearColorValue pixels[4];
    for(int t=0;t<4;t++) for(int c=0;c<4;c++){
        int v=10*(t+1)+c;
        if(kind==0) pixels[t].float32[c]=(float)v/64.0f;
        else if(kind==1) pixels[t].uint32[c]=(uint32_t)v;
        else pixels[t].int32[c]=-v;
    }
    VkApplicationInfo app={ST(APPLICATION_INFO),.pApplicationName="IvyVK border probe",.apiVersion=VK_API_VERSION_1_2};
    VkInstanceCreateInfo ici={ST(INSTANCE_CREATE_INFO),.pApplicationInfo=&app};
    VkInstance inst; CHECK(vkCreateInstance(&ici,NULL,&inst));
    uint32_t n=0; CHECK(vkEnumeratePhysicalDevices(inst,&n,NULL));
    if(n!=1){fprintf(stderr,"Expected exactly one GPU, got %u. Select one ICD.\n",n);return 2;}
    CHECK(vkEnumeratePhysicalDevices(inst,&n,&gpu));
    VkPhysicalDeviceProperties props; vkGetPhysicalDeviceProperties(gpu,&props);
    printf("GPU: %s (PCI %04x:%04x) | %s %s\n",props.deviceName,props.vendorID,props.deviceID,argv[1],argv[2]);
    if(props.vendorID!=0x8086||props.deviceID!=0x0166){fprintf(stderr,"Unexpected GPU; refusing probe\n");return 2;}
    const char *ext=VK_EXT_CUSTOM_BORDER_COLOR_EXTENSION_NAME;
    VkPhysicalDeviceCustomBorderColorFeaturesEXT feature={ST(PHYSICAL_DEVICE_CUSTOM_BORDER_COLOR_FEATURES_EXT)};
    if(custom){
        n=0;CHECK(vkEnumerateDeviceExtensionProperties(gpu,NULL,&n,NULL));
        VkExtensionProperties *e=calloc(n,sizeof(*e)); if(!e)return 2;
        CHECK(vkEnumerateDeviceExtensionProperties(gpu,NULL,&n,e));int found=0;
        for(uint32_t i=0;i<n;i++)if(!strcmp(e[i].extensionName,ext))found=1;
        free(e);if(!found){puts("SKIP: custom border extension absent");vkDestroyInstance(inst,NULL);return 77;}
        VkPhysicalDeviceFeatures2 f={ST(PHYSICAL_DEVICE_FEATURES_2),.pNext=&feature};vkGetPhysicalDeviceFeatures2(gpu,&f);
        if(!feature.customBorderColors){puts("SKIP: customBorderColors false");vkDestroyInstance(inst,NULL);return 77;}
        feature.customBorderColorWithoutFormat=VK_FALSE;
    }
    VkImageFormatProperties ifp;CHECK(vkGetPhysicalDeviceImageFormatProperties(gpu,format,VK_IMAGE_TYPE_2D,VK_IMAGE_TILING_OPTIMAL,VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT,0,&ifp));
    n=0;vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,NULL);
    VkQueueFamilyProperties *qs=calloc(n,sizeof(*qs));if(!qs)return 2;vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,qs);
    uint32_t qf=0;while(qf<n&&!(qs[qf].queueFlags&VK_QUEUE_COMPUTE_BIT))qf++;free(qs);if(qf==n)return 2;
    float pr=1;VkDeviceQueueCreateInfo qi={ST(DEVICE_QUEUE_CREATE_INFO),.queueFamilyIndex=qf,.queueCount=1,.pQueuePriorities=&pr};
    VkDeviceCreateInfo di={ST(DEVICE_CREATE_INFO),.pNext=custom?&feature:NULL,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi,.enabledExtensionCount=custom?1:0,.ppEnabledExtensionNames=custom?&ext:NULL};
    CHECK(vkCreateDevice(gpu,&di,NULL,&dev));VkQueue queue;vkGetDeviceQueue(dev,qf,0,&queue);
    VkImage image;VkImageCreateInfo im={ST(IMAGE_CREATE_INFO),.imageType=VK_IMAGE_TYPE_2D,.format=format,.extent={2,2,1},.mipLevels=1,.arrayLayers=1,.samples=VK_SAMPLE_COUNT_1_BIT,.tiling=VK_IMAGE_TILING_OPTIMAL,.usage=VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED};
    CHECK(vkCreateImage(dev,&im,NULL,&image));VkMemoryRequirements mr;vkGetImageMemoryRequirements(dev,image,&mr);VkDeviceMemory imem=alloc(mr,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);CHECK(vkBindImageMemory(dev,image,imem,0));
    VkImageSubresourceRange range={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
    VkImageView view;VkImageViewCreateInfo vi={ST(IMAGE_VIEW_CREATE_INFO),.image=image,.viewType=VK_IMAGE_VIEW_TYPE_2D,.format=format,.subresourceRange=range};CHECK(vkCreateImageView(dev,&vi,NULL,&view));
    VkSamplerCustomBorderColorCreateInfoEXT cb={ST(SAMPLER_CUSTOM_BORDER_COLOR_CREATE_INFO_EXT),.customBorderColor=border,.format=format};
    VkSamplerCreateInfo si={ST(SAMPLER_CREATE_INFO),.pNext=custom?&cb:NULL,.magFilter=VK_FILTER_NEAREST,.minFilter=VK_FILTER_NEAREST,.mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST,.addressModeU=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,.addressModeV=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,.maxLod=0,.borderColor=custom?(kind==0?VK_BORDER_COLOR_FLOAT_CUSTOM_EXT:VK_BORDER_COLOR_INT_CUSTOM_EXT):(kind==0?VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE:VK_BORDER_COLOR_INT_OPAQUE_WHITE)};
    VkSampler sampler;CHECK(vkCreateSampler(dev,&si,NULL,&sampler));
    VkBuffer buf;VkBufferCreateInfo bi={ST(BUFFER_CREATE_INFO),.size=256,.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_SRC_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE};CHECK(vkCreateBuffer(dev,&bi,NULL,&buf));vkGetBufferMemoryRequirements(dev,buf,&mr);VkDeviceMemory bmem=alloc(mr,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);CHECK(vkBindBufferMemory(dev,buf,bmem,0));
    uint32_t *out;CHECK(vkMapMemory(dev,bmem,0,VK_WHOLE_SIZE,0,(void**)&out));memset(out,0xcd,128);memcpy((char*)out+128,coords,sizeof(coords));memcpy((char*)out+192,pixels,sizeof(pixels));
    VkDescriptorSetLayoutBinding bindings[2]={{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_COMPUTE_BIT,&sampler},{1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,NULL}};
    VkDescriptorSetLayoutCreateInfo li={ST(DESCRIPTOR_SET_LAYOUT_CREATE_INFO),.bindingCount=2,.pBindings=bindings};VkDescriptorSetLayout dl;CHECK(vkCreateDescriptorSetLayout(dev,&li,NULL,&dl));
    VkDescriptorPoolSize sizes[2]={{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1},{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}};VkDescriptorPoolCreateInfo pi={ST(DESCRIPTOR_POOL_CREATE_INFO),.maxSets=1,.poolSizeCount=2,.pPoolSizes=sizes};VkDescriptorPool pool;CHECK(vkCreateDescriptorPool(dev,&pi,NULL,&pool));
    VkDescriptorSetAllocateInfo da={ST(DESCRIPTOR_SET_ALLOCATE_INFO),.descriptorPool=pool,.descriptorSetCount=1,.pSetLayouts=&dl};VkDescriptorSet ds;CHECK(vkAllocateDescriptorSets(dev,&da,&ds));
    VkDescriptorImageInfo ii={sampler,view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};VkDescriptorBufferInfo db={buf,0,192};VkWriteDescriptorSet writes[2]={{ST(WRITE_DESCRIPTOR_SET),.dstSet=ds,.dstBinding=0,.descriptorCount=1,.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,.pImageInfo=&ii},{ST(WRITE_DESCRIPTOR_SET),.dstSet=ds,.dstBinding=1,.descriptorCount=1,.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,.pBufferInfo=&db}};vkUpdateDescriptorSets(dev,2,writes,0,NULL);
    VkPipelineLayoutCreateInfo pli={ST(PIPELINE_LAYOUT_CREATE_INFO),.setLayoutCount=1,.pSetLayouts=&dl};VkPipelineLayout pl;CHECK(vkCreatePipelineLayout(dev,&pli,NULL,&pl));
    FILE *f=fopen(argv[3],"rb");if(!f){perror(argv[3]);return 2;}if(fseek(f,0,SEEK_END))return 2;long bytes=ftell(f);if(bytes<=0||bytes%4||fseek(f,0,SEEK_SET))return 2;uint32_t *code=malloc((size_t)bytes);if(!code||fread(code,1,(size_t)bytes,f)!=(size_t)bytes)return 2;fclose(f);
    VkShaderModuleCreateInfo smi={ST(SHADER_MODULE_CREATE_INFO),.codeSize=(size_t)bytes,.pCode=code};VkShaderModule sm;CHECK(vkCreateShaderModule(dev,&smi,NULL,&sm));free(code);
    VkComputePipelineCreateInfo ci={ST(COMPUTE_PIPELINE_CREATE_INFO),.stage={ST(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_COMPUTE_BIT,.module=sm,.pName="main"},.layout=pl};VkPipeline pipe;CHECK(vkCreateComputePipelines(dev,VK_NULL_HANDLE,1,&ci,NULL,&pipe));
    VkCommandPoolCreateInfo cpi={ST(COMMAND_POOL_CREATE_INFO),.queueFamilyIndex=qf};VkCommandPool cp;CHECK(vkCreateCommandPool(dev,&cpi,NULL,&cp));VkCommandBufferAllocateInfo ca={ST(COMMAND_BUFFER_ALLOCATE_INFO),.commandPool=cp,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};VkCommandBuffer cmd;CHECK(vkAllocateCommandBuffers(dev,&ca,&cmd));VkCommandBufferBeginInfo begin={ST(COMMAND_BUFFER_BEGIN_INFO),.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};CHECK(vkBeginCommandBuffer(cmd,&begin));
    VkImageMemoryBarrier ib={ST(IMAGE_MEMORY_BARRIER),.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.oldLayout=VK_IMAGE_LAYOUT_UNDEFINED,.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.image=image,.subresourceRange=range};
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,0,NULL,1,&ib);VkBufferImageCopy copy={.bufferOffset=192,.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={2,2,1}};
    vkCmdCopyBufferToImage(cmd,buf,image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&copy);
    ib.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;ib.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;ib.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;ib.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,0,NULL,0,NULL,1,&ib);
    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pipe);vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&ds,0,NULL);vkCmdDispatch(cmd,1,1,1);
    VkMemoryBarrier mb={ST(MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,NULL,0,NULL);CHECK(vkEndCommandBuffer(cmd));
    VkFenceCreateInfo fi={ST(FENCE_CREATE_INFO)};VkFence fence;CHECK(vkCreateFence(dev,&fi,NULL,&fence));VkSubmitInfo sub={ST(SUBMIT_INFO),.commandBufferCount=1,.pCommandBuffers=&cmd};CHECK(vkQueueSubmit(queue,1,&sub,fence));CHECK(vkWaitForFences(dev,1,&fence,VK_TRUE,5000000000ull));
    int pass=1;for(int row=0;row<8;row++) {VkClearColorValue expected=row<4?pixels[row]:border;printf("sample %d (%g,%g) %s:\n",row,coords[row][0],coords[row][1],row<4?"inside":"border");for(int i=0;i<4;i++){uint32_t got=out[4*row+i], want=expected.uint32[i];int ok=got==want;if(kind==0){float a,b;memcpy(&a,&got,4);memcpy(&b,&want,4);ok=isfinite(a)&&fabsf(a-b)<=1e-6f;printf("  [%d] got %.9g expected %.9g (bits %08x) %s\n",i,a,b,got,ok?"OK":"FAIL");}else if(kind==1)printf("  [%d] got %u expected %u %s\n",i,got,want,ok?"OK":"FAIL");else {int32_t a,b;memcpy(&a,&got,4);memcpy(&b,&want,4);printf("  [%d] got %d expected %d %s\n",i,a,b,ok?"OK":"FAIL");}pass&=ok;}}
    vkDestroyFence(dev,fence,NULL);vkDestroyCommandPool(dev,cp,NULL);vkDestroyPipeline(dev,pipe,NULL);vkDestroyShaderModule(dev,sm,NULL);vkDestroyPipelineLayout(dev,pl,NULL);vkDestroyDescriptorPool(dev,pool,NULL);vkDestroyDescriptorSetLayout(dev,dl,NULL);vkUnmapMemory(dev,bmem);vkDestroyBuffer(dev,buf,NULL);vkFreeMemory(dev,bmem,NULL);vkDestroySampler(dev,sampler,NULL);vkDestroyImageView(dev,view,NULL);vkDestroyImage(dev,image,NULL);vkFreeMemory(dev,imem,NULL);vkDestroyDevice(dev,NULL);vkDestroyInstance(inst,NULL);
    printf("RESULT: %s\n",pass?"PASS":"FAIL");return pass?0:1;
}
