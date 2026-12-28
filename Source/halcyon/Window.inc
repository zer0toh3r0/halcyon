#ifndef GAME_TEST
// What has been handed to the graphics and is not through yet. The processor may be one picture ahead, so that both work at the same time, but no further: every
// picture more in the driver's queue is another sixtieth between the hand and the eye.
struct Line {
  GLsync mark[2] = {};
  // window: the picture went out through the window's own swap. One pixel of the next one behind it, and the mark opens when the swap is done and not just the drawing.
  void put(bool window) {
    if (window) {
      glBindFramebuffer(GL_FRAMEBUFFER, 0);
      glEnable(GL_SCISSOR_TEST);
      glScissor(0, 0, 1, 1);
      glClear(GL_COLOR_BUFFER_BIT);
      glDisable(GL_SCISSOR_TEST);
    }
    if (mark[1]) glDeleteSync(mark[1]);
    mark[1] = mark[0];
    mark[0] = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
  }
  // Waits for the last picture (0) or the one before it (1), but not for ever. True when that one got through in the meantime.
  bool wait(int i, double secs) {
    if (!mark[i]) return false;
    const GLenum r = glClientWaitSync(mark[i], GL_SYNC_FLUSH_COMMANDS_BIT, (GLuint64)(std::max(0., secs) * 1e9));
    if (r == GL_TIMEOUT_EXPIRED) return false;
    glDeleteSync(mark[i]);
    mark[i] = nullptr;
    return r == GL_CONDITION_SATISFIED;
  }
  // Between two pictures: waits until the one before the last is through, true when it was not. A processor that is late itself needs no such brake, and does not
  // ask the driver for news each time either.
  int turn = 0;
  bool rest() {
    const bool brake = R.own < R.beat * .85f || R.gpuMs > R.beat * .85f, held = brake && wait(1, .05);
    if (brake || ++turn % 4 == 0)
      R.listen();
    else
      R.listened = true;
    return held;
  }
};
#if defined(__linux__) && defined(GRIDLOCK_VULKAN_HDR)
// Open Vulkan at the first HDR probe so PCs without the loader can still start in SDR.
#define VULKAN_CALLS(X) X(vkAcquireNextImageKHR) X(vkAllocateCommandBuffers) X(vkAllocateMemory) X(vkBeginCommandBuffer) X(vkBindImageMemory) \
  X(vkCmdBlitImage) X(vkCmdPipelineBarrier) X(vkCreateCommandPool) X(vkCreateDevice) X(vkCreateFence) X(vkCreateImage) X(vkCreateInstance) \
  X(vkCreateSemaphore) X(vkCreateSwapchainKHR) X(vkCreateXlibSurfaceKHR) X(vkDestroyCommandPool) X(vkDestroyDevice) X(vkDestroyFence) \
  X(vkDestroyImage) X(vkDestroyInstance) X(vkDestroySemaphore) X(vkDestroySurfaceKHR) X(vkDestroySwapchainKHR) X(vkDeviceWaitIdle) \
  X(vkEndCommandBuffer) X(vkEnumerateDeviceExtensionProperties) X(vkEnumeratePhysicalDevices) X(vkFreeMemory) X(vkGetDeviceProcAddr) \
  X(vkGetDeviceQueue) X(vkGetImageMemoryRequirements) X(vkGetPhysicalDeviceExternalSemaphoreProperties) X(vkGetPhysicalDeviceFormatProperties) \
  X(vkGetPhysicalDeviceImageFormatProperties2) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties2) \
  X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) \
  X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetSwapchainImagesKHR) X(vkQueuePresentKHR) X(vkQueueSubmit) X(vkResetFences) X(vkWaitForFences)
#define X(name) static PFN_##name name;
VULKAN_CALLS(X)
#undef X
static bool loadVulkan() {
  static const bool ok = [] {
    void *lib = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!lib) return false;
    bool all = true;
#define X(name) all = (name = (PFN_##name)dlsym(lib, #name)) && all;
    VULKAN_CALLS(X)
#undef X
    if (!all) dlclose(lib);
    return all;
  }();
  return ok;
}
#undef VULKAN_CALLS

// GLX does not label a window as PQ. Only hand presentation to Vulkan if the
// window system (e.g. Gamescope) explicitly offers a 10-bit HDR10 swapchain.
// GL writes the final, top-down BT.2020/PQ picture directly into GPU memory
// shared with Vulkan. No staging, readback or swapchain pixels on the CPU.
struct LinuxHDR {
  // A swapchain cannot share the GLX drawable. The borderless child is
  // exclusively Vulkan's. With no event mask it passes input to the game.
  Display *xDisplay = nullptr;
  X11Window child = 0;
  bool createChild(Display *display, X11Window parent) {
    xDisplay = display;
    XSetWindowAttributes attrs{};
    child = XCreateWindow(display, parent, 0, 0, 1, 1, 0, CopyFromParent, InputOutput,
                          CopyFromParent, CWBorderPixel, &attrs);
    if (!child) return false;
    XSync(display, False);
    return true;
  }
  float peakNits = 1000;
  VkInstance instance{};
  VkSurfaceKHR surface{};
  VkPhysicalDevice gpu{};
  VkDevice device{};
  uint32_t family = 0;
  VkQueue queue{};
  PFN_vkGetMemoryFdKHR memoryFd = nullptr;
  PFN_vkGetSemaphoreFdKHR semaphoreFd = nullptr;
  PFN_vkSetHdrMetadataEXT setMetadata = nullptr;
  VkCommandPool pool{};
  VkSwapchainKHR chain{};
  VkExtent2D extent{};
  std::vector<VkImage> images;
  std::vector<VkSemaphore> shown;  // one per swapchain image, reused only after reacquiring that image
  struct Link {
    VkSemaphore vk{};
    GLuint gl = 0;
  };
  struct Frame {
    VkImage image{};
    VkDeviceMemory memory{};
    GLuint storage = 0, tex = 0, fb = 0;
    Link toGL, toVk;
    VkSemaphore acquired{};
    VkCommandBuffer cmd{};
    VkFence idle{};
  } frames[2];
  int width = 0, height = 0, slot = 0;
  bool drawing = false, obsolete = false;
  static constexpr VkFormat format = VK_FORMAT_R16G16B16A16_SFLOAT;
  static constexpr auto memType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
  static constexpr auto semType = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_FD_BIT;

