namespace ncpp { namespace GUI { struct GLWindow; } namespace GL { GUI::GLWindow* _glwnd=NULL;

	String getPhysicalDeviceName(VkPhysicalDevice& physDev){ if(physDev==VK_NULL_HANDLE){ return "[NULL]"; }
		VkPhysicalDeviceProperties props = {}; vkGetPhysicalDeviceProperties(physDev, &props); return String(props.deviceName); }
		
	Array<String> getDeviceNames(){ Array<String> devNames; unsigned int devCnt = 0; vkEnumeratePhysicalDevices(g_instance, &devCnt, NULL);
		Array<VkPhysicalDevice> devs(devCnt); vkEnumeratePhysicalDevices(g_instance, &devCnt, devs.data()); 
		for(unsigned int i=0;i<devs.size();i++){ devNames.push(getPhysicalDeviceName(devs[i])); } return devNames; }
		
	String getCurrentGPU(VkPhysicalDevice* physDev){ return getPhysicalDeviceName(*physDev); }
	String getCurrentGPU(){ return getPhysicalDeviceName(g_physDev); }
	const char* GLVersion(){ return "Vulkan -.-"; }
	bool initGL(){ return initVK(); }
	
	// В Vulkan очистка экрана задается через VkClearValue при начале RenderPass
	// void clear(float redf, float greenf, float bluef, float alphaf=1){ glClearColor(redf, greenf, bluef, alphaf); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); }
	// #ifdef USE_EXPERIMENTAL
	// void clear(unsigned int hex=0){ float rgba[4]; HexToRGBf(rgba, hex); clear(rgba[0], rgba[1], rgba[2], rgba[3]); }
	// #endif

	bool createDefSwapChain(VkSwapchainKHR& swapChain, VkFormat& swapFormat, VkExtent2D& swapExtent, VkSurfaceKHR surface, int w, int h, char bmode=2)
	{   if(!GL::g_dev || !GL::g_physDev || !surface){ Except("createDefSwapChain(): Vulkan device, physical device or surface is not initialized!\n"); return false; }
		VkSurfaceCapabilitiesKHR caps = {}; vkGetPhysicalDeviceSurfaceCapabilitiesKHR(GL::g_physDev, surface, &caps); // Возможности поверхности (размеры, число изображений, альфа)

		uint32_t formatCount = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(GL::g_physDev, surface, &formatCount, NULL); // Выбор формата пикселей и цветового пространства
		if(formatCount == 0){ Except("createDefSwapChain(): No surface formats found!\n"); return false; }
		Array<VkSurfaceFormatKHR> formats(formatCount); vkGetPhysicalDeviceSurfaceFormatsKHR(GL::g_physDev, surface, &formatCount, formats.data());

		VkSurfaceFormatKHR chosenFormat = formats[0];
		for(uint32_t i = 0; i < formatCount; ++i){
			if(formats[i].format == VK_FORMAT_B8G8R8A8_SRGB && formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR){
				chosenFormat = formats[i]; break; } }
		
		uint32_t presentModeCount = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(GL::g_physDev, surface, &presentModeCount, NULL); // Выбор режима презентации (с учётом bmode: 1 = FIFO, >1 = MAILBOX при наличии)
		Array<VkPresentModeKHR> presentModes(presentModeCount); vkGetPhysicalDeviceSurfacePresentModesKHR(GL::g_physDev, surface, &presentModeCount, presentModes.data());

		VkPresentModeKHR chosenPresentMode = VK_PRESENT_MODE_FIFO_KHR; // Гарантирован по стандарту Vulkan
		if(bmode > 1){
			for(uint32_t i = 0; i < presentModeCount; ++i){
				if(presentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR){ chosenPresentMode = VK_PRESENT_MODE_MAILBOX_KHR; break; } } }

		VkExtent2D extent = caps.currentExtent; // Определение Extent (размера области обмена)
		if(extent.width == UINT_MAX){ extent.width = w; extent.height = h;
			if(extent.width < caps.minImageExtent.width) extent.width = caps.minImageExtent.width;
			if(extent.width > caps.maxImageExtent.width) extent.width = caps.maxImageExtent.width;
			if(extent.height < caps.minImageExtent.height) extent.height = caps.minImageExtent.height;
			if(extent.height > caps.maxImageExtent.height) extent.height = caps.maxImageExtent.height; }

		// 5. Количество изображений в Swapchain
		uint32_t imageCount = caps.minImageCount+1; if(bmode <= 1) imageCount = caps.minImageCount;
		if(caps.maxImageCount > 0 && imageCount > caps.maxImageCount){ imageCount = caps.maxImageCount; }

		VkSwapchainKHR oldSwapChain = swapChain; // Создание VkSwapchainKHR
		VkSwapchainCreateInfoKHR createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		createInfo.surface = surface;
		createInfo.minImageCount = imageCount;
		createInfo.imageFormat = chosenFormat.format;
		createInfo.imageColorSpace = chosenFormat.colorSpace;
		createInfo.imageExtent = extent;
		createInfo.imageArrayLayers = 1;
		createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE; // Для минимального треугольника на одной очереди
		createInfo.queueFamilyIndexCount = 0;
		createInfo.pQueueFamilyIndices = NULL;
		createInfo.preTransform = caps.currentTransform;
		createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		createInfo.presentMode = chosenPresentMode;
		createInfo.clipped = VK_TRUE;
		createInfo.oldSwapchain = oldSwapChain;

		VkSwapchainKHR newSwapChain = VK_NULL_HANDLE;
		if(vkCreateSwapchainKHR(GL::g_dev, &createInfo, NULL, &newSwapChain) != VK_SUCCESS){ Except("createDefSwapChain(): Failed to create Vulkan Swapchain!\n"); return false; }
		if(oldSwapChain != VK_NULL_HANDLE){ vkDestroySwapchainKHR(GL::g_dev, oldSwapChain, NULL); }
		swapChain = newSwapChain; swapFormat = chosenFormat.format; swapExtent = extent; return true; }
		
