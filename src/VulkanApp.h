#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "Camera.h"
#include "Font.h"
#include "Mesh.h"

struct QueueFamilyIndices {
    std::optional<uint32_t> graphicsFamily;
    std::optional<uint32_t> presentFamily;

    bool isComplete() const {
        return graphicsFamily.has_value() && presentFamily.has_value();
    }
};

struct SwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities{};
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> presentModes;
};

struct UniformBufferObject {
    alignas(16) glm::mat4 model;
    alignas(16) glm::mat4 view;
    alignas(16) glm::mat4 proj;
    alignas(16) glm::vec3 cameraPos;
    alignas(16) glm::vec3 lightPos;
    alignas(16) glm::vec3 lightColor;
};

struct Texture {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    uint32_t mipLevels = 1;
};

struct SketchUBO {
    alignas(16) glm::vec4 resolutionAndTime;  // xy = resolution, z = elapsed seconds
    alignas(16) glm::vec4 sphereCenterPx;     // xy = sphere's screen-space center in pixels
};

struct TextVertex {
    glm::vec2 pos;  // precomputed NDC
    glm::vec2 uv;

    static VkVertexInputBindingDescription bindingDescription() {
        VkVertexInputBindingDescription binding{};
        binding.binding = 0;
        binding.stride = sizeof(TextVertex);
        binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        return binding;
    }

    static std::array<VkVertexInputAttributeDescription, 2> attributeDescriptions() {
        std::array<VkVertexInputAttributeDescription, 2> attrs{};
        attrs[0] = {0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(TextVertex, pos)};
        attrs[1] = {1, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(TextVertex, uv)};
        return attrs;
    }
};

class VulkanApp {
public:
    void run();

private:
    static constexpr int MAX_FRAMES_IN_FLIGHT = 2;
    static constexpr uint32_t WINDOW_WIDTH = 1280;
    static constexpr uint32_t WINDOW_HEIGHT = 720;
    static constexpr uint32_t TEXTURE_SIZE = 256;

    // --- lifecycle ---
    void initWindow();
    void initVulkan();
    void mainLoop();
    void cleanup();