  template <class T> static T info(VkStructureType type) {
    T t{};
    t.sType = type;
    return t;
  }
  // A failed Vulkan create call can leave its output undefined. Only keep
  // valid handles, so partial initialization can use the normal cleanup.
  template <class Fn, class Parent, class Params, class Handle>
  static bool make(Fn fn, Parent parent, const Params &params, Handle &out) {
    Handle h{};
    if (fn(parent, &params, nullptr, &h) != VK_SUCCESS) return false;
    out = h;
    return true;
  }
  bool init(Display *display, X11Window window) {
    GLint n = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &n);
    for (auto name : {"GL_EXT_memory_object", "GL_EXT_memory_object_fd", "GL_EXT_semaphore", "GL_EXT_semaphore_fd"}) {
      int i = 0;
      while (i < n && strcmp((const char *)glGetStringi(GL_EXTENSIONS, i), name)) ++i;
      if (i == n) return false;
    }
    // Opaque FDs can only cross APIs on the same physical device and driver.
    GLubyte id[GL_UUID_SIZE_EXT], driver[GL_UUID_SIZE_EXT];
    glGetIntegerv(GL_NUM_DEVICE_UUIDS_EXT, &n);
    if (n != 1) return false;
    glGetUnsignedBytei_vEXT(GL_DEVICE_UUID_EXT, 0, id);
    glGetUnsignedBytevEXT(GL_DRIVER_UUID_EXT, driver);
    if (glGetError()) return false;
    const char *extensions[] = {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_XLIB_SURFACE_EXTENSION_NAME, VK_EXT_SWAPCHAIN_COLOR_SPACE_EXTENSION_NAME};
    auto app = info<VkApplicationInfo>(VK_STRUCTURE_TYPE_APPLICATION_INFO);
    app.pApplicationName = "Gridlock '02";
    app.apiVersion = VK_API_VERSION_1_1;
    auto ci = info<VkInstanceCreateInfo>(VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO);
    ci.pApplicationInfo = &app;
    ci.enabledExtensionCount = 3;
    ci.ppEnabledExtensionNames = extensions;
    if (!loadVulkan()) return false;
    VkInstance created{};
    if (vkCreateInstance(&ci, nullptr, &created) != VK_SUCCESS) return false;
    instance = created;
    auto xs = info<VkXlibSurfaceCreateInfoKHR>(VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR);
    if (!createChild(display, window)) return false;
    xs.dpy = display;
    xs.window = child;
    if (!make(vkCreateXlibSurfaceKHR, instance, xs, surface)) return false;
    uint32_t count = 0;
    if (vkEnumeratePhysicalDevices(instance, &count, nullptr) != VK_SUCCESS || !count) return false;
    std::vector<VkPhysicalDevice> devices(count);
    if (vkEnumeratePhysicalDevices(instance, &count, devices.data()) != VK_SUCCESS) return false;
    for (uint32_t i = 0; i < count; ++i) {
      auto ids = info<VkPhysicalDeviceIDProperties>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES);
      auto p = info<VkPhysicalDeviceProperties2>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2);
      p.pNext = &ids;
      vkGetPhysicalDeviceProperties2(devices[i], &p);
      if (p.properties.apiVersion >= VK_API_VERSION_1_1 && !memcmp(id, ids.deviceUUID, sizeof id) && !memcmp(driver, ids.driverUUID, sizeof driver)) {
        gpu = devices[i];
        break;
      }
    }
    if (!gpu) return false;
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, families.data());
    for (family = 0; family < count; ++family) {
      VkBool32 can = VK_FALSE;
      if ((families[family].queueFlags & VK_QUEUE_GRAPHICS_BIT) &&
          vkGetPhysicalDeviceSurfaceSupportKHR(gpu, family, surface, &can) == VK_SUCCESS && can) break;
    }
    if (family == count || vkEnumerateDeviceExtensionProperties(gpu, nullptr, &count, nullptr) != VK_SUCCESS) return false;
    std::vector<VkExtensionProperties> ex(count);
    if (vkEnumerateDeviceExtensionProperties(gpu, nullptr, &count, ex.data()) != VK_SUCCESS) return false;
    const char *need[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME, VK_KHR_EXTERNAL_SEMAPHORE_FD_EXTENSION_NAME,
                          VK_EXT_HDR_METADATA_EXTENSION_NAME};
    unsigned enabled = 0;
    for (auto name : need) {
      if (std::none_of(ex.begin(), ex.end(), [&](const auto &e) { return !strcmp(e.extensionName, name); })) break;
      ++enabled;
    }
    if (enabled < 3) return false;
    auto sem = info<VkPhysicalDeviceExternalSemaphoreInfo>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_SEMAPHORE_INFO);
    auto props = info<VkExternalSemaphoreProperties>(VK_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_PROPERTIES);
    sem.handleType = semType;
    vkGetPhysicalDeviceExternalSemaphoreProperties(gpu, &sem, &props);
    if (!(props.externalSemaphoreFeatures & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT)) return false;
    const float priority = 1;
    auto q = info<VkDeviceQueueCreateInfo>(VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO);
    q.queueFamilyIndex = family;
    q.queueCount = 1;
    q.pQueuePriorities = &priority;
    auto di = info<VkDeviceCreateInfo>(VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO);
    di.queueCreateInfoCount = 1;
    di.pQueueCreateInfos = &q;
    di.enabledExtensionCount = enabled;
    di.ppEnabledExtensionNames = need;
    if (!make(vkCreateDevice, gpu, di, device)) return false;
    vkGetDeviceQueue(device, family, 0, &queue);
    memoryFd = (PFN_vkGetMemoryFdKHR)vkGetDeviceProcAddr(device, "vkGetMemoryFdKHR");
    semaphoreFd = (PFN_vkGetSemaphoreFdKHR)vkGetDeviceProcAddr(device, "vkGetSemaphoreFdKHR");
    if (enabled == 4) setMetadata = (PFN_vkSetHdrMetadataEXT)vkGetDeviceProcAddr(device, "vkSetHdrMetadataEXT");
    return memoryFd && semaphoreFd;
  }
  bool link(Link &s) {
    auto exp = info<VkExportSemaphoreCreateInfo>(VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO);
    exp.handleTypes = semType;
    auto ci = info<VkSemaphoreCreateInfo>(VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO);
    ci.pNext = &exp;
    if (!make(vkCreateSemaphore, device, ci, s.vk)) return false;
    auto get = info<VkSemaphoreGetFdInfoKHR>(VK_STRUCTURE_TYPE_SEMAPHORE_GET_FD_INFO_KHR);
    get.semaphore = s.vk;
    get.handleType = semType;
    int fd = -1;
    glGenSemaphoresEXT(1, &s.gl);
    if (glGetError() || semaphoreFd(device, &get, &fd) != VK_SUCCESS) return false;
    glImportSemaphoreFdEXT(s.gl, GL_HANDLE_TYPE_OPAQUE_FD_EXT, fd);
    if (!glGetError()) return true;  // GL takes ownership of fd on success
    ::close(fd);
    return false;
  }
  bool share(Frame &f) {
    VkFormatProperties formatProps;
    vkGetPhysicalDeviceFormatProperties(gpu, format, &formatProps);
    if (!(formatProps.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT)) return false;
    // The GL texture can be viewed in other formats and used as a sampler,
    // render target or storage image. Request matching Vulkan usage flags.
    auto ext = info<VkPhysicalDeviceExternalImageFormatInfo>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_IMAGE_FORMAT_INFO);
    ext.handleType = memType;
    auto query = info<VkPhysicalDeviceImageFormatInfo2>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2);
    query.pNext = &ext;
    query.format = format;
    query.type = VK_IMAGE_TYPE_2D;
    query.flags = VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT;
    query.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                  VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT;
    if (formatProps.optimalTilingFeatures & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) query.usage |= VK_IMAGE_USAGE_STORAGE_BIT;
    auto external = info<VkExternalImageFormatProperties>(VK_STRUCTURE_TYPE_EXTERNAL_IMAGE_FORMAT_PROPERTIES);
    auto caps = info<VkImageFormatProperties2>(VK_STRUCTURE_TYPE_IMAGE_FORMAT_PROPERTIES_2);
    caps.pNext = &external;
    if (vkGetPhysicalDeviceImageFormatProperties2(gpu, &query, &caps) != VK_SUCCESS ||
        (uint32_t)width > caps.imageFormatProperties.maxExtent.width || (uint32_t)height > caps.imageFormatProperties.maxExtent.height ||
        !(external.externalMemoryProperties.externalMemoryFeatures & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT)) return false;
    auto shared = info<VkExternalMemoryImageCreateInfo>(VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO);
    shared.handleTypes = memType;
    auto ci = info<VkImageCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO);
    ci.pNext = &shared;
    ci.format = query.format;
    ci.flags = query.flags;
    ci.imageType = query.type;
    ci.usage = query.usage;
    ci.extent = {(uint32_t)width, (uint32_t)height, 1};
    ci.mipLevels = ci.arrayLayers = 1;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    if (!make(vkCreateImage, device, ci, f.image)) return false;
    VkMemoryRequirements req;
    VkPhysicalDeviceMemoryProperties mem;
    vkGetImageMemoryRequirements(device, f.image, &req);
    vkGetPhysicalDeviceMemoryProperties(gpu, &mem);
    auto dedicated = info<VkMemoryDedicatedAllocateInfo>(VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO);
    dedicated.image = f.image;
    auto exp = info<VkExportMemoryAllocateInfo>(VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO);
    exp.pNext = &dedicated;
    exp.handleTypes = memType;
    auto alloc = info<VkMemoryAllocateInfo>(VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO);
    alloc.pNext = &exp;
    alloc.allocationSize = req.size;
    auto &i = alloc.memoryTypeIndex;
    for (; i < mem.memoryTypeCount; ++i)
      if ((req.memoryTypeBits & (1u << i)) && (mem.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) break;
    if (i == mem.memoryTypeCount || !make(vkAllocateMemory, device, alloc, f.memory) ||
        vkBindImageMemory(device, f.image, f.memory, 0) != VK_SUCCESS) return false;
    const GLint yes = GL_TRUE;
    glCreateMemoryObjectsEXT(1, &f.storage);
    glMemoryObjectParameterivEXT(f.storage, GL_DEDICATED_MEMORY_OBJECT_EXT, &yes);
    auto get = info<VkMemoryGetFdInfoKHR>(VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR);
    get.memory = f.memory;
    get.handleType = memType;
    int fd = -1;
    if (glGetError() || memoryFd(device, &get, &fd) != VK_SUCCESS) return false;
    glImportMemoryFdEXT(f.storage, req.size, GL_HANDLE_TYPE_OPAQUE_FD_EXT, fd);
    if (glGetError()) {
      ::close(fd);
      return false;
    }
    GLint oldTex, oldFb;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTex);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &oldFb);
    glGenTextures(1, &f.tex);
    glBindTexture(GL_TEXTURE_2D, f.tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_TILING_EXT, GL_OPTIMAL_TILING_EXT);
    glTexStorageMem2DEXT(GL_TEXTURE_2D, 1, GL_RGBA16F, width, height, f.storage, 0);
    glGenFramebuffers(1, &f.fb);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, f.fb);
    glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, f.tex, 0);
    bool ok = glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, oldFb);
    glBindTexture(GL_TEXTURE_2D, oldTex);
    return !glGetError() && ok;
  }
  // The first submission only gives GL the image. Subsequent submissions
  // acquire its written pixels, blit them to the acquired surface image, then
  // return ownership to GL. The two directions have separate binary signals.
  bool submit(Frame &f, bool first, uint32_t image = 0) {
    auto start = info<VkCommandBufferBeginInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
    start.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (vkBeginCommandBuffer(f.cmd, &start) != VK_SUCCESS) return false;
    auto src = info<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
    src.image = f.image;
    src.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    auto dst = src;
    dst.srcQueueFamilyIndex = dst.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    const auto read = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, write = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    if (!first) {
      src.srcQueueFamilyIndex = VK_QUEUE_FAMILY_EXTERNAL;
      src.dstQueueFamilyIndex = family;
      src.oldLayout = src.newLayout = read;
      src.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
      dst.image = images[image];
      dst.newLayout = write;
      dst.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
      VkImageMemoryBarrier acquire[] = {src, dst};
      vkCmdPipelineBarrier(f.cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 2, acquire);
      VkImageBlit blit{};
      blit.srcSubresource = blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
      blit.srcOffsets[1] = {width, height, 1};
      blit.dstOffsets[1] = {(int)extent.width, (int)extent.height, 1};
      vkCmdBlitImage(f.cmd, f.image, read, dst.image, write, 1, &blit, VK_FILTER_NEAREST);
      dst.oldLayout = write;
      dst.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
      dst.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
      dst.dstAccessMask = 0;
    }
    src.srcQueueFamilyIndex = family;
    src.dstQueueFamilyIndex = VK_QUEUE_FAMILY_EXTERNAL;
    src.oldLayout = first ? VK_IMAGE_LAYOUT_UNDEFINED : read;
    src.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    src.srcAccessMask = first ? 0 : VK_ACCESS_TRANSFER_READ_BIT;
    src.dstAccessMask = 0;
    VkImageMemoryBarrier release[] = {src, dst};
    vkCmdPipelineBarrier(f.cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, first ? 1 : 2, release);
    if (vkEndCommandBuffer(f.cmd) != VK_SUCCESS) return false;
    VkSemaphore waits[] = {f.acquired, f.toVk.vk}, signals[] = {f.toGL.vk, first ? VK_NULL_HANDLE : shown[image]};
    VkPipelineStageFlags stages[] = {VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT};
    auto sub = info<VkSubmitInfo>(VK_STRUCTURE_TYPE_SUBMIT_INFO);
    sub.commandBufferCount = 1;
    sub.pCommandBuffers = &f.cmd;
    sub.waitSemaphoreCount = first ? 0 : 2;
    sub.pWaitSemaphores = waits;
    sub.pWaitDstStageMask = stages;
    sub.signalSemaphoreCount = first ? 1 : 2;
    sub.pSignalSemaphores = signals;
    return vkQueueSubmit(queue, 1, &sub, f.idle) == VK_SUCCESS;
  }
  void release() {
    if (!device) return;
    glFinish();
    vkDeviceWaitIdle(device);
    vkDestroyCommandPool(device, pool, nullptr);
    pool = {};
    for (auto &f : frames) {
      if (f.fb) glDeleteFramebuffers(1, &f.fb);
      if (f.tex) glDeleteTextures(1, &f.tex);
      if (f.storage) glDeleteMemoryObjectsEXT(1, &f.storage);
      for (auto s : {f.toGL, f.toVk}) {
        if (s.gl) glDeleteSemaphoresEXT(1, &s.gl);
        vkDestroySemaphore(device, s.vk, nullptr);
      }
      vkDestroyFence(device, f.idle, nullptr);
      vkDestroySemaphore(device, f.acquired, nullptr);
      vkDestroyImage(device, f.image, nullptr);
      vkFreeMemory(device, f.memory, nullptr);
      f = {};
    }
    for (auto s : shown) vkDestroySemaphore(device, s, nullptr);
    shown.clear();
    images.clear();
    vkDestroySwapchainKHR(device, chain, nullptr);
    chain = {};
    drawing = obsolete = false;
    width = height = slot = 0;
  }
  bool resize(int w, int h, bool *retryOnResize = nullptr) {
    if (w <= 0 || h <= 0 || w > 65535 || h > 65535 || !child) return false;
    if (chain) release();
    XResizeWindow(xDisplay, child, (unsigned)w, (unsigned)h);
    XSync(xDisplay, False);  // the WSI query must see the new drawable size
    VkSurfaceCapabilitiesKHR caps;
    if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, surface, &caps) != VK_SUCCESS ||
        !(caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) || !(caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)) return false;
    extent = caps.currentExtent;
    if (extent.width == UINT32_MAX) extent = {(uint32_t)w, (uint32_t)h};
    uint32_t n = 0;
    if (vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &n, nullptr) != VK_SUCCESS || !n) return false;
    std::vector<VkSurfaceFormatKHR> formats(n);
    if (vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &n, formats.data()) != VK_SUCCESS) return false;
    auto ci = info<VkSwapchainCreateInfoKHR>(VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR);
    ci.surface = surface;
    ci.minImageCount = std::max(caps.minImageCount, 3u);
    if (caps.maxImageCount) ci.minImageCount = std::min(ci.minImageCount, caps.maxImageCount);
    ci.imageColorSpace = VK_COLOR_SPACE_HDR10_ST2084_EXT;
    for (auto s : formats) {
      if (s.colorSpace != ci.imageColorSpace || (s.format != VK_FORMAT_A2B10G10R10_UNORM_PACK32 && s.format != VK_FORMAT_A2R10G10B10_UNORM_PACK32)) continue;
      VkFormatProperties props;
      vkGetPhysicalDeviceFormatProperties(gpu, s.format, &props);
      if (props.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT) {
        ci.imageFormat = s.format;
        break;
      }
    }
    if (!ci.imageFormat) return false;
    // A window resize can help with an allocation failure. It cannot
    // give an SDR surface an HDR10 format or add missing device features.
    if (retryOnResize) *retryOnResize = true;
    if (!extent.width || !extent.height) return false;
    ci.imageExtent = extent;
    ci.imageArrayLayers = 1;
    ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    ci.preTransform = caps.currentTransform;
    ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    ci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    ci.clipped = VK_TRUE;
    if (!make(vkCreateSwapchainKHR, device, ci, chain)) return false;
    if (setMetadata) {
      auto m = info<VkHdrMetadataEXT>(VK_STRUCTURE_TYPE_HDR_METADATA_EXT);
      m.displayPrimaryRed = {.708f, .292f};
      m.displayPrimaryGreen = {.17f, .797f};
      m.displayPrimaryBlue = {.131f, .046f};
      m.whitePoint = {.3127f, .329f};
      m.maxLuminance = m.maxContentLightLevel = peakNits;
      m.minLuminance = .005f;
      setMetadata(device, 1, &chain, &m);
    }
    if (vkGetSwapchainImagesKHR(device, chain, &n, nullptr) != VK_SUCCESS || !n) return false;
    images.resize(n);
    if (vkGetSwapchainImagesKHR(device, chain, &n, images.data()) != VK_SUCCESS) return false;
    auto sem = info<VkSemaphoreCreateInfo>(VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO);
    shown.resize(n);
    for (auto &s : shown)
      if (!make(vkCreateSemaphore, device, sem, s)) return false;
    auto p = info<VkCommandPoolCreateInfo>(VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO);
    p.queueFamilyIndex = family;
    p.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    if (!make(vkCreateCommandPool, device, p, pool)) return false;
    auto cmd = info<VkCommandBufferAllocateInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO);
    cmd.commandPool = pool;
    cmd.commandBufferCount = 1;
    auto fence = info<VkFenceCreateInfo>(VK_STRUCTURE_TYPE_FENCE_CREATE_INFO);
    width = w;
    height = h;
    for (auto &f : frames)
      if (vkAllocateCommandBuffers(device, &cmd, &f.cmd) != VK_SUCCESS || !make(vkCreateFence, device, fence, f.idle) ||
          !make(vkCreateSemaphore, device, sem, f.acquired) || !link(f.toGL) || !link(f.toVk) || !share(f) || !submit(f, true)) return false;
    return true;
  }
  void close() {
    release();
    if (device) vkDestroyDevice(device, nullptr);
    if (surface) vkDestroySurfaceKHR(instance, surface, nullptr);
    if (instance) vkDestroyInstance(instance, nullptr);
    if (child) {
      XDestroyWindow(xDisplay, child);
      XSync(xDisplay, False);
    }
    const float peak = peakNits;
    *this = LinuxHDR();
    peakNits = peak;
  }
  bool sizeFailed = false;
  bool open(Display *display, X11Window window, int w, int h) {
    if (instance) close();
    const bool ready = display && window && w > 0 && h > 0 && glXGetCurrentContext() && init(display, window);
    bool retry = false;
    if (ready && resize(w, h, &retry)) {
      sizeFailed = false;
      XMapWindow(display, child);
      XFlush(display);
      return true;
    }
    close();
    sizeFailed = retry;
    return false;
  }
  GLuint begin(int w, int h) {
    if (!device || drawing || w <= 0 || h <= 0) return 0;
    if ((obsolete || width != w || height != h) && !resize(w, h)) return 0;
    auto &f = frames[slot];
    if (vkWaitForFences(device, 1, &f.idle, VK_TRUE, 2000000000) != VK_SUCCESS || vkResetFences(device, 1, &f.idle) != VK_SUCCESS) return 0;
    const GLenum layout = GL_LAYOUT_COLOR_ATTACHMENT_EXT;
    glWaitSemaphoreEXT(f.toGL.gl, 0, nullptr, 1, &f.tex, &layout);
    if (glGetError()) return 0;
    drawing = true;
    return f.fb;
  }
  bool present() {
    if (!drawing) return false;
    drawing = false;
    auto &f = frames[slot];
    slot ^= 1;
    const GLenum layout = GL_LAYOUT_TRANSFER_SRC_EXT;
    glSignalSemaphoreEXT(f.toVk.gl, 0, nullptr, 1, &f.tex, &layout);
    if (glGetError()) return false;  // never submit a wait if GL could not signal
    uint32_t next;
    // No image or semaphore signal on timeout. Give a busy compositor a
    // second chance, with a bound so the event pump stays responsive.
    VkResult r = vkAcquireNextImageKHR(device, chain, 50000000, f.acquired, VK_NULL_HANDLE, &next);
    if (r == VK_TIMEOUT || r == VK_NOT_READY)
      r = vkAcquireNextImageKHR(device, chain, 100000000, f.acquired, VK_NULL_HANDLE, &next);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) {
      obsolete = true;
      return true;  // the window just changed, recreate on the next frame
    }
    if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return false;
    if (!submit(f, false, next)) return false;
    auto pi = info<VkPresentInfoKHR>(VK_STRUCTURE_TYPE_PRESENT_INFO_KHR);
    pi.waitSemaphoreCount = 1;
    pi.pWaitSemaphores = &shown[next];
    pi.swapchainCount = 1;
    pi.pSwapchains = &chain;
    pi.pImageIndices = &next;
    r = vkQueuePresentKHR(queue, &pi);
    obsolete = r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR;
    return r == VK_SUCCESS || obsolete;
  }
};
#endif