	void getDefVkImages(Array<VkImage>& swapImages, VkSwapchainKHR swapChain){ // Получение VkImage из Swapchain
		uint32_t actualCount = 0; vkGetSwapchainImagesKHR(GL::g_dev, swapChain, &actualCount, NULL);
		swapImages.resize(actualCount); vkGetSwapchainImagesKHR(GL::g_dev, swapChain, &actualCount, swapImages.data()); }
		
	VkImageView createDefImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlags, unsigned int mipLevels=1){	
		if(!GL::g_dev){ Except("createDefImageView(): Vulkan device is not initialized!\n"); return VK_NULL_HANDLE; }
		if(image == VK_NULL_HANDLE){ Except("createDefImageView(): image is VK_NULL_HANDLE!\n"); return VK_NULL_HANDLE; }

		VkImageViewCreateInfo viewInfo = {}; viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		viewInfo.image = image; viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D; viewInfo.format = format;

		viewInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY; viewInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
		viewInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY; viewInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

		viewInfo.subresourceRange.aspectMask = aspectFlags;
		viewInfo.subresourceRange.baseMipLevel = 0;
		viewInfo.subresourceRange.levelCount = (mipLevels>0)?mipLevels:1;
		viewInfo.subresourceRange.baseArrayLayer = 0;
		viewInfo.subresourceRange.layerCount = 1;

		VkImageView imageView = VK_NULL_HANDLE;
		if(vkCreateImageView(GL::g_dev, &viewInfo, NULL, &imageView) != VK_SUCCESS){ Except("createDefImageView(): Failed to create Vulkan ImageView!\n"); return VK_NULL_HANDLE; }
		return imageView; }
		
	VkRenderPass createDefRenderPass(VkFormat colorFormat){ if(!GL::g_dev){ Except("createDefRenderPass(): Vulkan device is not initialized!\n"); return VK_NULL_HANDLE; }
		if(colorFormat == VK_FORMAT_UNDEFINED){ Except("createDefRenderPass(): colorFormat is VK_FORMAT_UNDEFINED!\n"); return VK_NULL_HANDLE; }

		VkAttachmentDescription colorAttachment = {};
		colorAttachment.format         = colorFormat;
		colorAttachment.samples        = VK_SAMPLE_COUNT_1_BIT;
		colorAttachment.loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
		colorAttachment.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
		colorAttachment.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		colorAttachment.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
		colorAttachment.finalLayout    = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

		VkAttachmentReference colorAttachmentRef = {};
		colorAttachmentRef.attachment = 0;
		colorAttachmentRef.layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		VkSubpassDescription subpass = {};
		subpass.pipelineBindPoint    = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments    = &colorAttachmentRef;

		VkSubpassDependency dependency = {};
		dependency.srcSubpass    = VK_SUBPASS_EXTERNAL;
		dependency.dstSubpass    = 0;
		dependency.srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dependency.srcAccessMask = 0;
		dependency.dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

		VkRenderPassCreateInfo renderPassInfo = {};
		renderPassInfo.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		renderPassInfo.attachmentCount = 1;
		renderPassInfo.pAttachments    = &colorAttachment;
		renderPassInfo.subpassCount    = 1;
		renderPassInfo.pSubpasses      = &subpass;
		renderPassInfo.dependencyCount = 1;
		renderPassInfo.pDependencies   = &dependency;

		VkRenderPass renderPass = VK_NULL_HANDLE;
		if(vkCreateRenderPass(GL::g_dev, &renderPassInfo, NULL, &renderPass) != VK_SUCCESS){ Except("createDefRenderPass(): Failed to create Vulkan RenderPass!\n"); return VK_NULL_HANDLE; }
		return renderPass; }
	