    // --- instance / device ---
    void createInstance();
    void setupDebugMessenger();
    void createSurface();
    void pickPhysicalDevice();
    void createLogicalDevice();
    bool isDeviceSuitable(VkPhysicalDevice device);
    QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device);
    SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device);

    // --- swapchain ---
    void createSwapChain();
    void createImageViews();
    void recreateSwapChain();
    void cleanupSwapChain();
    VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats);
    VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& modes);
    VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);

    // --- pipeline ---
    void createRenderPass();
    void createPresentRenderPass();
    void createDescriptorSetLayout();
    void createGraphicsPipeline();
    VkShaderModule createShaderModule(const std::vector<char>& code);

    // --- framebuffers / depth ---
    void createDepthResources();
    void createOffscreenResources();
    void createPresentFramebuffers();
    VkFormat findDepthFormat();
    VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features);

    // --- commands ---
    void createCommandPool();
    void createCommandBuffers();
    void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);
    VkCommandBuffer beginSingleTimeCommands();
    void endSingleTimeCommands(VkCommandBuffer commandBuffer);

    // --- geometry ---
    void createVertexBuffer();
    void createIndexBuffer();

    // --- textures ---
    void generateProceduralTextures();
    Texture createTextureFromPixels(const std::vector<uint8_t>& pixels, uint32_t width, uint32_t height, VkFormat format);
    void createTextureSampler();
    void createPostSampler();
    void generateMipmaps(VkImage image, VkFormat format, int32_t width, int32_t height, uint32_t mipLevels);

    // --- uniforms / descriptors ---
    void createUniformBuffers();
    void createDescriptorPool();
    void createDescriptorSets();
    void updateUniformBuffer(uint32_t currentImage);

    // --- sketch composite pass ---
    void createSketchDescriptorSetLayout();
    void createSketchPipeline();
    void createSketchUniformBuffers();
    void allocateSketchDescriptorSets();
    void writeSketchDescriptorSets();
    void updateSketchUniformBuffer(uint32_t currentImage);

    // --- text overlay ---
    void createTextAtlas();
    void createTextDescriptorSetLayout();
    void createTextPipeline();
    void createTextDescriptorSet();
    void buildTextGeometry();

    // --- sync / draw ---
    void createSyncObjects();
    void drawFrame();

    // --- low-level helpers ---
    void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory);
    void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);
    void createImage(uint32_t width, uint32_t height, uint32_t mipLevels, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags properties, VkImage& image, VkDeviceMemory& imageMemory);
    VkImageView createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlags, uint32_t mipLevels);
    void transitionImageLayout(VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout, uint32_t mipLevels);
    void copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);

    // --- input callbacks ---
    static void framebufferResizeCallback(GLFWwindow* window, int width, int height);
    static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);

    GLFWwindow* window = nullptr;
    bool framebufferResized = false;

    VkInstance instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;

    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;

    VkSwapchainKHR swapChain = VK_NULL_HANDLE;
    std::vector<VkImage> swapChainImages;
    std::vector<VkImageView> swapChainImageViews;
    std::vector<VkFramebuffer> presentFramebuffers;
    VkFormat swapChainImageFormat = VK_FORMAT_UNDEFINED;
    VkExtent2D swapChainExtent{};

    // Offscreen "scene" pass: renders the sphere as an edge/diffuse data
    // texture (see shaders/gbuffer.frag), one per frame-in-flight so the
    // present pass can safely sample frame N while frame N+1 is rendering.
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    VkPipeline graphicsPipeline = VK_NULL_HANDLE;
    VkFormat offscreenColorFormat = VK_FORMAT_R8G8B8A8_UNORM;
    std::vector<VkImage> offscreenColorImages;
    std::vector<VkDeviceMemory> offscreenColorImageMemories;
    std::vector<VkImageView> offscreenColorImageViews;
    std::vector<VkFramebuffer> offscreenFramebuffers;

    // Present pass: full-screen composite of the offscreen data texture into
    // the hand-drawn sketch look, written directly to the swapchain image.
    VkRenderPass presentRenderPass = VK_NULL_HANDLE;
    VkDescriptorSetLayout sketchDescriptorSetLayout = VK_NULL_HANDLE;
    VkPipelineLayout sketchPipelineLayout = VK_NULL_HANDLE;
    VkPipeline sketchPipeline = VK_NULL_HANDLE;
    std::vector<VkBuffer> sketchUniformBuffers;
    std::vector<VkDeviceMemory> sketchUniformBuffersMemory;
    std::vector<void*> sketchUniformBuffersMapped;
    std::vector<VkDescriptorSet> sketchDescriptorSets;
    VkSampler postSampler = VK_NULL_HANDLE;

    // Text overlay: drawn as an extra pass of geometry within the present
    // render pass, alpha-blended on top of the sky + disc composite.
    std::unique_ptr<FontAtlas> textFont;
    Texture textAtlasTexture;
    VkDescriptorSetLayout textDescriptorSetLayout = VK_NULL_HANDLE;
    VkPipelineLayout textPipelineLayout = VK_NULL_HANDLE;
    VkPipeline textPipeline = VK_NULL_HANDLE;
    VkDescriptorSet textDescriptorSet = VK_NULL_HANDLE;
    VkBuffer textVertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory textVertexBufferMemory = VK_NULL_HANDLE;
    VkBuffer textIndexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory textIndexBufferMemory = VK_NULL_HANDLE;
    uint32_t textIndexCount = 0;

    VkImage depthImage = VK_NULL_HANDLE;
    VkDeviceMemory depthImageMemory = VK_NULL_HANDLE;
    VkImageView depthImageView = VK_NULL_HANDLE;

    VkCommandPool commandPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> commandBuffers;

    MeshData mesh;
    VkBuffer vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory vertexBufferMemory = VK_NULL_HANDLE;
    VkBuffer indexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory indexBufferMemory = VK_NULL_HANDLE;

    Texture albedoTexture;
    Texture normalTexture;
    Texture ormTexture; // R = occlusion, G = roughness, B = metallic
    VkSampler textureSampler = VK_NULL_HANDLE;

    std::vector<VkBuffer> uniformBuffers;
    std::vector<VkDeviceMemory> uniformBuffersMemory;
    std::vector<void*> uniformBuffersMapped;

    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> descriptorSets;

    std::vector<VkSemaphore> imageAvailableSemaphores;
    std::vector<VkSemaphore> renderFinishedSemaphores;
    std::vector<VkFence> inFlightFences;
    uint32_t currentFrame = 0;

    OrbitCamera camera;
    bool mouseDragging = false;
    double lastCursorX = 0.0;
    double lastCursorY = 0.0;
};