#if defined(_WIN32) || defined(__linux__)
// Presentation is an optional last pass. Preserve a complete SDR route through
// the original window, including on an interop failure halfway through a frame.
struct DesktopOutput {
#if defined(_WIN32) || defined(GRIDLOCK_VULKAN_HDR)
  DisplayMap map;
  float white = 203, peak = 1000;
  bool probed = false;
#ifdef __linux__
  LinuxHDR hdr;
  bool xThreads = true;  // Xlib thread support is a process property, not a per-window probe
#endif
  int failedWidth = 0, failedHeight = 0;
  static float nits(const char *key, float fallback, float low, float high) {
    const char *s = getenv(key);
    if (!s || !*s) return fallback;
    char *end;
    const float f = strtof(s, &end);
    return !*end && f >= low && f <= high ? f : fallback;
  }
  void close() {
#ifdef _WIN32
    plat::hdrClose();
#else
    hdr.close();
#endif
    failedWidth = failedHeight = 0;
    map.close();
    R.headroom = 1;
    R.outputMode = 0;
    probed = false;
  }
  template <class WindowType> GLuint begin(const WindowType &window) {
    const int w = window.pw, h = window.ph;
    R.headroom = 1;
    R.outputMode = 0;
    if (!R.allowHDR) {
      if (probed) close();
      return 0;
    }
    if (failedWidth > 0) {
      if (w == failedWidth && h == failedHeight) return 0;
      failedWidth = failedHeight = 0;
      probed = false;
    }
#ifdef _WIN32
    probed = true;
    if (!plat::hdrOpen(w, h)) {
      if (map.canvas.fb) map.close();
      return 0;
    }
    const float display = plat::hdrPeakNits();
    peak = nits("GRIDLOCK_HDR_PEAK", display >= 250 ? display : 1000, 250, 10000);
    R.outputMode = 1;
#else
    if (!xThreads) return 0;
    if (!probed) {
      probed = true;
      hdr.peakNits = peak = nits("GRIDLOCK_HDR_PEAK", 1000, 250, 10000);
      if (hdr.open(window.dpy, window.win, w, h))
        fprintf(stderr, "Linux HDR10 active, %d x %d, peak %.0f nits.\n", w, h, peak);
      else if (hdr.sizeFailed) {
        failedWidth = w;
        failedHeight = h;
        fprintf(stderr, "Could not allocate HDR10 at %d x %d. Using SDR until resized.\n", w, h);
      } else
        fprintf(stderr, "No compatible HDR10 surface or shared GL/Vulkan device. Using SDR.\n");
    }
    if (!hdr.device) return 0;
    R.outputMode = 2;
#endif
    white = std::min(nits("GRIDLOCK_PAPER_WHITE", 203, 80, 500), peak * .9f);
    if (!map.prepare(w, h)) {
      close();
      probed = true;
      // Retry a failed allocation on resize or when the user toggles HDR.
      failedWidth = w;
      failedHeight = h;
      return 0;
    }
    R.headroom = peak / white;
    return map.canvas.fb;
  }
  bool present() {
    if (!R.outputMode) return false;
#ifdef _WIN32
    const GLuint fb = plat::hdrBegin(map.canvas.w, map.canvas.h);
#else
    const GLuint fb = hdr.begin(map.canvas.w, map.canvas.h);
#endif
    if (fb) {
      map.output(fb, R.outputMode, white, peak);
#ifdef _WIN32
      if (plat::hdrPresent()) return true;
#else
      if (hdr.present()) return true;
#endif
    }
#ifdef __linux__
    // Restore ownership of the parent pixels before the GLX fallback draw.
    hdr.close();
#endif
    map.output(0, 0, white, peak);
    fprintf(stderr, "HDR presentation failed. Returning to SDR.\n");
#ifdef __linux__
    failedWidth = map.canvas.w;
    failedHeight = map.canvas.h;
    probed = true;
#endif
    map.close();
    R.outputMode = 0;
    R.headroom = 1;
    return false;
  }
#else
  void close() {}
  template <class WindowType> GLuint begin(const WindowType &) { return 0; }
  bool present() { return false; }
#endif
};
#endif

#ifdef __APPLE__
// ---- Cocoa, spoken through the Objective-C runtime --------------------------
template <class Ret, class... A>
static Ret msg(id o, const char *s, A... a) {
  return ((Ret(*)(id, SEL, A...))objc_msgSend)(o, sel_registerName(s), a...);
}
static id cls(const char *n) { return (id)objc_getClass(n); }
static id nsstr(const char *s) { return msg<id>(cls("NSString"), "stringWithUTF8String:", s); }
static bool can(id o, const char *s) { return o && msg<signed char>(o, "respondsToSelector:", sel_registerName(s)); }
static CGRect msgRect(id o, const char *s) {
#if defined(__x86_64__)
  CGRect r;
  ((void (*)(CGRect *, id, SEL))objc_msgSend_stret)(&r, o, sel_registerName(s));
  return r;
#else
  return msg<CGRect>(o, s);
#endif
}
static CGRect toBacking(id v, CGRect a) {
#if defined(__x86_64__)
  CGRect r;
  ((void (*)(CGRect *, id, SEL, CGRect))objc_msgSend_stret)(&r, v, sel_registerName("convertRectToBacking:"), a);
  return r;
#else
  return msg<CGRect>(v, "convertRectToBacking:", a);
#endif
}
// What a program in a folder of its own keeps in a file: its name for the menu bar and the Dock, and that it is a game.
__attribute__((used, section("__TEXT,__info_plist"))) static const char INFO[] =
    R"(<?xml version="1.0" encoding="UTF-8"?><plist version="1.0"><dict><key>CFBundleName</key><string>Gridlock '02</string><key>CFBundleDisplayName</key><string>Gridlock '02</string><key>LSApplicationCategoryType</key><string>public.app-category.games</string><key>NSHighResolutionCapable</key><true/></dict></plist>)";
static double now() {
  static mach_timebase_info_data_t tb;
  if (!tb.denom) mach_timebase_info(&tb);
  return (double)mach_absolute_time() * tb.numer / tb.denom * 1e-9;
}

struct Window {
  id app = nullptr, win = nullptr, view = nullptr, ctx = nullptr;
  Held held;
  Pacer pace;
  Line line;
  bool quit = false, ready = false, fresh = true, grabbed = false, busy = false, menus = true, turning = false;
  int pw = 1, ph = 1;
  double hidden = 0, touched = 0;  // fresh: the picture's place on the screen has changed; busy: a picture is being made; turning: on the way to or from full
                                   // screen, when the system may take the keys away for a moment
  // Looking around with the mouse holds the pointer still and hides it. Both calls count, so each is made once.
  void grab(bool on) {
    if (on == grabbed) return;
    grabbed = on;
    CGAssociateMouseAndMouseCursorPosition(!on);
    if (on)
      CGDisplayHideCursor(kCGDirectMainDisplay);
    else
      CGDisplayShowCursor(kCGDirectMainDisplay);
  }
  bool full() const { return msg<unsigned long>(win, "styleMask") & (1UL << 14); }
  bool seen() const { return msg<unsigned long>(win, "occlusionState") & 2; }
  bool inside(CGPoint q, float edge) const {
    const CGSize b = msgRect(view, "bounds").size;
    return q.x >= edge && q.y >= edge && q.x < b.width - edge && q.y < b.height;
  }
  // The player has gone elsewhere: nothing stays pressed, the pointer is free and the street waits.
  void away() {
    held.none(game.in);
    front.press = false;
    if (turning) return;
    grab(false);
    if (ready && game.mode == Game::PLAY) {
      speechBus::freeze(true);
      game.mode = Game::PAUSE;
      front.openPause();
    }
  }
  // The gas is W and CMD lies next to the handbrake: a shortcut that would end the game in the middle of it is asked for twice. The mouse, the Dock and a
  // logout are taken at their word.
  bool sure() {
    const id ev = msg<id>(app, "currentEvent");
    if (!ready || (game.mode != Game::PLAY && game.mode != Game::REPLAY) || !ev || msg<unsigned long>(ev, "type") != 10 ||
        now() - msg<double>(ev, "timestamp") > 1)
      return true;
    if (game.mode == Game::REPLAY) game.endReplay();
    away();
    front.sel = (int)front.items().size() - 1;
    front.asked = true;
    return false;
  }
  bool active() const { return msg<signed char>(app, "isActive"); }
  void come() {
    if (can(app, "activateIgnoringOtherApps:")) msg<void>(app, "activateIgnoringOtherApps:", (signed char)1);
  }
  void leave() {
    static bool done = false;
    if (done) return;
    done = true;
    saves.quit();
    under::stop();
    grab(false);
    msg<void>(win, "orderOut:", (id) nullptr);
    speechBus::reset();
    snd.stop();
    R.stopWalls();
    W.shut();
  }  // may come from the end of main or from the menu, a logout, the Dock