	VkFramebuffer createDefFrameBuffer(VkRenderPass renderPass, VkImageView colorView, VkExtent2D extent){
		if(!GL::g_dev){ Except("createDefFrameBuffer(): Vulkan device is not initialized!\n"); return VK_NULL_HANDLE; }
		if(renderPass == VK_NULL_HANDLE){ Except("createDefFrameBuffer(): renderPass is VK_NULL_HANDLE!\n"); return VK_NULL_HANDLE; }
		if(colorView == VK_NULL_HANDLE){ Except("createDefFrameBuffer(): colorView is VK_NULL_HANDLE!\n"); return VK_NULL_HANDLE; }
		if(extent.width == 0 || extent.height == 0){ Except("createDefFrameBuffer(): extent width or height is 0!\n"); return VK_NULL_HANDLE; }

		VkImageView attachments[] = { colorView };
		
		VkFramebufferCreateInfo fbInfo = {};
		fbInfo.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		fbInfo.renderPass      = renderPass;
		fbInfo.attachmentCount = 1;
		fbInfo.pAttachments    = attachments;
		fbInfo.width = extent.width; fbInfo.height = extent.height;
		fbInfo.layers          = 1;

		VkFramebuffer framebuffer = VK_NULL_HANDLE; 
		if(vkCreateFramebuffer(GL::g_dev, &fbInfo, NULL, &framebuffer) != VK_SUCCESS){ Except("createDefFrameBuffer(): Failed to create Vulkan Framebuffer!\n"); return VK_NULL_HANDLE; }
		return framebuffer; }
	
} }

namespace ncpp { namespace GUI {
	struct GLWindow : Window { //struct ChainData { VkImage image, VkImageView view, VkFramebuffer fbuff };
		VkSurfaceKHR surface; unsigned int imageIndex;
		VkSwapchainKHR swapChain; VkFormat swapFormat; VkExtent2D swapExtent; //Swapchain
		Array<VkImage> swapImages; Array<VkImageView> swapViews; //ImageView
		VkRenderPass renderPass; Array<VkFramebuffer> swapBuffs; //Framebuffer
		//VkCommandPool cmdPool; VkCommandBuffer cmdBuff;
		//VkSemaphore imageAvailableSemaphore; VkSemaphore renderFinishedSemaphore; VkFence inFlightFence;
		char bmode; float aspect;
		
		GLWindow() : Window(), surface(NULL), swapChain(NULL){}
		GLWindow(App* app1, const char* name = "", int x = DEF_HWND_X, int y = DEF_HWND_Y, unsigned int width = DEF_HWND_WIDTH, unsigned int height = DEF_HWND_HEIGHT) 
			: Window(app1, name, x, y, width, height), surface(NULL), swapChain(NULL){ createGLContext(); }
		GLWindow(const char* name, int x = DEF_HWND_X, int y = DEF_HWND_Y, unsigned int width = DEF_HWND_WIDTH, unsigned int height = DEF_HWND_HEIGHT) 
			: Window(name, x, y, width, height), surface(NULL), swapChain(NULL){ createGLContext(); }

		~GLWindow(){ destroyGLContext(); }
			
		bool createImageViews(){ swapViews.resize(swapImages.size()); 
			for(size_t i=0;i<swapImages.size();i++){ swapViews[i]=GL::createDefImageView(swapImages[i], swapFormat, VK_IMAGE_ASPECT_COLOR_BIT); 
				if(swapViews[i]==VK_NULL_HANDLE) return false; } return true; }
				
		bool createFramebuffers(){ swapBuffs.resize(swapImages.size()); 
			for(size_t i=0;i<swapImages.size();i++){ swapBuffs[i]=GL::createDefFrameBuffer(renderPass, swapViews[i], swapExtent); 
				if(swapBuffs[i]==VK_NULL_HANDLE) return false; } return true; }
		
