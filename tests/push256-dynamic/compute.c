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
int main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    const int int64_mode = argc == 5 && !strcmp(argv[4], "--int64");
    if(argc!=4 && !int64_mode){fprintf(stderr,"Usage: %s 0|128 128|256 shader.spv [--int64]\n",argv[0]);return 2;}
    unsigned offset=0,size=0; if(!parse_u32(argv[1],&offset)||!parse_u32(argv[2],&size))return 2;
    if(!((offset==0&&(size==128||size==256))||(offset==128&&size==128)))return 2;
    if (int64_mode && (offset != 0 || size != 128)) return 2;
    VkApplicationInfo app={ST(APPLICATION_INFO),.pApplicationName="IvyVK push constant probe",.apiVersion=VK_API_VERSION_1_2};
    VkInstanceCreateInfo ici={ST(INSTANCE_CREATE_INFO),.pApplicationInfo=&app};VkInstance inst;CHECK(vkCreateInstance(&ici,NULL,&inst));
    uint32_t n=0;CHECK(vkEnumeratePhysicalDevices(inst,&n,NULL));if(n!=1){fprintf(stderr,"Select exactly one ICD (found %u devices)\n",n);return 2;}
    VkPhysicalDevice gpu;CHECK(vkEnumeratePhysicalDevices(inst,&n,&gpu));VkPhysicalDeviceProperties props;vkGetPhysicalDeviceProperties(gpu,&props);
    printf("GPU: %s (PCI %04x:%04x) | maxPushConstantsSize=%u | offset=%u size=%u\n",props.deviceName,props.vendorID,props.deviceID,props.limits.maxPushConstantsSize,offset,size);
    if(!is_ivb_pci(props.vendorID,props.deviceID)){fprintf(stderr,"Unexpected GPU; refusing probe\n");vkDestroyInstance(inst,NULL);return 2;}
    if(offset+size>props.limits.maxPushConstantsSize){puts("SKIP: requested range exceeds advertised limit");vkDestroyInstance(inst,NULL);return 77;}
    n=0;vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,NULL);VkQueueFamilyProperties *qs=calloc(n,sizeof(*qs));if(!qs)return 2;vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,qs);
    uint32_t qf=0;while(qf<n&&!(qs[qf].queueFlags&VK_QUEUE_COMPUTE_BIT))qf++;free(qs);if(qf==n)return 2;
    VkPhysicalDeviceFeatures enabled = {0};
    if (int64_mode) {
        VkPhysicalDeviceFeatures available;
        vkGetPhysicalDeviceFeatures(gpu, &available);
        if (!available.shaderInt64) {
            puts("SKIP: shaderInt64 unavailable");
            vkDestroyInstance(inst, NULL);
            return 77;
        }
        enabled.shaderInt64 = VK_TRUE;
    }
    float pr=1;VkDeviceQueueCreateInfo qi={ST(DEVICE_QUEUE_CREATE_INFO),.queueFamilyIndex=qf,.queueCount=1,.pQueuePriorities=&pr};VkDeviceCreateInfo di={ST(DEVICE_CREATE_INFO),.queueCreateInfoCount=1,.pQueueCreateInfos=&qi,.pEnabledFeatures=&enabled};VkDevice dev;CHECK(vkCreateDevice(gpu,&di,NULL,&dev));VkQueue queue;vkGetDeviceQueue(dev,qf,0,&queue);
    const unsigned lanes=8,words=size/4;const VkDeviceSize outsize=lanes*size;
    VkDeviceSize stride=outsize,align=props.limits.minStorageBufferOffsetAlignment;
    if(align>1)stride=(stride+align-1)/align*align;
    VkBufferCreateInfo bi={ST(BUFFER_CREATE_INFO),.size=2*stride,.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE};VkBuffer buf;CHECK(vkCreateBuffer(dev,&bi,NULL,&buf));VkMemoryRequirements mr;vkGetBufferMemoryRequirements(dev,buf,&mr);
    VkMemoryAllocateInfo ai={ST(MEMORY_ALLOCATE_INFO),.allocationSize=mr.size,.memoryTypeIndex=memtype(gpu,mr.memoryTypeBits)};VkDeviceMemory mem;CHECK(vkAllocateMemory(dev,&ai,NULL,&mem));CHECK(vkBindBufferMemory(dev,buf,mem,0));void *map;CHECK(vkMapMemory(dev,mem,0,VK_WHOLE_SIZE,0,&map));memset(map,0xcd,(size_t)(2*stride));
    VkDescriptorSetLayoutBinding binding={0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,NULL};VkDescriptorSetLayoutCreateInfo li={ST(DESCRIPTOR_SET_LAYOUT_CREATE_INFO),.bindingCount=1,.pBindings=&binding};VkDescriptorSetLayout dl;CHECK(vkCreateDescriptorSetLayout(dev,&li,NULL,&dl));
    VkDescriptorPoolSize ps={VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,2};VkDescriptorPoolCreateInfo pi={ST(DESCRIPTOR_POOL_CREATE_INFO),.maxSets=2,.poolSizeCount=1,.pPoolSizes=&ps};VkDescriptorPool pool;CHECK(vkCreateDescriptorPool(dev,&pi,NULL,&pool));VkDescriptorSetLayout layouts[]={dl,dl};VkDescriptorSet ds[2];VkDescriptorSetAllocateInfo da={ST(DESCRIPTOR_SET_ALLOCATE_INFO),.descriptorPool=pool,.descriptorSetCount=2,.pSetLayouts=layouts};CHECK(vkAllocateDescriptorSets(dev,&da,ds));
    VkDescriptorBufferInfo db[2]={{buf,0,outsize},{buf,stride,outsize}};VkWriteDescriptorSet wr[2];memset(wr,0,sizeof(wr));for(unsigned i=0;i<2;i++){wr[i]=(VkWriteDescriptorSet){ST(WRITE_DESCRIPTOR_SET),.dstSet=ds[i],.dstBinding=0,.descriptorCount=1,.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,.pBufferInfo=&db[i]};}vkUpdateDescriptorSets(dev,2,wr,0,NULL);
    VkPushConstantRange range={VK_SHADER_STAGE_COMPUTE_BIT,offset,size};VkPipelineLayoutCreateInfo pli={ST(PIPELINE_LAYOUT_CREATE_INFO),.setLayoutCount=1,.pSetLayouts=&dl,.pushConstantRangeCount=1,.pPushConstantRanges=&range};VkPipelineLayout pl;CHECK(vkCreatePipelineLayout(dev,&pli,NULL,&pl));
    FILE *f=fopen(argv[3],"rb");if(!f){perror(argv[3]);return 2;}if(fseek(f,0,SEEK_END))return 2;long bytes=ftell(f);if(bytes<=0||bytes%4||fseek(f,0,SEEK_SET))return 2;uint32_t *code=malloc((size_t)bytes);if(!code||fread(code,1,(size_t)bytes,f)!=(size_t)bytes)return 2;fclose(f);VkShaderModuleCreateInfo smi={ST(SHADER_MODULE_CREATE_INFO),.codeSize=(size_t)bytes,.pCode=code};VkShaderModule sm;CHECK(vkCreateShaderModule(dev,&smi,NULL,&sm));free(code);
    VkComputePipelineCreateInfo ci={ST(COMPUTE_PIPELINE_CREATE_INFO),.stage={ST(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_COMPUTE_BIT,.module=sm,.pName="main"},.layout=pl};VkPipeline pipe;CHECK(vkCreateComputePipelines(dev,VK_NULL_HANDLE,1,&ci,NULL,&pipe));
    VkCommandPoolCreateInfo cpi={ST(COMMAND_POOL_CREATE_INFO),.queueFamilyIndex=qf};VkCommandPool cp;CHECK(vkCreateCommandPool(dev,&cpi,NULL,&cp));VkCommandBufferAllocateInfo ca={ST(COMMAND_BUFFER_ALLOCATE_INFO),.commandPool=cp,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};VkCommandBuffer cmd;CHECK(vkAllocateCommandBuffers(dev,&ca,&cmd));VkCommandBufferBeginInfo begin={ST(COMMAND_BUFFER_BEGIN_INFO),.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};CHECK(vkBeginCommandBuffer(cmd,&begin));
    uint32_t data[64],tail[4];for(unsigned j=0;j<words;j++)data[j]=value(offset/4+j);for(unsigned j=0;j<4;j++)tail[j]=data[words-4+j]^0xa5a5a5a5u;
    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pipe);vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&ds[0],0,NULL);vkCmdPushConstants(cmd,pl,VK_SHADER_STAGE_COMPUTE_BIT,offset,size,data);vkCmdDispatch(cmd,1,1,1);
    VkMemoryBarrier mb={ST(MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT,.dstAccessMask=VK_ACCESS_SHADER_WRITE_BIT};vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,1,&mb,0,NULL,0,NULL);
    vkCmdPushConstants(cmd,pl,VK_SHADER_STAGE_COMPUTE_BIT,offset+size-16,16,tail);vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&ds[1],0,NULL);vkCmdDispatch(cmd,1,1,1);
    mb.dstAccessMask=VK_ACCESS_HOST_READ_BIT;vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,NULL,0,NULL);CHECK(vkEndCommandBuffer(cmd));
    VkFenceCreateInfo fi={ST(FENCE_CREATE_INFO)};VkFence fence;CHECK(vkCreateFence(dev,&fi,NULL,&fence));VkSubmitInfo sub={ST(SUBMIT_INFO),.commandBufferCount=1,.pCommandBuffers=&cmd};CHECK(vkQueueSubmit(queue,1,&sub,fence));CHECK(vkWaitForFences(dev,1,&fence,VK_TRUE,5000000000ull));
    unsigned errors = 0;
    for (unsigned r = 0; r < 2; ++r) {
        const uint32_t *out = (const uint32_t *)((const char *)map + r * stride);
        uint32_t expected[64];
        memcpy(expected, data, size);
        if (r) memcpy(expected + words - 4, tail, sizeof(tail));
        if (int64_mode) {
            for (unsigned j = 0; j < words; j += 4) {
                uint32_t *v = expected + j;
                uint64_t a = v[0] | ((uint64_t)v[1] << 32);
                uint64_t b = v[2] | ((uint64_t)v[3] << 32);
                uint64_t sum = a + b, mix = (a << 37) ^ (b >> 13);
                v[0] = (uint32_t)sum;
                v[1] = (uint32_t)(sum >> 32);
                v[2] = (uint32_t)mix;
                v[3] = (uint32_t)(mix >> 32);
            }
        }
        unsigned bad = 0;
        for (unsigned l = 0; l < lanes; ++l) {
            for (unsigned j = 0; j < words; ++j) {
                uint32_t got = out[l * words + j];
                if (got == expected[j]) continue;
                if (bad++ < 12)
                    printf("dispatch=%u lane=%u byte=%u got=%08x expected=%08x FAIL\n",
                           r, l, offset + j * 4, got, expected[j]);
            }
        }
        printf("dispatch %u: %u/%u values correct (%s)\n", r, lanes * words - bad,
               lanes * words, r ? "partial tail update" : "full upload");
        errors += bad;
    }
    vkDestroyFence(dev,fence,NULL);vkDestroyCommandPool(dev,cp,NULL);vkDestroyPipeline(dev,pipe,NULL);vkDestroyShaderModule(dev,sm,NULL);vkDestroyPipelineLayout(dev,pl,NULL);vkDestroyDescriptorPool(dev,pool,NULL);vkDestroyDescriptorSetLayout(dev,dl,NULL);vkUnmapMemory(dev,mem);vkDestroyBuffer(dev,buf,NULL);vkFreeMemory(dev,mem,NULL);vkDestroyDevice(dev,NULL);vkDestroyInstance(inst,NULL);printf("RESULT: %s\n",errors?"FAIL":"PASS");return errors?1:0;
}