  void open() {
    app = msg<id>(cls("NSApplication"), "sharedApplication");
    msg<signed char>(app, "setActivationPolicy:", (long)0);
    msg<void>(cls("NSWindow"), "setAllowsAutomaticWindowTabbing:", (signed char)0);
    menuBar();
    Class dc = objc_allocateClassPair(objc_getClass("NSObject"), "GridlockDelegate", 0);
    auto add = [&](const char *s, IMP f, const char *t) { class_addMethod(dc, sel_registerName(s), f, t); };
    add("windowShouldClose:", (IMP)onClose, "c@:@");
    add("windowDidResignKey:", (IMP)onAway, "v@:@");
    add("applicationDidResignActive:", (IMP)onAway, "v@:@");
    for (const char *s : {"windowDidResize:", "windowDidMove:", "windowDidChangeScreen:", "windowDidChangeBackingProperties:", "windowDidEnterFullScreen:",
                          "windowDidExitFullScreen:", "windowDidFailToEnterFullScreen:", "windowDidFailToExitFullScreen:", "windowDidDeminiaturize:",
                          "applicationDidChangeScreenParameters:"})
      add(s, (IMP)onPlace, "v@:@");
    add("windowWillEnterFullScreen:", (IMP)onTurn, "v@:@");
    add("windowWillExitFullScreen:", (IMP)onTurn, "v@:@");
    add("applicationShouldTerminate:", (IMP)onTerminate, "Q@:@");
    add("applicationSupportsSecureRestorableState:", (IMP)onYes, "c@:@");
    objc_registerClassPair(dc);
    id del = msg<id>((id)dc, "new");
    msg<void>(app, "setDelegate:", del);
    id main = msg<id>(cls("NSScreen"), "mainScreen");
    CGRect scr = main ? msgRect(main, "visibleFrame") : CGRectMake(0, 0, 1280, 800);
    double w = std::min(1440.0, scr.size.width * .92), h = std::min(w * .5625, scr.size.height * .9);
    w = h / .5625;
    win = msg<id>(msg<id>(cls("NSWindow"), "alloc"), "initWithContentRect:styleMask:backing:defer:", CGRectMake(0, 0, w, h), (unsigned long)(1 | 2 | 4 | 8),
                  (unsigned long)2, (signed char)0);
    msg<void>(win, "setTitle:", nsstr("Gridlock '02"));
    msg<void>(win, "center");
    msg<void>(win, "setReleasedWhenClosed:", (signed char)0);
    msg<void>(win, "setCollectionBehavior:", (unsigned long)(1 << 7));
    msg<void>(win, "setAcceptsMouseMovedEvents:", (signed char)1);
    msg<void>(win, "setContentMinSize:", CGSizeMake(640, 360));
    msg<void>(win, "setColorSpace:", msg<id>(cls("NSColorSpace"), "sRGBColorSpace"));
    msg<void>(win, "setBackgroundColor:", msg<id>(cls("NSColor"), "blackColor"));
    msg<void>(win, "setDelegate:", del);
    const uint32_t attr[] = {99 /*profile*/, 0x4100 /*4.1 core*/, 73 /*accelerated*/, 5 /*double buffer*/, 8 /*colour*/, 24, 0};
    id pf = msg<id>(msg<id>(cls("NSOpenGLPixelFormat"), "alloc"), "initWithAttributes:", attr);
    if (!pf) {
      fprintf(stderr, "OpenGL 4.1 is not available on this Mac.\n");
      exit(1);
    }
    ctx = msg<id>(msg<id>(cls("NSOpenGLContext"), "alloc"), "initWithFormat:shareContext:", pf, (id) nullptr);
    view = msg<id>(win, "contentView");
    msg<void>(view, "setWantsBestResolutionOpenGLSurface:", (signed char)1);
    msg<void>(ctx, "setView:", view);
    msg<void>(ctx, "makeCurrentContext");
    int one = 1;
    msg<void>(ctx, "setValues:forParameter:", &one, (long)222 /*swap interval*/);
    msg<void>(app, "finishLaunching");
    msg<void>(win, "makeKeyAndOrderFront:", (id) nullptr);
    come();
    icon();
    labels();
  }
  // Hands f the layout the player has chosen, and the function that reads it.
  typedef OSStatus (*Translate)(const void *, uint16_t, uint16_t, uint32_t, uint32_t, uint32_t, uint32_t *, unsigned long, unsigned long *, UniChar *);
  template <class F> static void layout(F f) {
    typedef CFTypeRef (*Current)();
    typedef CFTypeRef (*Property)(CFTypeRef, CFTypeRef);
    static const Current current = (Current)dlsym(RTLD_DEFAULT, "TISCopyCurrentKeyboardLayoutInputSource");
    static const Property property = (Property)dlsym(RTLD_DEFAULT, "TISGetInputSourceProperty");
    static const Translate translate = (Translate)dlsym(RTLD_DEFAULT, "UCKeyTranslate");
    const CFTypeRef src = current && property && translate ? current() : nullptr;
    if (!src) return;
    if (const CFTypeRef d = property(src, CFSTR("TISPropertyUnicodeKeyLayoutData"))) f(CFDataGetBytePtr((CFDataRef)d), translate);
    CFRelease(src);
  }
  // Keys are taken by their place, so W A S D lie under the same fingers on every keyboard. What is printed on them differs: the system is asked, and the
  // keycaps on the screen say Z Q S D in Paris. Letters the game has no type for stay as they are.
  static void labels() {
    static const uint8_t CODE[] = {0, 11, 8, 2, 14, 3, 5, 4, 34, 38, 40, 37, 46, 45, 31, 35, 12, 15, 1, 17, 32, 9, 13, 7, 16, 6};
    char cap[27] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    bool latin = false;  // a Greek, Hebrew or Russian keyboard has the Latin letters printed as well
    layout([&](const void *l, Translate translate) {
      for (int i = 0; i < 26; i++) {
        uint32_t dead = 0;
        unsigned long n = 0;
        UniChar c[4] = {};
        if (!translate(l, CODE[i], 3, 0, 40, 1, &dead, 4, &n, c) && n == 1 && c[0] > 32 && c[0] < 127) {
          cap[i] = (char)toupper(c[0]);
          latin |= isalpha(c[0]) != 0;
        }
      }
    });
    for (int i = 0; i < 26; i++) ink.label[i] = latin ? cap[i] : (char)('A' + i);
  }
  // What a key writes on the player's keyboard, for the phone. The event's own characters will not do: the system puts an accent and the letter after it together
  // only for a program that hands its keys to a text field. So the layout is asked, and the accent that waits for its letter stays in dead.
  static void writes(id ev, int code, unsigned long mods, bool again) {
    static uint32_t dead = 0;
    const bool on = IFone::takingKeys();
    if (!on) dead = 0;
    if (!on || code == 102 || code == 104 || (again && dead)) return;  // two keys beside the space bar of a Japanese keyboard claim to be one; a held accent waits
    const uint32_t board = (uint32_t)CGEventGetIntegerValueField(msg<CGEventRef>(ev, "CGEvent"), kCGKeyboardEventKeyboardType);  // for the keys beside 1 and Z
    id t = msg<id>(ev, "characters");
    layout([&](const void *l, Translate translate) {
      UniChar c[8] = {};
      unsigned long n = 0;
      const uint32_t m = (uint32_t)((mods >> 16 & 10) | (mods >> 14 & 20));  // SHIFT is 2 there, the lock 4, ALT 8, CTRL 16
      if (!translate(l, (uint16_t)code, 0, m, board, 0, &dead, 8, &n, c)) t = msg<id>(cls("NSString"), "stringWithCharacters:length:", (const UniChar *)c, n);
    });
    t = msg<id>(t, "decomposedStringWithCanonicalMapping");  // the letter without its accent is what the phone has
    for (unsigned long i = 0, n = msg<unsigned long>(t, "length"); i < n; i++) IFone::text(msg<unsigned short>(t, "characterAtIndex:", i), phoneKey(code), again);
  }
  // The picture in the Dock: a cab-yellow plate with the name on it.
  void icon() {
    const int N = 512;
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef g = CGBitmapContextCreate(nullptr, N, N, 8, N * 4, cs, kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(cs);
    if (!g) return;
    Paint p{g, (float)N, (float)N};
    const CGRect r = CGRectMake(50, 50, 412, 412);
    CGPathRef edge = CGPathCreateWithRoundedRect(r, 92, 92, nullptr);
    CGContextSaveGState(g);
    CGContextSetShadow(g, CGSizeMake(0, -8), 14);
    p.col(rgb(0xfbb51c));
    CGContextAddPath(g, edge);
    CGContextFillPath(g);
    CGContextRestoreGState(g);
    CGContextAddPath(g, edge);
    CGContextClip(g);
    for (int i = 0; i < 18; i++)
      for (int j = 0; j < 2; j++) p.fill((i + j) % 2 ? 0xf7f0de : 0x14131a, 50 + i * 23.f, 92 + j * 23.f, 23.5f, 23.5f);
    p.text("GRID", F_IMPACT, 196, 256, 366, 0x14131a, 344);
    p.text("LOCK", F_IMPACT, 196, 256, 218, 0x14131a, 344);
    p.disc(0xe5361f, 386, 122, 84, 76);
    p.text("'02", F_MARK, 134, 382, 124, 0xffffff, 136, 0, 0x14131a, 13, .12f);
    CGImageRef im = CGBitmapContextCreateImage(g);
    id ns = msg<id>(msg<id>(cls("NSImage"), "alloc"), "initWithCGImage:size:", im, CGSizeMake(N, N));
    msg<void>(app, "setApplicationIconImage:", ns);
    msg<void>(ns, "release");
    CGImageRelease(im);
    CGContextRelease(g);
    CGPathRelease(edge);
  }
  void menuBar() {
    id bar = msg<id>(cls("NSMenu"), "new");
    auto entry = [&](id m, const char *t, const char *act, const char *key, unsigned long mods) {
      id i = msg<id>(msg<id>(cls("NSMenuItem"), "alloc"), "initWithTitle:action:keyEquivalent:", nsstr(t), act ? sel_registerName(act) : (SEL) nullptr,
                     nsstr(key));
      msg<void>(i, "setKeyEquivalentModifierMask:", mods);
      msg<void>(m, "addItem:", i);
      return i;
    };
    auto column = [&](const char *t) {
      id m = msg<id>(msg<id>(cls("NSMenu"), "alloc"), "initWithTitle:", nsstr(t));
      msg<void>(entry(bar, t, nullptr, "", 0), "setSubmenu:", m);
      return m;
    };
    const unsigned long CMD = 1UL << 20, OPT = 1UL << 19;
    auto line = [](id m) { msg<void>(m, "addItem:", msg<id>(cls("NSMenuItem"), "separatorItem")); };
    id m = column("Gridlock '02");
    entry(m, "Hide Gridlock '02", "hide:", "h", CMD);
    entry(m, "Hide Others", "hideOtherApplications:", "h", CMD | OPT);
    entry(m, "Show All", "unhideAllApplications:", "", 0);
    line(m);
    entry(m, "Quit Gridlock '02", "terminate:", "q", CMD);
    m = column("Window");
    entry(m, "Minimize", "performMiniaturize:", "m", CMD);
    entry(m, "Zoom", "performZoom:", "", 0);
    entry(m, "Enter Full Screen", "toggleFullScreen:", "f", CMD);
    line(m);
    entry(m, "Close", "performClose:", "w", CMD);
    msg<void>(app, "setMainMenu:", bar);
  }
  // Hands everything that has happened since the last picture to the game or to the system.
  void pump() {
    const id mode = nsstr("kCFRunLoopDefaultMode");
    while (id ev = msg<id>(app, "nextEventMatchingMask:untilDate:inMode:dequeue:", ~0UL, (id) nullptr, mode, (signed char)1))
      if (!event(ev)) msg<void>(app, "sendEvent:", ev);
  }
  // How far the wheel has been turned. One with notches tells a tenth of one when it goes slowly: that is a whole one.
  static float notches(id ev) {
    const double y = msg<double>(ev, "deltaY");
    return (float)(msg<signed char>(ev, "hasPreciseScrollingDeltas") ? y : y > 0 ? ceil(y) : floor(y));
  }
  // One event; true when nobody else needs to see it. Types: 1-4 buttons down and up, left and right, 5 6 7 pointer moves, 10 11 key down and up, 12 shift and
  // its friends, 22 wheel.
  bool event(id ev) {
    const unsigned long ty = msg<unsigned long>(ev, "type"), mods = msg<unsigned long>(ev, "modifierFlags");
    const bool cmd = mods & (1UL << 20);
    touched = now();
    if (!ready) return ty == 10 && !cmd;
    Input &in = game.in;
    if (ty == 10) {
      const int c = msg<unsigned short>(ev, "keyCode");
      const bool again = msg<signed char>(ev, "isARepeat") || (c < SRC_SHIFT && held.on[c]);
      if (cmd && !again) return false;
      if (!again) labels();  // the player may have switched to another keyboard since
      if (!again && c < SRC_SHIFT) held.set(c, true, in);
      if (!cmd) writes(ev, c, mods, again);
      return true;
    }  // kept from the system, which would beep. A key that is held when CMD goes down is no shortcut
    if (ty == 11) {
      if (const int c = msg<unsigned short>(ev, "keyCode"); c < SRC_SHIFT) held.set(c, false, in);
      return !cmd;
    }
    if (ty == 12) {
      held.set(SRC_SHIFT, mods & (1UL << 17), in);
      held.set(SRC_CTRL, mods & (1UL << 18), in);
      return false;
    }
    const bool move = ty == 5 || ty == 6 || ty == 7 || ty == 27;
    if (!move && ty != 22 && !(ty >= 1 && ty <= 4)) return false;
    if (ty == 2) held.set(SRC_LEFT, false, in);
    if (ty == 4) held.set(SRC_RIGHT, false, in);
    if (move && grabbed) {
      in.mx += (float)msg<double>(ev, "deltaX");
      in.my += (float)msg<double>(ev, "deltaY");
      return false;
    }
    if (msg<id>(ev, "window") != win || !msg<signed char>(app, "isActive")) return false;
    const CGPoint q = msg<CGPoint>(ev, "locationInWindow");
    const CGSize b = msgRect(view, "bounds").size;  // a click that only brings the window back does nothing else
    if (ty == 22 && game.mode == Game::PLAY && under::run.on()) front.wheel += notches(ev);  // the next gun
    if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
      if (ty == 22)
        front.wheel += notches(ev);
      else
        front.point((float)(q.x / b.width), (float)(1 - q.y / b.height));
      if (ty == 1) front.press = inside(q, 0);
      if (ty == 2) {
        front.click = front.press;
        front.press = false;
      }
      return false;
    }  // the menus and the map follow the pointer
    if (ty == 1 && !grabbed) {
      if (game.mode == Game::PLAY && inside(q, full() ? 0 : 6)) grab(true);
    } else if (ty == 1)
      held.set(SRC_LEFT, true, in);
    if (ty == 3 && grabbed) held.set(SRC_RIGHT, true, in);
    return ty <= 4 && grabbed;  // the first click only takes hold of the mouse; the rim is for changing the window's size
  }
  // Follows the size of the window, the sharpness of its screen and the screen's beat.
  void place() {
    const CGRect a = msgRect(view, "bounds"), b = toBacking(view, a);
    const int w = std::max(1, (int)b.size.width), h = std::max(1, (int)b.size.height);
    if (!fresh && w == pw && h == ph) return;
    fresh = false;
    pw = w;
    ph = h;
    gReach = (float)(b.size.width / std::max(1., (double)a.size.width));
    msg<void>(ctx, "update");
    id s = msg<id>(win, "screen");
    double hz = 0;
    if (can(s, "maximumFramesPerSecond")) hz = (double)msg<long>(s, "maximumFramesPerSecond");
    if (s && hz < 24) {
      id n = msg<id>(msg<id>(s, "deviceDescription"), "objectForKey:", nsstr("NSScreenNumber"));
      if (CGDisplayModeRef m = n ? CGDisplayCopyDisplayMode(msg<unsigned int>(n, "unsignedIntValue")) : nullptr) {
        hz = CGDisplayModeGetRefreshRate(m);
        CGDisplayModeRelease(m);
      }
    }
    pace.screen(hz);
    R.budget = (float)std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82));
    R.beat = (float)(1000 / pace.hz * (pace.hz > 90 ? 2 : 1));
  }
  void show() {
    double t = now();
    const double due = t + pace.wait(t);
    if (due > t) {
      glFlush();
      waitUntil(due, now, [](double s) { usleep((useconds_t)(s * 1e6)); });
      t = now();
    }
    msg<void>(ctx, "flushBuffer");
    pace.shown(t, now());
    line.put(false);
    line.rest();
  }  // the graphics chip gets its work before the wait, so that the picture is finished when its turn comes
  void picture() {
    if (busy) return;
    busy = true;
    id fp = msg<id>(cls("NSAutoreleasePool"), "new");
    const double t0 = now();
    const float dt = pace.step(t0);
    place();
    game.frame(dt, 0, pw, ph, R.sceneScale(pw, ph));
    R.own = (float)(now() - t0) * 1000;
    pace.cost(std::max(R.own, R.gpuMs));
    show();
    msg<void>(fp, "drain");
    busy = false;
  }
  void loading(float k) {
    id fp = msg<id>(cls("NSAutoreleasePool"), "new");
    pump();
    static bool on = false;
    if (!on && !(on = active())) come();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    msg<void>(ctx, "flushBuffer");
    msg<void>(fp, "drain");
    if (quit) {
      leave();
      exit(0);
    }
  }
  void run() {
    open();
    saves.boot();
    game.init([this](float k) { loading(k); });
    if (getenv("GRIDLOCK_CHECK_ANCHORS")) { hAudit(); fflush(stderr); std::_Exit(hIssues?2:0); }
    game.warm(0, pw, ph, 1, [this](float k) { loading(.95f + .05f * k); });
    game.in = Input();
    held.none(game.in);
    ready = true;
    picture();
    snd.start();
    CFRunLoopTimerRef tick = CFRunLoopTimerCreate(nullptr, 0, 1 / 60., 0, 0, [](CFRunLoopTimerRef, void *w) { ((Window *)w)->picture(); }, &timer);
    CFRunLoopAddTimer(
        CFRunLoopGetMain(), tick,
        CFSTR("NSEventTrackingRunLoopMode"));  // while the window is being resized or a menu is open the system does not come back to the loop below
    while (!quit && !front.quit) {
      id fp = msg<id>(cls("NSAutoreleasePool"), "new");
      pump();
      const bool m0 = menus;
      menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
      if (menus)
        grab(false);
      else if (m0) {
        front.press = false;
        if (active() && inside(msg<CGPoint>(win, "mouseLocationOutsideOfEventStream"), 0)) grab(true);
      }
      if (menus != m0) labels();  // back in the street the mouse looks around again
      const bool here = active(), see = seen();
      ears.away = !here || (hidden > 0 && now() - hidden > 1);
      if (!here) away();
      R.dozing = !see || !here ||
                 (game.mode == Game::PAUSE &&
                  now() - touched >
                      15);  // in the background and behind a locked screen there is no sound, and a menu that nobody touches needs no sixty pictures a second
      if (see) {
        hidden = 0;
        if (R.dozing) usleep(40000);
        picture();
      } else {
        const double t = now();
        if (hidden == 0) hidden = t;
        if (t - hidden > 1) away();
        usleep(50000);
        static int n = 0;
        if (++n % 10 == 0) picture();
      }  // nobody can see the window: two pictures a second keep the title in step
      msg<void>(fp, "drain");
    }
    CFRunLoopTimerInvalidate(tick);
    CFRelease(tick);
    leave();
  }
  CFRunLoopTimerContext timer = {0, this, nullptr, nullptr, nullptr};
  static signed char onClose(id, SEL, id);
  static void onAway(id, SEL, id);
  static void onPlace(id, SEL, id);
  static void onTurn(id, SEL, id);
  static unsigned long onTerminate(id, SEL, id);
  static signed char onYes(id, SEL, id) { return 1; }
};
static Window window;
signed char Window::onClose(id, SEL, id) {
  window.quit |= window.sure();
  return 0;
}
void Window::onAway(id, SEL what, id) {
  if (strstr(sel_getName(what), "application")) window.turning = false;
  window.away();
}
void Window::onPlace(id, SEL what, id) {
  window.fresh = true;
  if (strstr(sel_getName(what), "FullScreen")) window.turning = false;
}
void Window::onTurn(id, SEL, id) { window.turning = true; }
unsigned long Window::onTerminate(id, SEL, id) {
  if (!window.sure()) return 0;
  window.leave();
  return 1;
}