		void createGLContext(bool useDoubleBuff = true){ useDoubleBuff?bmode=2:bmode=1;
		#ifdef _WIN32
			VkWin32SurfaceCreateInfoKHR surfaceInfo = {}; surfaceInfo.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
			surfaceInfo.hwnd = wndID; surfaceInfo.hinstance = GetModuleHandle(NULL);
			if(vkCreateWin32SurfaceKHR(GL::g_instance, &surfaceInfo, NULL, &surface) != VK_SUCCESS){ Except("Failed to create Win32 Vulkan Surface!\n"); return; }
		#elif USE_WAYLAND
			VkWaylandSurfaceCreateInfoKHR surfaceInfo = {}; surfaceInfo.sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR;
			//surfaceInfo.display = app->wl_display; // Укажите ваш wl_display*
			//surfaceInfo.surface = (wl_surface*)wndID; // Укажите ваш wl_surface*
			if(vkCreateWaylandSurfaceKHR(GL::g_instance, &surfaceInfo, NULL, &surface) != VK_SUCCESS){ Except("Failed to create Wayland Vulkan Surface!\n"); return; }
		#else //X11
			VkXlibSurfaceCreateInfoKHR surfaceInfo = {}; surfaceInfo.sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
			surfaceInfo.dpy = app->display; surfaceInfo.window = wndID;
			if(vkCreateXlibSurfaceKHR(GL::g_instance, &surfaceInfo, NULL, &surface) != VK_SUCCESS){ Except("Failed to create Xlib Vulkan Surface!\n"); return; }
		#endif
			int w = 0, h = 0; getSize(w, h); 
			GL::createDefSwapChain(swapChain, swapFormat, swapExtent, surface, w, h, bmode); GL::getDefVkImages(swapImages, swapChain); imageIndex = 0;
			createImageViews(); 
			renderPass = GL::createDefRenderPass(swapFormat);
			createFramebuffers();
		}

		void destroyGLContext(){ if(GL::g_instance&&surface){ vkDestroySurfaceKHR(GL::g_instance, surface, NULL); surface = VK_NULL_HANDLE; } }

		bool setContext(){ if(!GL::g_dev){ Except("setContext(): Vulkan device not created\n"); return false; } GL::_glwnd=this; return true; }
		void resetContext(){ setContext(); } // Заглушка для совместимости с интерфейсом OpenGL
				
		void swapBuffers(){ if (!GL::g_dev || !swapChain) return;
			VkPresentInfoKHR presentInfo = {};
			presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
			presentInfo.waitSemaphoreCount = 0;
			presentInfo.pWaitSemaphores = NULL;
			presentInfo.swapchainCount = 1;
			presentInfo.pSwapchains = &swapChain;
			presentInfo.pImageIndices = &imageIndex;
			vkQueuePresentKHR(GL::g_queue, &presentInfo); }

		bool hasContext(){ return (GL::g_dev != NULL)&&_glwnd==this; }
		void draw(){ if(bmode <= 1){ if(GL::g_dev) vkDeviceWaitIdle(GL::g_dev); }else{ swapBuffers(); } }
		
		//recreateSwapchain?
		void recalcWndSize(){ int w=0, h=0; getSize(w, h); aspect = (float)w/h;
			// В Vulkan вместо glViewport подменяются динамические состояния в командном буфере, 
			// но сигнатура метода сохранена полностью.
		}
#if __cplusplus >= 201103L
		GLWindow(GLWindow&& tmp) noexcept { wndID = 0; move(*this, tmp); }
		GLWindow& operator=(GLWindow&& tmp) noexcept { move(*this, tmp); return *this; }
		GLWindow(const GLWindow&) = delete; 
		GLWindow& operator=(const GLWindow&) = delete;
		GLWindow& steal(GLWindow& tmp) { move(*this, tmp); return *this; }
		GLWindow& steal(GLWindow&& tmp) { move(*this, tmp); return *this; }
		friend void move(GLWindow& dst, GLWindow&& tmp) { move(dst, (GLWindow&)tmp); }
#else
		private: GLWindow(const GLWindow&); GLWindow& operator=(const GLWindow&); public:
		GLWindow& steal(const GLWindow& victim) { move(*this, (GLWindow&)victim); return *this; }
		friend void move(GLWindow& dst, const GLWindow& victim) { move(dst, (GLWindow&)victim); }
#endif
		friend void move(GLWindow& dst, GLWindow& tmp){ if(&dst == &tmp) return; dst.destroyGLContext(); dst.destroy();
			dst.app = tmp.app;
			dst.wndID = tmp.wndID; tmp.wndID = 0;
			dst.surface = tmp.surface; tmp.surface = NULL;
			dst.swapChain = tmp.swapChain; tmp.swapChain = NULL;
			dst.bmode = tmp.bmode;
		}
	};
} }