int runEdition() {
  id pool = msg<id>(cls("NSAutoreleasePool"), "new");
  window.run();
  msg<void>(pool, "drain");
  return transitReboot ? 42 : 0;
}
#elif defined(_WIN32)
// ---- the window on Windows, the counterpart of the Cocoa and X11 windows ----
// Separate the pad, keyboard and mouse sources until the final game-action
// merge. Gamepad::A release must never lift an action held by the other device.
struct PadDriver {
  unsigned previous=0,suppressed=0;
  int device=-1,lastMode=-1,lastPage=-1,navX=0,navY=0;
  bool pendingMap=false,modified=false,sprint=false,waitStick=false,wasFocused=false;
  float repeat=0,viewT=0;
  static Gamepad::Context context(){
    using namespace Gamepad;
    if(game.mode==Game::TITLE||game.mode==Game::PAUSE){
      if(front.page==Front::CHART){
#if 1
        if(rapid.active)return Gamepad::Travel;
#endif
        return Gamepad::Map;
      }
      return Gamepad::Nav;
    }
    if(NW::screen)return Gamepad::Nav;
    if(NW::scene>=0)return Gamepad::Film;
    if(NW::interior())return Gamepad::Venue;
    if(UL::scene>=0)return Gamepad::Film;
    if(UL::menu.page||Chrome::panel.open)return Gamepad::Nav;
    if(Bay::room>=0)return Gamepad::Venue;
    if(game.mode==Game::REPLAY)return Gamepad::Replay;
    if(game.photo.on)return Gamepad::Photo;
#if 1
    if(LC::scene)return Gamepad::Film;
    if(visitHall.active())return Gamepad::Venue;
    if(hero.mode==PM_JET)return Gamepad::Air;
#endif
    if(IFone::phone.active())return Gamepad::Phone;
    if(under::run.on())return under::shopOpen()?Gamepad::Shop:Gamepad::Train;
    if(missions.talking())return Gamepad::Dialogue;
    if(hero.mode==PM_CAR)return Gamepad::Drive;
    if(hero.mode==PM_BIKE)return Gamepad::Bike;
    if(hero.mode==PM_BOARD)return Gamepad::Skate;
    if(hero.mode==PM_SWIM)return Gamepad::Swim;
    return Gamepad::Walk;
  }
  void step(Held &held,const Gamepad::Raw &raw,float dt,bool focus){
    using namespace Gamepad;
    auto &in=game.in;
    in.padTrick=false;
    bool present=raw.slot>=0;
    connected=present;
    mode=context();
    if(!present&&device<0){modifier=false;return;}
    const bool reset=device!=raw.slot||!focus||!wasFocused;
    wasFocused=focus;
    const int page=mode==Gamepad::Nav?int(front.page):-1;
    const bool transition=lastMode!=int(mode)||page!=lastPage;
    const bool navigating=mode==Gamepad::Nav||mode==Gamepad::Travel||mode==Gamepad::Shop||mode==Gamepad::Map;
    Stick left(raw.lx,raw.ly,7200,.18f),right(raw.rx,raw.ry,8200,.73f);
    float lt=trigger(raw.lt),rt=trigger(raw.rt);
    unsigned buttons=raw.keys|(lt>0?Gamepad::LT:0)|(rt>0?Gamepad::RT:0);
    if(reset||transition){
      // Gamepad::A held confirm, trigger or skip must not carry over to another screen.
      suppressed|=reset?buttons:(buttons&previous);
      waitStick=(reset||navigating)&&(fabsf(left.x)>.35f||fabsf(left.y)>.35f);
      repeat=0;navX=navY=0;sprint=pendingMap=modified=false;viewT=0;
    }
    device=raw.slot;lastMode=int(mode);lastPage=page;
    suppressed&=buttons;
    if(waitStick&&fabsf(left.x)<.22f&&fabsf(left.y)<.22f)waitStick=false;
    if(waitStick||!focus)left.x=left.y=0;
    if(!focus)right.x=right.y=0;
    // Do not turn a held gas pedal or a held jump into a secondary action.
    if(!navigating&&((previous^buttons)&Gamepad::ViewBtn)&&(mode==Gamepad::Walk||mode==Gamepad::Drive||mode==Gamepad::Bike||mode==Gamepad::Skate||mode==Gamepad::Swim)){
      unsigned changed=(previous&buttons)&(Gamepad::A|Gamepad::B|Gamepad::X|Gamepad::Y|Gamepad::LS|Gamepad::RS|Gamepad::LB|Gamepad::RB|Gamepad::LT|Gamepad::RT);
      if(mode==Gamepad::Drive)changed&=~(Gamepad::LT|Gamepad::RT);
      suppressed|=changed;
    }
    const unsigned active=buttons&~suppressed;
    const unsigned fresh=active&~previous;
    previous=buttons;
    if(!(active&Gamepad::LT))lt=0;
    if(!(active&Gamepad::RT))rt=0;
    if((fresh||fabsf(left.x)+fabsf(left.y)+fabsf(right.x)+fabsf(right.y)>.02f)&&navigating){
      front.moved=false;front.press=false;front.click=false;
    }
    bool out[K_COUNT]={};
    auto bind=[&](unsigned b, Key k){if(active&b)out[k]=true;};
    auto tapped=[&](unsigned b){return bool(fresh&b);};
    auto pulse=[&](Key k){in.hit[k]=in.any=true;};
    auto on=[&](unsigned b){return bool(active&b);};
    float x=0,y=0;
    bool camera=false;
    auto menuMove=[&](bool repeatable){
      auto dir=[](float v,int last){return v>(last>0?.27f:.49f)?1:v<(last<0?-.27f:-.49f)?-1:0;};
      int nx=int(on(Gamepad::East))-int(on(Gamepad::West)),ny=int(on(Gamepad::North))-int(on(Gamepad::South));
      if(!nx&&!ny){
        nx=dir(left.x,navX);ny=dir(left.y,navY);
        if(mode!=Gamepad::Map&&nx&&ny){if(fabsf(left.x)>fabsf(left.y))ny=0;else nx=0;}
      }
      if(nx!=navX||ny!=navY){repeat=.38f;navX=nx;navY=ny;}
      else if(repeatable&&(nx||ny)&&(repeat-=dt)<=0){
        if(ny)pulse(ny>0?K_UP:K_DOWN);
        if(nx&&front.page!=Front::OPTIONS)pulse(nx>0?K_RIGHT:K_LEFT);
        repeat=.12f;
      }
      x=float(nx);y=float(ny);
    };
    modifier=false;
    if(mode==Gamepad::Nav){
      menuMove(true);
      bind(Gamepad::A,K_OK);bind(Gamepad::B,K_PAUSE);
      if(!front.title)bind(Gamepad::Menu,K_PAUSE);
      if(UL::menu.page||Chrome::panel.open){bind(Gamepad::LB,K_LEFT);bind(Gamepad::RB,K_RIGHT);bind(Gamepad::Y,K_OLLIE);}
      if(front.page==Front::HUSTLE){bind(Gamepad::LB,K_Q);bind(Gamepad::RB,K_X);}
      if(front.page==Front::KEYS){bind(Gamepad::LB,K_LEFT);bind(Gamepad::RB,K_RIGHT);}
    }else if(mode==Gamepad::Map||mode==Gamepad::Travel){
      menuMove(mode==Gamepad::Travel);
      bind(Gamepad::A,K_OK);bind(Gamepad::B|Gamepad::Menu|Gamepad::ViewBtn,K_PAUSE);
      if(mode==Gamepad::Map){bind(Gamepad::LT,K_Q);bind(Gamepad::RT,K_ACT);bind(Gamepad::X,K_RESET);}
      else{bind(Gamepad::LB,K_LEFT);bind(Gamepad::RB,K_RIGHT);}
#if 1
      bind(Gamepad::Y,K_T);
#endif
    }else if(mode==Gamepad::Film||mode==Gamepad::Dialogue){
      if(mode==Gamepad::Film){bind(Gamepad::A,K_ACT);bind(Gamepad::B,K_OLLIE);}
      else bind(Gamepad::A|Gamepad::B,K_OK);
      bind(Gamepad::Menu,K_PAUSE);
    }else if(mode==Gamepad::Phone){
      auto &phone=IFone::phone;
      bind(Gamepad::North|Gamepad::Menu,K_PHONE);
      if(phone.raised&&phone.os.ready()){
        // Both sticks move the IFONE cursor in logical display pixels.
        // Fine positioning uses the lower-speed right stick.
        float d=dt/std::max(.0001f,gReach*phone.pixel());
        in.mx+=(left.x*780+right.x*366+(int(on(Gamepad::East))-int(on(Gamepad::West)))*300)*d;
        in.my+=(-left.y*780-right.y*366+int(on(Gamepad::South))*300)*d;
        bind(Gamepad::A,K_FIRE);
#if 1
        if(LC::page&&tapped(Gamepad::B)){LC::page=0;IFone::events.clear();}
        else if(LC::page&&(tapped(Gamepad::LB)||tapped(Gamepad::RB))){
          LC::page=1+(LC::page-1+(tapped(Gamepad::RB)?1:2))%3;
          IFone::events.clear();
        }
        else
#endif
        bind(Gamepad::B,K_AIM);
        phone.cursorVisible=std::max(.75f,phone.cursorVisible);
      }
    }else if(mode==Gamepad::Venue&&visitHall.activity.live()){
      menuMove(false);bind(Gamepad::Menu,K_PAUSE);bind(Gamepad::A|Gamepad::X,K_OK);
      bind(Gamepad::Y|Gamepad::B,K_ENTER);bind(Gamepad::LS,K_MANUAL);
      if(visitHall.activity.id==4){
        x=std::abs(left.x)>.28f?left.x:float(on(Gamepad::East))-float(on(Gamepad::West));
        y=std::abs(left.y)>.28f?left.y:float(on(Gamepad::North))-float(on(Gamepad::South));
      }
    }else if(mode==Gamepad::Shop){
      menuMove(false);bind(Gamepad::A,K_OK);bind(Gamepad::B|Gamepad::Menu,K_ACT);bind(Gamepad::Y,K_RESET);
    }else if(mode==Gamepad::Replay){
      bind(Gamepad::A|Gamepad::B|Gamepad::Menu,K_PAUSE);bind(Gamepad::Y|Gamepad::RS,K_CAM);bind(Gamepad::X,K_MUSIC);bind(Gamepad::South,K_HELP);
    }else if(mode==Gamepad::Photo){
      menuMove(false);camera=true;
      bind(Gamepad::B|Gamepad::Menu,K_PAUSE);bind(Gamepad::A,K_OLLIE);bind(Gamepad::X,K_RESET);bind(Gamepad::RS,K_CAM);bind(Gamepad::LB,K_Q);bind(Gamepad::RB,K_ACT);bind(Gamepad::South,K_HELP);
    }else{
      const bool street=mode==Gamepad::Walk||mode==Gamepad::Drive||mode==Gamepad::Bike||mode==Gamepad::Skate||mode==Gamepad::Swim;
      const bool tricks=mode==Gamepad::Skate||mode==Gamepad::Bike;
      bind(Gamepad::Menu,K_PAUSE);
      const bool layer=on(Gamepad::ViewBtn)&&street;
      if(tapped(Gamepad::ViewBtn)){
        pendingMap=street||mode==Gamepad::Venue;modified=false;viewT=0;
        if(mode==Gamepad::Train)pulse(K_HELP);
      }
      if(layer){
        viewT+=dt;
        if(fresh&~Gamepad::ViewBtn)modified=true;
        modifier=viewT>.27f;
        bind(Gamepad::X,K_MUSIC);bind(Gamepad::B,K_REPLAY);bind(Gamepad::Y,K_RESET);
        bind(Gamepad::LS,K_V);
        if(mode==Gamepad::Walk||mode==Gamepad::Drive)bind(Gamepad::A,K_INDY);
        if(mode==Gamepad::Walk){bind(Gamepad::LB,K_HARD);bind(Gamepad::RB,K_TRE);}
        if(tricks){
          bind(Gamepad::RT,K_INDY);bind(Gamepad::RB,K_METHOD);bind(Gamepad::LB,K_HARD);bind(Gamepad::A,K_TRE);bind(Gamepad::LT,K_IMP);
          if(on(Gamepad::RB))in.padTrick=true; // method is also the shortcut for the map
        }else if(mode==Gamepad::Drive){
          if(tapped(Gamepad::RS))out[K_MANUAL]=out[K_CAM]=true;
        }else{
          bind(Gamepad::RT,K_HEEL);bind(Gamepad::LT,K_Q);bind(Gamepad::RS,K_CAM);
        }
      }
      if(!on(Gamepad::ViewBtn)&&pendingMap){
        if(!modified&&viewT<.35f)pulse(K_METHOD);
        pendingMap=false;modified=false;
      }
      if(mode!=Gamepad::Train&&mode!=Gamepad::Air&&mode!=Gamepad::Venue){
#if 1
        if(LC::sms.shown&&(tapped(Gamepad::North)||tapped(Gamepad::East))){
          auto &card=LC::sms;
          card.held=true;card.pointed=false;card.mx=tapped(Gamepad::East)?115.f:42.f;card.my=90;
          card.press=true;in.mx=in.my=0;
        }else
#endif
        if(!layer)bind(Gamepad::North,K_PHONE);
      }
      if(mode==Gamepad::Venue){if(NW::interior())bind(Gamepad::North,K_PHONE);bind(Gamepad::LB,K_Q);bind(Gamepad::A,K_ACT);}
      if(!layer){
        bool retry=missions.failT>0;
#if 1
        retry=retry||LC::again>0;
#endif
        if(mode!=Gamepad::Train)bind(Gamepad::South,retry&&street&&!LC::sms.shown?K_T:K_HELP);
        bind(Gamepad::X,K_ACT);bind(Gamepad::Y,K_ENTER);
        if(mode!=Gamepad::Air)bind(Gamepad::A,K_OLLIE);
        if(mode==Gamepad::Skate||mode==Gamepad::Walk)bind(Gamepad::West,K_BOARD);
        if(mode==Gamepad::Walk){
#if 1
          bind(Gamepad::RS,K_EYES);
#else
          bind(Gamepad::RS,K_CAM);
#endif
        }else if(mode!=Gamepad::Train)bind(Gamepad::RS,K_CAM);
      }
      camera=true;
      x=left.x;
      if(mode==Gamepad::Drive||mode==Gamepad::Bike||mode==Gamepad::Air){
        y=rt-lt;
        if(mode==Gamepad::Air){
          out[K_OLLIE]=left.y>.10f;out[K_MANUAL]=left.y<-.10f;
          in.padPitch=left.y;
          if(tapped(Gamepad::X)){out[K_ACT]=false;pulse(K_RESET);}
        }else{
          if(layer&&mode==Gamepad::Bike)y=0;
          else{
            bind(Gamepad::LS,K_HORN);
            if(mode==Gamepad::Drive){bind(Gamepad::B,K_V);bind(Gamepad::RB,K_MUSIC);}
            else{bind(Gamepad::B,K_KICK);bind(Gamepad::LB,K_HEEL);bind(Gamepad::RB,K_SHOVE);bind(Gamepad::West,K_MANUAL);}
          }
        }
      }else if(mode==Gamepad::Skate){
        y=layer?left.y:rt>0||lt>0?rt-lt:left.y;
        if(!layer){bind(Gamepad::B,K_KICK);bind(Gamepad::LB,K_HEEL);bind(Gamepad::RB,K_SHOVE);bind(Gamepad::LS,K_MANUAL);}
      }else{
        y=left.y;
        if(!layer){
          if(tapped(Gamepad::LS))sprint=!sprint;
          if(x*x+y*y<.02f&&!on(Gamepad::LS))sprint=false;
          out[K_MANUAL]=sprint||on(Gamepad::LS);
          bind(Gamepad::B,K_X);
          if(mode==Gamepad::Train||mode==Gamepad::Walk){
            bind(Gamepad::RT,K_FIRE);bind(Gamepad::LT,K_AIM);
            if(mode==Gamepad::Train){
              out[K_ENTER]=false;bind(Gamepad::Y,K_RESET);bind(Gamepad::RS,K_V);bind(Gamepad::South,K_HELP);
              if(tapped(Gamepad::LB))front.wheel+=1;
              if(tapped(Gamepad::RB))front.wheel-=1;
            }else if(tapped(Gamepad::LB)||tapped(Gamepad::RB)){
              int d=tapped(Gamepad::RB)?1:WP_N-1;
              for(int i=1;i<WP_N;++i){
                int n=(hero.weapon+i*d)%WP_N;
                if(hero.has[n]){pulse(Key(K_1+n));break;}
              }
            }
          }
        }
      }
    }
    if(camera&&focus){
      const float speed=std::max(.10f,front.speed);
      float rate=dt*std::clamp(sqrtf(speed/MouseSpeed::USUAL),.45f,2.4f)/MouseSpeed::turn(speed);
      if(out[K_AIM])rate*=.53f;
      in.mx+=right.x*3.86f*rate;
      in.my-=right.y*2.83f*rate;
    }
    out[K_LEFT]|=x<-.045f;out[K_RIGHT]|=x>.045f;out[K_UP]|=y>.045f;out[K_DOWN]|=y<-.045f;
    if(mode!=Gamepad::Air)in.padPitch=0;
    bool kb[K_COUNT]={};
    for(int i=0;i<SRC_N;++i)if(held.on[i]&&!held.typing[i]){
      int k=mapKey(i);if(k>=0)kb[k]=true;
    }
    for(int i=0;i<K_COUNT;++i){
      if(!out[i]&&!held.pad[i])continue;
      if(reset&&held.pad[i]&&!kb[i])in.hit[i]=false;
      if(out[i]&&!held.pad[i]&&!kb[i])pulse(Key(i));
      in.down[i]=kb[i]||out[i];
      held.pad[i]=out[i];
    }
    in.padX=kb[K_RIGHT]||kb[K_LEFT]?0:x;
    in.padY=kb[K_UP]||kb[K_DOWN]?0:y;
    if(fresh||fabsf(x)+fabsf(y)>.05f)in.any=true;
  }
};


// Deliberately separate from Hud::live: also works in the phone, on
// chapter cards and on the title screen, without changing keyboard art.
static void padHints(GLuint fb,int w,int h){
  if(!Gamepad::connected||Chrome::panel.open)return;
  using namespace Gamepad;
  const auto screen=PadDriver::context();
  const bool phone=screen==Gamepad::Phone&&IFone::phone.raised&&IFone::phone.os.ready();
  const bool menu=screen==Gamepad::Nav&&front.page==Front::HOME;
  const bool layer=modifier&&game.mode==Game::PLAY&&screen==mode;
  if(!phone&&!menu&&!layer)return;
  ink.begin(fb,w,h);
  auto C=[](unsigned n,float a=1.f){return Ink::C(n,a);};
  if(menu){
    float x=ink.W-(front.title?364:197),y=ink.H-36;
    ink.box(x,y-15,166,30,6,C(0x04101e,.94f),C(0x102437,.95f),1,C(0x70e2ff,.44f));
    ink.disc(x+15,y,4.2f,C(0x77facc));
    ink.text(FN_CAPS,13,x+28,y,C(0xc0fcff),"XBOX CONTROLLER");
  }else if(phone){
    const bool tabs=LC::page!=0;
    const float x=22,y=ink.H-(tabs?127:102);
    ink.box(x,y-19,164,tabs?133:108,8,C(0x07121e,.94f),C(0x0b1c2a,.94f),1,C(0x6bbfdc,.59f));
    int n=0;
    for(auto line:{KeyRow{"@LS","Pointer"},KeyRow{"@A","Tap / drag"},KeyRow{"@B","Back"},KeyRow{"@UP","Close phone"}}){
      float z=y+n++*25;
      ink.key(x+12,z,line.k,12);ink.text(FN_BODY,15,x+46,z,C(0xf6f7fd),line.d);
    }
    if(tabs){
      float z=y+n*25;
      float after=x+12+ink.keys(x+12,z,"@LB @RB",12);
      ink.text(FN_BODY,15,after+9,z,C(0xf6f7fd),"Switch tab");
    }
  }else{
    std::vector<KeyRow> binds={{"@X","Music"},{"@B","Replay"},{"@Y","Reset"},{"@LS","Look back"}};
    if(screen==Gamepad::Walk){binds.push_back({"@RT","Kick"});binds.push_back({"@LT","Lock on"});}
    if(screen==Gamepad::Drive)binds.push_back({"@RS","Photo"});
    if(screen==Gamepad::Drive||screen==Gamepad::Walk)binds.push_back({"@A","Livewire"});
    if(screen==Gamepad::Walk){binds.push_back({"@LB","Trace scan"});binds.push_back({"@RB","Reflex"});}
    if(screen==Gamepad::Skate||screen==Gamepad::Bike){
      binds={{"@A","Tre / Superman"},{"@LB","Hardflip / Can-can"},{"@LT","Impossible / No-hander"},{"@RT","Indy / Cliffhanger"},{"@RB","Method / Lazyboy"},{"@Y","Reset"}};
    }
    const float x=ink.W-262,y=ink.H*.32f;
    ink.box(x,y,238,49+binds.size()*30,7,C(0x06121e,.95f),C(0x0d1d32,.94f),1,C(0x67eefb,.5f));
    ink.text(FN_CAPS,14,x+17,y+20,C(0x6ff7f8),"HOLD VIEW    /    SHORTCUTS");
    int n=0;for(auto q:binds){
      float yy=y+49+n++*30;
      ink.key(x+14,yy,q.k,13);ink.fit(FN_BODY,16,x+59,yy,C(0xf9f8f2),q.d,164);
    }
  }
  ink.flush();
}


struct Window {
  PadDriver driver;
  Held held;
  Pacer pace;
  Line line;
  DesktopOutput output;
  bool quit = false, ready = false, fresh = true, grabbed = false, busy = false, menus = true;  // as in the Cocoa window
  int pw = 1, ph = 1;
  double touched = 0;
  bool hidden = false;
  void grab(bool on) {
    grabbed = on;
    plat::grab(on);
  }
  bool inside(float x, float y, float edge) const { return x >= edge && y >= 0 && x < pw - edge && y < ph - edge; }
  // The player has gone elsewhere: nothing stays pressed, the pointer is free and the street waits.
  void away() {
    if (ready && game.mode == Game::REPLAY) game.endReplay();
    driver=PadDriver{};Gamepad::modifier=false;
    held.none(game.in);
    front.press = front.click = front.moved = false;
    front.wheel = 0;
    grab(false);
    if (ready && game.mode == Game::PLAY) {
      speechBus::freeze(true);
      game.mode = Game::PAUSE;
      front.openPause();
    }
  }
  // ALT F4 in the middle of the game is asked for twice; the mouse and the taskbar are taken at their word.
  bool sure(bool keys) {
    if (!keys || !ready || (game.mode != Game::PLAY && game.mode != Game::REPLAY)) return true;
    if (game.mode == Game::REPLAY) game.endReplay();
    away();
    front.sel = (int)front.items().size() - 1;
    front.asked = true;
    return false;
  }
  void leave() {
    static bool done = false;
    if (done) return;
    done = true;
    saves.quit();
    under::stop();
    grab(false);
    output.close();
    plat::hide();
    speechBus::reset();
    snd.stop();
    R.stopWalls();
    W.shut();
  }
  void event(const plat::Event &e) {
    using plat::Do;
    Input &in = game.in;
    if (e.what == Do::PLACE) {
      fresh = true;
      return;
    }
    if (e.what == Do::TICK) {
      if (ready) picture();
      return;
    }
    if (e.what == Do::LAYOUT) return plat::labels(ink.label);
    if (e.what == Do::RELEASE) {
      held.set(SRC_LEFT, false, in);
      held.set(SRC_RIGHT, false, in);
      return;
    }
    if (e.what == Do::AWAY) return away();
    if (e.what == Do::CLOSE) {
      if (e.again)
        leave();  // Windows is shutting down and will not wait for the loop
      else
        quit |= sure(e.down);
      return;
    }
    touched = plat::now();
    if (!ready) return;
    const float s = plat::dots();
    switch (e.what) {
      case Do::KEY:
        // Win32 shares VK_RETURN. The first press of the other Enter can carry
        // the repeat flag. Held still filters repeats by physical key.
        if (!e.down || !e.again || (e.code == 36 && held.on[76]) || (e.code == 76 && held.on[36]))
          held.set(e.code, e.down, in);
        return;
      case Do::TEXT:
        if (IFone::takingKeys()) IFone::text((int)e.x, phoneKey(e.code), e.again);
        return;
      case Do::MODS:
        held.set(SRC_SHIFT, e.down, in);
        held.set(SRC_CTRL, e.again, in);
        return;
      case Do::TURN:
        in.mx += e.x;
        in.my += e.y;
        return;
      default:
        break;
    }
    const bool button = e.what == Do::BUTTON, left = button && e.code == 0;
    if (button && !e.down) held.set(left ? SRC_LEFT : SRC_RIGHT, false, in);
    if(game.mode==Game::PLAY&&LC::sms.shown&&!game.photo.on&&!LC::scene){
      if(!grabbed&&pw>0&&ph>0&&(e.what==Do::POINT||(left&&e.down))){
        if(LC::sms.point(e.x/pw,e.y/ph,left&&e.down)&&left&&e.down)return;
      }else if(grabbed&&button&&e.down&&in.down[K_SMS]){
        if(left)LC::sms.press=true;
        return;
      }
    }
    if (e.what == Do::WHEEL && game.mode == Game::PLAY && under::run.on()) front.wheel += e.y;  // the next gun
    if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
      if (e.what == Do::WHEEL)
        front.wheel += e.y;
      else
        front.point(e.x / pw, e.y / ph);
      if (left && e.down) front.press = inside(e.x, e.y, 0);
      if (left && !e.down) {
        front.click = front.press;
        front.press = false;
      }
      return;
    }  // the menus and the map follow the pointer
    if (!button || !e.down) return;
    if (left && !grabbed) {
      if (game.mode == Game::PLAY && inside(e.x, e.y, plat::full() ? 0 : 6 * s)) grab(true);  // the first click only takes hold of the mouse
    } else if (grabbed)
      held.set(left ? SRC_LEFT : SRC_RIGHT, true, in);
  }
  // Follows the size of the window and the beat of its screen.
  void place() {
    int w, h;
    plat::size(w, h);
    if (w < 1 || h < 1) return;  // minimized
    if (!fresh && w == pw && h == ph) return;
    fresh = false;
    pw = w;
    ph = h;
    pace.screen(plat::hertz());
    R.budget = (float)std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82));
    R.beat = (float)(1000 / pace.hz * (pace.hz > 90 ? 2 : 1));
  }
  int asked = 0;
  void show() {
    if (const double t = plat::now(), h = pace.hold(t); h > 0) {
      glFlush();
      waitUntil(t + h, plat::now, plat::nap);
    }
    const bool swapped = !output.present();
    if (swapped) plat::swap();
    line.put(swapped);
    line.rest();
    double t, hz;
    if ((pace.sure < 60 || ++asked % 4 == 0) && plat::beat(t, hz) && fabs(hz - pace.rate) < .015 * pace.rate) pace.page(t);
    const double a = plat::now();
    waitUntil(a + pace.idle(a), plat::now, plat::nap);
  }
  void picture() {
    if (busy) return;
    busy = true;
    const double t0 = plat::now();
    const float dt = pace.step(t0);
    place();
    const auto sample=Gamepad::read(t0);
    if(sample.keys||sample.rt>30||sample.lt>30||abs(sample.lx)>8200||abs(sample.ly)>8200)touched=t0;
    driver.step(held,sample,std::min(dt,.05f),plat::active()&&plat::seen());
    const GLuint drawTarget=output.begin(*this);
    game.frame(dt,drawTarget,pw,ph,R.sceneScale(pw,ph));
    padHints(drawTarget,pw,ph);
    R.own = (float)(plat::now() - t0) * 1000;
    pace.cost(std::max(R.own, R.gpuMs));
    pace.took(R.own * .001, R.gpuMs * .001);
    show();
    busy = false;
  }
  void loading(float k) {
    plat::pump();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    plat::swap();
    if (quit) {
      leave();
      exit(0);
    }
  }
  static void onEvent(const plat::Event &e);
  void run() {
    const std::string dir = Saves::folder();
    if (!dir.empty()) {
      _wmkdir(plat::utf16(dir.c_str()).c_str());
      plat::logTo((dir + "/log.txt").c_str());
    }
    plat::open("HALCYON  /  Last Call - LIVEWIRE", onEvent);
    if (!getenv("GRIDLOCK_CHECK_ANCHORS")) plat::show();
    plat::labels(ink.label);
    saves.boot();
    game.init([this](float k) { loading(k); });
    if (getenv("GRIDLOCK_CHECK_ANCHORS")) { hAudit(); fflush(stderr); std::_Exit(hIssues?2:0); }
    game.warm(0, pw, ph, 1, [this](float k) { loading(.95f + .05f * k); });
    game.in = Input();
    held.none(game.in);
    ready = true;
    picture();
    snd.start();
    while (!quit && !front.quit) {
      plat::pump();
      if (quit || front.quit) break;
      const bool m0 = menus;
      menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
      if (menus)
        grab(false);
      else if (m0) {
        front.press = false;
        int x, y;
        if (plat::active() && plat::pointer(x, y)) grab(true);
      }
      if (menus != m0) plat::labels(ink.label);  // back in the street the mouse looks around again
      const bool here = plat::active(), see = plat::seen();
      ears.away = !here || !see;
      if (!here) away();
      R.dozing = !see || !here || (game.mode == Game::PAUSE && plat::now() - touched > 15);
      if (see) {
        hidden = false;
        if (R.dozing) plat::nap(.04);
        picture();
      } else {
        if (!hidden) {
          hidden = true;
          away();
          snd.post.silence();
          pace.last = 0;
        }
        plat::nap(.05);
      }
    }
    leave();
  }
};
static Window window;
void Window::onEvent(const plat::Event &e) { window.event(e); }

int runEdition() {
  window.run();
  return transitReboot ? 42 : 0;
}
#elif defined(__linux__)
// ---- X11 + GLX window and input layer (Linux) ------------------------------
static double now() {
  static const auto t0 = std::chrono::steady_clock::now();
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}

typedef GLXContext (*glXCreateContextAttribsARBProc)(Display *, GLXFBConfig, GLXContext, Bool, const int *);
typedef void (*glXSwapIntervalEXTProc)(Display *, GLXDrawable, int);
typedef int (*glXSwapIntervalMESAProc)(unsigned int);
typedef Bool (*glXGetSyncValuesOMLProc)(Display *, GLXDrawable, int64_t *, int64_t *, int64_t *);

struct Window {
  Display *dpy = nullptr;
  X11Window win = 0;
  GLXContext ctx = nullptr;
  Colormap cmap = 0;
  X11Cursor blankCursor = 0;
  Atom wmDelete = 0, wmState = 0, wmFull = 0;
  Held held;
  Pacer pace;
  Line line;
  DesktopOutput output;
  bool quit = false, ready = false, fresh = true, grabbed = false, busy = false, menus = true;
  bool isFocused = false, mapped = false, f11Held = false;
  unsigned long warpSerial = 0;
  bool resetWarp = false, far = false;  // far: the pointer has come a good way from the middle
  int physical[256] = {}, xkbBase = -1;
  int pw = 1280, ph = 720, lastMx = 0, lastMy = 0, warpX = 0, warpY = 0, midX = 0, midY = 0;
  int winX = 0, winY = 0;                                          // where the window begins on the screen
  int endL = 0, endT = 0, endR = 1 << 30, endB = 1 << 30;  // what the pointer has found to be the end of the screen, inside the window
  unsigned rootW = 1, rootH = 1;
  double touched = 0, movedT = 0, stillT = 0;  // movedT: when the pointer moved last; stillT: until then it is not the hand that moves it

  // Key positions keep movement and number shortcuts reachable on non-US layouts.
  // The text on the key is used for the hints, as on the Mac.
  // The names of the keys tell the places. Not from XkbGetKeyboard(): Xwayland, the X server of every Wayland desktop, has no answer to that.
  void keyboard() {
    static const char *const rows[] = {"1234567890-=", "qwertyuiop[]", "asdfghjkl;'", "zxcvbnm,./"};
    static const int code[][12] = {{18,19,20,21,23,22,26,28,25,29,27,24}, {12,13,14,15,17,16,32,34,31,35,33,30},
                                   {0,1,2,3,5,4,38,40,37,41,39}, {6,7,8,9,11,45,46,43,47,44}};
    char cap[27] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    bool latin = false;  // a Greek, Hebrew or Russian keyboard has the Latin letters printed as well
    std::fill_n(physical, 256, -1);
    static const std::pair<const char *, int> single[] = {{"TLDE", 50}, {"BKSL", 42}, {"SPCE", 49}};
    static const int pc[] = {10, 24, 38, 52};  // where the rows begin on every PC, for a server without names
    XkbDescPtr kb = XkbGetMap(dpy, 0, XkbUseCoreKbd);
    const bool names = kb && XkbGetNames(dpy, XkbKeyNamesMask, kb) == Success && kb->names && kb->names->keys;
    XkbStateRec state{};
    int group = XkbGetState(dpy, XkbUseCoreKbd, &state) == Success ? state.group : 0;
    int first, last;
    XDisplayKeycodes(dpy, &first, &last);
    // The caps are those of the layout in use, or else of the first one with Latin letters: a French keyboard with Arabic on it is still a French one.
    auto has = [&](int g) {
      int n = 0;
      for (int k = first; k <= last; ++k) {
        const KeySym s = XkbKeycodeToKeysym(dpy, (KeyCode)k, g, 0);
        n += s >= XK_a && s <= XK_z;
      }
      return n > 12;
    };
    int shown = group;
    for (int g = 0; g < 4 && !has(shown); g++) shown = g;
    for (int k = first; k <= last && k < 256; ++k) {
      KeySym sym = XkbKeycodeToKeysym(dpy, (KeyCode)k, group, 0);
      if (group && sym == NoSymbol) sym = XkbKeycodeToKeysym(dpy, (KeyCode)k, 0, 0);
      int r = -1, i = 0;
      if (names && k >= kb->min_key_code && k <= kb->max_key_code) {
        const char *n = kb->names->keys[k].name;
        for (auto &q : single)
          if (!memcmp(n, q.first, 4)) physical[k] = q.second;
        if (physical[k] >= 0) continue;
        if (n[0] == 'A') r = 'E' - n[1], i = (n[2] - '0') * 10 + n[3] - '1';
      } else if (!names) {
        if (k == 49 || k == 51) { physical[k] = k == 49 ? 50 : 42; continue; }
        for (int q = 0; q < 4; q++)
          if (k >= pc[q] && k < pc[q] + 12) r = q, i = k - pc[q];
      }
      if (r >= 0 && r < 4 && i >= 0 && i < (int)strlen(rows[r])) {
        physical[k] = code[r][i];
        const char letter = rows[r][i];
        sym = XkbKeycodeToKeysym(dpy, (KeyCode)k, shown, 0);
        if (letter >= 'a' && letter <= 'z' && sym > 32 && sym < 127) {
          cap[letter - 'a'] = (char)toupper((int)sym);
          latin |= isalpha((int)sym) != 0;
        }
        continue;
      }
      switch (sym) {
        case XK_F2: physical[k] = 120; break;
        case XK_F3: physical[k] = 99; break;
        case XK_BackSpace: physical[k] = 51; break;
        case XK_grave: physical[k] = 50; break;
        case XK_backslash: physical[k] = 42; break;
        case XK_Up: physical[k] = 126; break;
        case XK_Down: physical[k] = 125; break;
        case XK_Left: physical[k] = 123; break;
        case XK_Right: physical[k] = 124; break;
        case XK_space: physical[k] = 49; break;
        case XK_Escape: physical[k] = 53; break;
        case XK_Tab: physical[k] = 48; break;
        case XK_Return: physical[k] = 36; break;
        case XK_KP_Enter: physical[k] = 76; break;
        case XK_Shift_L: physical[k] = SRC_SHIFT; break;
        case XK_Shift_R: physical[k] = SRC_RSHIFT; break;
        case XK_Control_L: physical[k] = SRC_CTRL; break;
        case XK_Control_R: physical[k] = SRC_RCTRL; break;
      }
    }
    if (kb) XkbFreeKeyboard(kb, XkbAllComponentsMask, True);
    for (int i = 0; i < 26; i++) ink.label[i] = latin ? cap[i] : (char)('A' + i);
  }
  // What a press writes, in Unicode, with a 0 behind it. The X server knows the player's layout, Shift, AltGr and Caps Lock, but tells of an accent and of its letter one
  // after the other: the accent waits here. The letter goes without it, and what takes none, like the t in "don't", comes behind the sign.
  KeySym accent = 0;
  const int *writes(XKeyEvent &e) {
    static int out[3];
    auto sign = [](KeySym a) {
      return a == XK_dead_grave ? '`' : a == XK_dead_acute ? '\'' : a == XK_dead_circumflex ? '^' : a == XK_dead_tilde ? '~' : a == XK_dead_diaeresis ? '"' : 0;
    };
    static const int SIGN[][2] = {{0xaa9, 0x2014}, {0xaaa, 0x2013}, {0xad0, '\''}, {0xad1, '\''}, {0xad2, '"'}, {0xad3, '"'}, {0xafe, '"'}, {XK_KP_Equal, '='},
                                  {0x1a2, 0},      {0x1b2, 0},      {0x1b7, 0},    {0x1bd, 0},    {0x1ff, 0}};  // the last ones are accents on their own
    KeySym s = NoSymbol;
    XLookupString(&e, nullptr, 0, &s, nullptr);
    out[0] = out[1] = 0;
    if (IsModifierKey(s) || (e.state & ControlMask)) return out;
    if (s >= XK_dead_grave && s <= 0xfe93) {
      const bool twice = s == accent;
      if (twice) out[0] = sign(s);
      accent = twice ? 0 : s;
      return out;
    }
    int u = s < 0x100 ? s : (s >> 24) == 1 ? s & 0xffffff : s >= 0xffaa && s <= 0xffb9 ? s - 0xff80 : 0;  // the last ones are the keypad
    if ((s >= 0x100 && s < 0x400) || (s >= 0x13bc && s < 0x13bf)) u = *XKeysymToString(s);  // "lstroke" is an l
    if ((s >= 0x400 && s < 0x800) || (s >= 0xc00 && s < 0xf00)) u = 0x400;  // some letter of another alphabet
    for (auto &q : SIGN)
      if (q[0] == (int)s) u = q[1];
    if (!u) return out;
    const int a = sign(accent);
    accent = 0;
    const bool joins = u >= 0x180 || !!strchr(a == '~' ? "aeiouynAEIOUYN" : a == '\'' ? "aeiouycAEIOUYC" : "aeiouyAEIOUY", u);
    if (a && u == ' ') u = a;
    else if (a && !joins) out[0] = a;
    out[out[0] ? 1 : 0] = u;
    return out;
  }
  // The middle of what the screen shows of the window, which begins at (x, y) on it: a pointer can go no further than the screen.
  void middle(int x, int y) {
    winX = x;
    winY = y;
    int l = std::max(endL, -x), t = std::max(endT, -y), r = std::min({pw, (int)rootW - x, endR}), b = std::min({ph, (int)rootH - y, endB});
    if (r - l < 16) l = 0, r = pw;
    if (b - t < 16) t = 0, b = ph;
    midX = (l + r) / 2;
    midY = (t + b) / 2;
    far = abs(lastMx - midX) > (r - l) / 8 || abs(lastMy - midY) > (b - t) / 8;
  }
  void middle() {
    endL = endT = 0;
    endR = endB = 1 << 30;
    int x = 0, y = 0;
    unsigned u = 0;
    X11Window w = 0, root = DefaultRootWindow(dpy);
    XGetGeometry(dpy, root, &w, &x, &y, &rootW, &rootH, &u, &u);
    XTranslateCoordinates(dpy, win, root, 0, 0, &x, &y, &w);
    middle(x, y);
  }
  // Sends the pointer to a place in the window and asks where it has got to. Next to a smaller screen there may be nothing behind its edge: then it stops
  // twice at the same place. A quick hand moves it on between the order and the question, but not twice as far.
  void send(int x, int y) {
    X11Window r = 0, c = 0;
    int a = 0, b = 0, wasX = 0, wasY = 0;
    unsigned u = 0;
    for (int i = 0; i < 2; i++) {
      wasX = warpX;
      wasY = warpY;
      if (i) resetWarp = true;  // what the first try has moved is not the hand
      // The next real event may overtake or replace the synthetic motion at the centre.
      // Use the request serial, so losing that event never freezes mouse look.
      warpSerial = NextRequest(dpy);
      XWarpPointer(dpy, None, win, 0, 0, 0, 0, x, y);
      if (!XQueryPointer(dpy, win, &r, &c, &a, &b, &warpX, &warpY, &u)) warpX = x, warpY = y;
      if (warpX == x && warpY == y) return;
    }
    if (warpX == wasX && warpX < x) endR = warpX + 1;
    if (warpX == wasX && warpX > x) endL = warpX;
    if (warpY == wasY && warpY < y) endB = warpY + 1;
    if (warpY == wasY && warpY > y) endT = warpY;
  }
  void centre(bool reset = false, bool feel = false) {
    resetWarp = reset || feel;
    if (feel) send(lastMx + (lastMx > midX ? 9 : -9), lastMy + (lastMy > midY ? 9 : -9));  // is it an edge that has stopped the hand?
    if (reset)
      for (const int d : {-20, 20}) send(midX + d, midY), send(midX, midY + d);  // is there one right beside the middle?
    for (int i = 0; i < 3; i++) {
      middle(winX, winY);
      send(midX, midY);
      if (warpX == midX && warpY == midY) break;
      resetWarp = true;  // what the first try has moved is not the hand
    }
  }
  void grab(bool on) {
    if (on == grabbed || !dpy || !win) return;
    if (on) {
      if (!mapped || !isFocused ||
          XGrabPointer(dpy, win, True, ButtonPressMask | ButtonReleaseMask | PointerMotionMask, GrabModeAsync, GrabModeAsync,
                       win, blankCursor, CurrentTime) != GrabSuccess) return;
      grabbed = true;
      middle();
      lastMx = midX;
      lastMy = midY;
      centre(true);
    } else {
      grabbed = false;
      warpSerial = 0;
      XUngrabPointer(dpy, CurrentTime);
      XFlush(dpy);
    }
  }
  void toggleFullscreen() {
    XEvent xev{};
    xev.type = ClientMessage;
    xev.xclient.window = win;
    xev.xclient.message_type = wmState;
    xev.xclient.format = 32;
    xev.xclient.data.l[0] = 2;  // _NET_WM_STATE_TOGGLE, including changes made by the window manager
    xev.xclient.data.l[1] = (long)wmFull;
    xev.xclient.data.l[3] = 1;
    XSendEvent(dpy, DefaultRootWindow(dpy), False, SubstructureRedirectMask | SubstructureNotifyMask, &xev);
    XFlush(dpy);
  }
  void away() {
    f11Held = false;
    if (ready && game.mode == Game::REPLAY) game.endReplay();
    held.none(game.in);
    front.press = front.click = front.moved = false;
    front.wheel = 0;
    grab(false);
    if (ready && game.mode == Game::PLAY) {
      speechBus::freeze(true);
      game.mode = Game::PAUSE;
      front.openPause();
    }
  }
  void leave() {
    static bool done = false;
    if (done) return;
    done = true;
    saves.quit();
    under::stop();
    grab(false);
    speechBus::reset();
    snd.stop();
    R.stopWalls();
    W.shut();
    if (dpy) {
      if (ctx) output.close();
      glXMakeCurrent(dpy, None, nullptr);
      if (ctx) glXDestroyContext(dpy, ctx);
      if (blankCursor) XFreeCursor(dpy, blankCursor);
      if (win) XDestroyWindow(dpy, win);
      if (cmap) XFreeColormap(dpy, cmap);
      XCloseDisplay(dpy);
      dpy = nullptr;
    }
  }
  // The icon for the title bar, the taskbar and the window switcher: width, height and the pixels, one size after the other. The largest stays out, all of them
  // have to fit into one message to the X server.
  void showIcon() {
    std::vector<unsigned long> all;
    auto add = [&](const uint64_t *png) {
      cairo_surface_t *s = cairo_image_surface_create_from_png_stream(
          [](void *from, unsigned char *to, unsigned n) {
            const char *&at = *(const char **)from;
            memcpy(to, at, n);
            at += n;
            return CAIRO_STATUS_SUCCESS;
          },
          &png);
      const int w = cairo_image_surface_get_width(s), h = cairo_image_surface_get_height(s);
      if (cairo_surface_status(s) == CAIRO_STATUS_SUCCESS && w <= 128) {
        all.insert(all.end(), {(unsigned long)w, (unsigned long)h});
        for (int y = 0; y < h; y++)
          for (int x = 0; x < w; x++) {
            const uint32_t c = ((const uint32_t *)(cairo_image_surface_get_data(s) + (size_t)y * cairo_image_surface_get_stride(s)))[x], a = c >> 24;
            uint32_t p = a << 24;
            for (int k = 0; k < 24 && a; k += 8) p |= std::min(255u, ((c >> k & 255) * 255 + a / 2) / a) << k;  // Cairo's colours are already dimmed by a
            all.push_back(p);
          }
      }
      cairo_surface_destroy(s);
    };
#define X(size, bytes, ...)                       \
  {                                               \
    static const uint64_t png[] = {__VA_ARGS__}; \
    add(png);                                     \
  }
    ICONS(X)
#undef X
    XChangeProperty(dpy, win, XInternAtom(dpy, "_NET_WM_ICON", False), XA_CARDINAL, 32, PropModeReplace, (const unsigned char *)all.data(), (int)all.size());
  }
  void open() {
#ifdef GRIDLOCK_VULKAN_HDR
    output.xThreads = XInitThreads() != 0;
#endif
    dpy = XOpenDisplay(nullptr);
    if (!dpy) {
      fprintf(stderr, "Failed to open X11 display.\n");
      exit(1);
    }
    int screen = DefaultScreen(dpy);
    const int fbAttribs[] = {
        GLX_X_RENDERABLE, True,
        GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
        GLX_RENDER_TYPE, GLX_RGBA_BIT,
        GLX_X_VISUAL_TYPE, GLX_TRUE_COLOR,
        GLX_RED_SIZE, 8,
        GLX_GREEN_SIZE, 8,
        GLX_BLUE_SIZE, 8,
        GLX_ALPHA_SIZE, 8,
        GLX_DEPTH_SIZE, 24,
        GLX_DOUBLEBUFFER, True,
        None};
    int fbCount = 0;
    GLXFBConfig *fbc = glXChooseFBConfig(dpy, screen, fbAttribs, &fbCount);
    if (!fbc || fbCount <= 0) {
      fprintf(stderr, "No suitable GLX framebuffer config found.\n");
      exit(1);
    }
    GLXFBConfig chosen = fbc[0];
    XVisualInfo *vi = glXGetVisualFromFBConfig(dpy, chosen);
    XFree(fbc);
    if (!vi) {
      fprintf(stderr, "Failed to get XVisualInfo from GLXFBConfig.\n");
      exit(1);
    }

    X11Window root = RootWindow(dpy, vi->screen);
    int sw = DisplayWidth(dpy, screen), sh = DisplayHeight(dpy, screen);
    double h = std::min(std::min(1440.0, sw * 0.92) * 0.5625, sh * 0.9);
    double w = h / 0.5625;
    pw = std::max(640, (int)w);
    ph = std::max(360, (int)h);

    cmap = XCreateColormap(dpy, root, vi->visual, AllocNone);
    XSetWindowAttributes swa{};
    swa.colormap = cmap;
    // The chosen GLX visual may have a different depth from the X root.
    // Even a zero-width border cannot inherit a pixmap of the wrong depth.
    swa.border_pixel = swa.background_pixel = 0;
    swa.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask |
                     PointerMotionMask | StructureNotifyMask | FocusChangeMask;
    win = XCreateWindow(dpy, root, (sw - pw) / 2, (sh - ph) / 2, (unsigned)pw, (unsigned)ph, 0, vi->depth,
                        InputOutput, vi->visual, CWColormap | CWBackPixel | CWBorderPixel | CWEventMask, &swa);
    XFree(vi);

    XStoreName(dpy, win, "Gridlock '02");
    XClassHint name{(char *)"gridlock", (char *)"Gridlock '02"};
    XSetClassHint(dpy, win, &name);
    showIcon();
    XSizeHints hints{};
    hints.flags = PMinSize;
    hints.min_width = 640;
    hints.min_height = 360;
    XSetWMNormalHints(dpy, win, &hints);

    wmDelete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    wmState = XInternAtom(dpy, "_NET_WM_STATE", False);
    wmFull = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", False);
    XSetWMProtocols(dpy, win, &wmDelete, 1);

    Pixmap pm = XCreatePixmap(dpy, win, 1, 1, 1);
    GC gc = XCreateGC(dpy, pm, 0, nullptr);
    XSetForeground(dpy, gc, 0);
    XDrawPoint(dpy, pm, gc, 0, 0);
    XColor dummy{};
    blankCursor = XCreatePixmapCursor(dpy, pm, pm, &dummy, &dummy, 0, 0);
    XFreeGC(dpy, gc);
    XFreePixmap(dpy, pm);

    const char *ext = glXQueryExtensionsString(dpy, screen);
    const std::string extensions = std::string(" ") + (ext ? ext : "") + " ";
    auto supports = [&](const char *name) { return extensions.find(std::string(" ") + name + " ") != std::string::npos; };
    auto createCtx = (glXCreateContextAttribsARBProc)glXGetProcAddressARB((const GLubyte *)"glXCreateContextAttribsARB");
    if (!createCtx || !supports("GLX_ARB_create_context") || !supports("GLX_ARB_create_context_profile")) {
      fprintf(stderr, "glXCreateContextAttribsARB is not available.\n");
      exit(1);
    }
    const int ctxAttribs[] = {
        GLX_CONTEXT_MAJOR_VERSION_ARB, 4,
        GLX_CONTEXT_MINOR_VERSION_ARB, 1,
        GLX_CONTEXT_PROFILE_MASK_ARB, GLX_CONTEXT_CORE_PROFILE_BIT_ARB,
        None};
    // GLX can report an unsupported context asynchronously via an X error.
    XSync(dpy, False);
    static bool failed;
    failed = false;
    auto previous = XSetErrorHandler([](Display *, XErrorEvent *) { failed = true; return 0; });
    ctx = createCtx(dpy, chosen, nullptr, True, ctxAttribs);
    XSync(dpy, False);
    const bool current = !failed && ctx && glXMakeCurrent(dpy, win, ctx);
    XSync(dpy, False);
    XSetErrorHandler(previous);
    if (!current || failed) {
      fprintf(stderr, "Gridlock requires an OpenGL 4.1 core context. Please check the graphics driver.\n");
      exit(1);
    }
    XMapWindow(dpy, win);
    XFlush(dpy);
    if (supports("GLX_EXT_swap_control")) {
      if (auto set = (glXSwapIntervalEXTProc)glXGetProcAddressARB((const GLubyte *)"glXSwapIntervalEXT")) set(dpy, win, 1);
    } else if (supports("GLX_MESA_swap_control")) {
      if (auto set = (glXSwapIntervalMESAProc)glXGetProcAddressARB((const GLubyte *)"glXSwapIntervalMESA")) set(1);
    }
    if (supports("GLX_OML_sync_control")) pages = (glXGetSyncValuesOMLProc)glXGetProcAddressARB((const GLubyte *)"glXGetSyncValuesOML");
    const char *maker = (const char *)glGetString(GL_VENDOR);
    fenceTells = !pages && maker && strstr(maker, "NVIDIA");
    int opcode = 0, error = 0, major = XkbMajorVersion, minor = XkbMinorVersion;
    if (XkbQueryExtension(dpy, &opcode, &xkbBase, &error, &major, &minor))
      XkbSelectEventDetails(dpy, XkbUseCoreKbd, XkbStateNotify, XkbGroupStateMask, XkbGroupStateMask);
    else xkbBase = -1;
    keyboard();
  }
  // Lets go of what the X server does not see pressed any more. A desktop can take the keys for a moment without a word to the window (GNOME's overview, a layout
  // switch, the volume keys), and then nobody tells it that a key has come up.
  double askedT = 0;
  void letGo() {
    askedT = now();
    if (std::none_of(held.on, held.on + SRC_LEFT, [](bool b) { return b; })) return;
    char keys[32];
    bool down[SRC_LEFT] = {};
    XQueryKeymap(dpy, keys);
    for (int k = 0; k < 256; k++)
      if (keys[k / 8] >> k % 8 & 1 && physical[k] >= 0) down[physical[k]] = true;
    for (int c = 0; c < SRC_LEFT; c++)
      if (held.on[c] && !down[c]) held.set(c, false, game.in);
  }
  void pump() {
    while (XPending(dpy) > 0) {
      XEvent ev;
      XNextEvent(dpy, &ev);
      // A presentation child may receive its own map and configure events.
      if ((ev.type == MapNotify || ev.type == UnmapNotify || ev.type == ConfigureNotify) && ev.xany.window != win) continue;
      if (ev.type == ClientMessage && (Atom)ev.xclient.data.l[0] == wmDelete) {
        quit = true;
        continue;
      }
      if (ev.type == MapNotify || ev.type == UnmapNotify) {
        mapped = ev.type == MapNotify;
        if (!mapped) {
          isFocused = false;
          away();
          if (ready) snd.post.silence();
        }
        continue;
      }
      if (ev.type == xkbBase) {
        XkbEvent kb{};
        memcpy(&kb, &ev, sizeof ev);
        if (kb.any.xkb_type == XkbStateNotify) keyboard();
        continue;
      }
      if (ev.type == MappingNotify) {
        XRefreshKeyboardMapping(&ev.xmapping);
        if (ev.xmapping.request != MappingPointer) {
          keyboard();
          letGo();
        }
        continue;
      }
      if (ev.type == ConfigureNotify) {
        if (ev.xconfigure.width != pw || ev.xconfigure.height != ph) {
          pw = std::max(1, ev.xconfigure.width);
          ph = std::max(1, ev.xconfigure.height);
          if (grabbed) {  // the edge of the window has taken the pointer along
            stillT = now() + .15;
            game.in.mx = game.in.my = 0;
            middle();
            centre(true);
          }
          fresh = true;
        }
        continue;
      }
      if (ev.type == FocusIn) {
        isFocused = true;
        continue;
      }
      if (ev.type == FocusOut) {
        isFocused = false;
        away();
        continue;
      }
      touched = now();
      if (!ready) continue;
      Input &in = game.in;
      if (ev.type == KeyPress || ev.type == KeyRelease) {
        if (ev.type == KeyRelease && XPending(dpy) > 0) {
          XEvent nev;
          XPeekEvent(dpy, &nev);
          if (nev.type == KeyPress && nev.xkey.time == ev.xkey.time && nev.xkey.keycode == ev.xkey.keycode) continue;
        }
        bool down = (ev.type == KeyPress);
        KeySym ks = XLookupKeysym(&ev.xkey, 0);
        if (ks == XK_F11) {
          if (down && !f11Held) toggleFullscreen();
          f11Held = down;
          continue;
        }
        int c = ev.xkey.keycode < 256 ? physical[ev.xkey.keycode] : -1;
        const bool again = c >= 0 && held.on[c];
        if (c >= 0) held.set(c, down, in);
        if (!IFone::takingKeys()) accent = 0;
        else if (down)
          for (const int *w = writes(ev.xkey); *w; w++) IFone::text(*w, phoneKey(c), again);
        continue;
      }
      if (ev.type == MotionNotify) {
        if (grabbed) {
          if (resetWarp && warpSerial && ev.xmotion.serial < warpSerial) continue;
          if (warpSerial && ev.xmotion.serial >= warpSerial) {
            lastMx = warpX;
            lastMy = warpY;
            warpSerial = 0;
          }
          const int x = ev.xmotion.x_root - ev.xmotion.x, y = ev.xmotion.y_root - ev.xmotion.y;
          const double t = now();
          if (x != winX || y != winY) {  // the window has moved, and other ends of the screen are near
            stillT = t + .15;
            endL = endT = 0;
            endR = endB = 1 << 30;
          }
          if (ev.xmotion.x != lastMx || ev.xmotion.y != lastMy) movedT = t;
          if (t >= stillT) {
            in.mx += (float)(ev.xmotion.x - lastMx);
            in.my += (float)(ev.xmotion.y - lastMy);
          }
          lastMx = ev.xmotion.x;
          lastMy = ev.xmotion.y;
          middle(x, y);
        } else if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
          front.point((float)ev.xmotion.x / std::max(1, pw), (float)ev.xmotion.y / std::max(1, ph));
        }
        continue;
      }
      if (ev.type == ButtonPress || ev.type == ButtonRelease) {
        bool down = (ev.type == ButtonPress);
        unsigned btn = ev.xbutton.button;
        if (!down) {
          if (btn == Button1) held.set(SRC_LEFT, false, in);
          if (btn == Button3) held.set(SRC_RIGHT, false, in);
        }
        if (down && (btn == Button4 || btn == Button5) && game.mode == Game::PLAY && under::run.on()) front.wheel += btn == Button4 ? 1.f : -1.f;  // the next gun
        if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
          front.point((float)ev.xbutton.x / std::max(1, pw), (float)ev.xbutton.y / std::max(1, ph));
          if (down && btn == Button4) front.wheel += 1.f;
          if (down && btn == Button5) front.wheel -= 1.f;
          if (btn == Button1) {
            if (down)
              front.press = true;
            else {
              front.click = front.press;
              front.press = false;
            }
          }
        } else {
          if (btn == Button1) {
            if (down && !grabbed) {
              if (game.mode == Game::PLAY) grab(true);
            } else {
              held.set(SRC_LEFT, down, in);
            }
          } else if (btn == Button3) {
            if (!down || grabbed) held.set(SRC_RIGHT, down, in);
          }
        }
      }
    }
    if (now() - askedT > .1) letGo();
    // Back to the middle only now and then: each time the pointer loses the fraction of a pixel that a slow hand has just added. When it rests as well:
    // next to a smaller screen there may be an edge close to the middle, and a hand that pulls against it moves nothing.
    const int off = std::max(abs(lastMx - midX), abs(lastMy - midY));
    const bool rests = off > 2 && now() - movedT > (off > 16 ? .1 : .5);
    if (grabbed && !warpSerial && (far || rests)) centre(false, rests);
  }
  void place() {
    if (!fresh) return;
    fresh = false;
    pace.screen(60.0);
    pagesAt = 0;
    R.budget = (float)std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82));
    R.beat = (float)(1000 / pace.hz * (pace.hz > 90 ? 2 : 1));
  }
  // The screen's own clock. Mesa and the X server tell when a page was turned and how many there were. With NVIDIA the swap is a part of what the graphics
  // work off in turn, so the fence behind it opens as the page turns.
  glXGetSyncValuesOMLProc pages = nullptr;
  bool fenceTells = false, swapped = false;
  int asked = 0, strange = 0;
  int64_t pagesAt = 0, swaps = 0;
  double pagesT = 0;
  void look() {
    if (!pages || (pace.busy > .8 * pace.gap() && ++asked % 4)) return;
    int64_t ust = 0, msc = 0, sbc = 0;
    if (!pages(dpy, win, &ust, &msc, &sbc) || ust <= 0) return;
    static const double zero = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count() - now();
    const double t = ust * 1e-6 - zero, a = now();
    if (t > a + .001 || t < a - .1) return;
    if (const int64_t n = msc - pagesAt; pagesAt && n >= 40) {
      const double hz = n / std::max(1e-3, t - pagesT);
      strange = n < 600 && hz > 24 && hz < 500 && fabs(hz - pace.rate) > .01 * pace.rate ? strange + 1 : 0;
      if (strange > 2) pace.screen(hz), strange = 0;
      pagesAt = 0;
    }
    if (!pagesAt) pagesAt = msc, pagesT = t;
    pace.page(t);
    if (swapped && sbc > 0) pace.waiting((int)std::clamp<int64_t>(swaps - sbc, 0, 9));
  }
  void show() {
    const auto nap = [](double s) { usleep((useconds_t)(s * 1e6)); };
    if (const double t = now(), h = pace.hold(t); h > 0) {
      glFlush();
      waitUntil(t + h, now, nap);
    }
    swapped = !output.present();
    if (swapped) glXSwapBuffers(dpy, win), swaps++;
    line.put(swapped);
    if (line.rest() && fenceTells) pace.page(now());
    if (fenceTells && !line.mark[1]) pace.waiting(1);
    look();
    const double a = now(), rest = pace.idle(a);
    if (fenceTells && rest > .001 && line.wait(0, rest - .0005)) pace.page(now());
    waitUntil(a + rest, now, nap);
  }
  void picture() {
    if (busy) return;
    busy = true;
    const double t0 = now();
    const float dt = pace.step(t0);
    place();
    game.frame(dt, output.begin(*this), pw, ph, R.sceneScale(pw, ph));
    R.own = (float)(now() - t0) * 1000;
    pace.cost(std::max(R.own, R.gpuMs));
    pace.took(R.own * .001, R.gpuMs * .001);
    show();
    busy = false;
  }
  void loading(float k) {
    pump();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    glXSwapBuffers(dpy, win);
    swaps++;
    if (quit) {
      leave();
      exit(0);
    }
  }
  void run() {
    open();
    saves.boot();
    game.init([this](float k) { loading(k); });
    if (getenv("GRIDLOCK_CHECK_ANCHORS")) { hAudit(); fflush(stderr); std::_Exit(hIssues?2:0); }
    game.warm(0, pw, ph, 1, [this](float k) { loading(.95f + .05f * k); });
    game.in = Input();
    held.none(game.in);
    ready = true;
    ears.away = !isFocused || !mapped;
    picture();
    snd.start();
    while (!quit && !front.quit) {
      pump();
      const bool m0 = menus;
      menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
      if (menus)
        grab(false);
      else if (m0) {
        front.press = false;
        if (isFocused) grab(true);
      }
      ears.away = !isFocused || !mapped;
      if (quit || front.quit) break;
      if (!mapped) {
        usleep(50000);
        pace.last = 0;
        continue;
      }
      R.dozing = !isFocused || (game.mode == Game::PAUSE && now() - touched > 15);
      if (R.dozing) usleep(40000);
      picture();
    }
    leave();
  }
};
static Window window;

int runEdition() {
  window.run();
  return transitReboot ? 42 : 0;
}
#endif
#endif


} // HAL
