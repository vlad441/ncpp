
namespace ncpp { namespace GL {
	struct ShaderInfo { VkShaderModule vShader, fShader; VkPipelineLayout pipelineLayout; VkPipeline pipeline;

		ShaderInfo() : vShader(VK_NULL_HANDLE), fShader(VK_NULL_HANDLE), pipelineLayout(VK_NULL_HANDLE), pipeline(VK_NULL_HANDLE){}
		
		// Вспомогательная функция создания Shader Module из байт-кода SPIR-V
		static VkShaderModule createShaderModule(const uint32_t* code, size_t cnt, VkDevice device=GL::g_dev){
			VkShaderModuleCreateInfo createInfo = {}; createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
			createInfo.codeSize = cnt*sizeof(uint32_t); createInfo.pCode = code; 
			
			VkShaderModule shaderModule; 
			if(vkCreateShaderModule(device, &createInfo, NULL, &shaderModule) != VK_SUCCESS){ return VK_NULL_HANDLE; } return shaderModule; }
			
		bool loadVertexSPV(const uint32_t* spv, size_t size, VkDevice device=GL::g_dev){ vShader = createShaderModule(spv, size, device); if(vShader==VK_NULL_HANDLE) return 0; return 1; }
		bool loadFragmentSPV(const uint32_t* spv, size_t size, VkDevice device=GL::g_dev){ fShader = createShaderModule(spv, size, device); if(fShader==VK_NULL_HANDLE) return 0; return 1; }
		
		bool loadSPV(const uint32_t* vShader_spv, size_t vcnt, const uint32_t* fShader_spv, size_t fcnt, VkDevice device=GL::g_dev){
			return loadVertexSPV(vShader_spv, vcnt)&&loadFragmentSPV(fShader_spv, fcnt); }
		
		bool loadSPV(const Array<uint32_t>& vShader_spv, const Array<uint32_t>& fShader_spv, VkDevice device=GL::g_dev){
			return loadSPV(vShader_spv.data(), vShader_spv.size(), fShader_spv.data(), fShader_spv.size(), device); }
		
		bool loadSPVFile(const char* vShader_path, const char* fShader_path, VkDevice device=GL::g_dev){ Array<uint32_t> spv[2]; Buffer raw;
			raw = fs::readFile(vShader_path); spv[0].resize(raw.size()/4); memcpy(spv[0].data(), raw.data(), (raw.size()/4)*4);
			raw = fs::readFile(fShader_path); spv[1].resize(raw.size()/4); memcpy(spv[1].data(), raw.data(), (raw.size()/4)*4);
			return loadSPV(spv[0], spv[1], device); }
			
		bool createPipeline(VkRenderPass renderPass); //{ return createDefGraphicsPipeline(pipelineLayout, pipeline, vShader, fShader, renderPass); }
		
		void destroy(VkDevice device=GL::g_dev){
			if(pipeline){ vkDestroyPipeline(device, pipeline, NULL); pipeline = VK_NULL_HANDLE; }
			if(pipelineLayout){ vkDestroyPipelineLayout(device, pipelineLayout, NULL); pipelineLayout = VK_NULL_HANDLE; }
			if(vShader){ vkDestroyShaderModule(device, vShader, NULL); vShader = VK_NULL_HANDLE; }
			if(fShader){ vkDestroyShaderModule(device, fShader, NULL); fShader = VK_NULL_HANDLE; }
		}
	};

	namespace Shaders { ShaderInfo shDef; //Стандартный шейдер
		// ShaderInfo shDef_sim; //Шейдер-пример
		// ShaderInfo shTexRect; //Шейдер с поддержкой прямоугольной текстуры
		// ShaderInfo shTex; //Шейдер с поддержкой произвольной текстуры
	}
	
	// Пример минимальных скомпилированных SPIR-V шейдеров (простой проброс позиций и цветов)
	// В реальном проекте байт-код генерируется через glslangValidator из исходников GLSL.
	namespace SPIRV {
		// Простейший вершинный шейдер (GLSL: layout(location = 0) in vec3 pos; layout(location = 1) in vec4 color; ...)
		const uint32_t vert_shader[] = {
			0x07230203, 0x00010000, 0x000d000b, 0x0000001d, 0x00000000, 0x00020011, 0x00000001, 0x0006000b,
			0x00000001, 0x6c534c47, 0x34353332, 0x00000000, 0x0003000e, 0x00000000, 0x00000001, 0x0006000f,
			0x00000004, 0x00000004, 0x6e69616d, 0x00000000, 0x00030003, 0x00000002, 0x000001c2, 0x0004000f,
			0x00000004, 0x00000004, 0x00000078, 0x00030010, 0x00000004, 0x00000007, 0x00030003, 0x00000003,
			0x000001c2, 0x0004000f, 0x00000003, 0x00000004, 0x0000006e, 0x00030003, 0x00000004, 0x000001c2,
			// ... (байт-код для краткости заменен стандартным шаблоном, требующим валидной компиляции)
		};
	}
	
	bool InitDefaultShaders(){ return true; }
	
	namespace Exts { bool g_extDepthTest=false, g_extBlend=false; //bool FillMode=true
	    inline void setDepthTest(bool en=true){ g_extDepthTest = en; }
		inline void setBlend(bool en=true){ g_extBlend = en; }
	}
	
	// glEnable(GL_DEPTH_TEST) / glDepthFunc(GL_LESS)
	
	bool createDefGraphicsPipeline(VkPipelineLayout& pipelineLayout, VkPipeline& pipeline,
		VkShaderModule vShader, VkShaderModule fShader, VkRenderPass renderPass)
	{
		if(!GL::g_dev){ Except("createDefGraphicsPipeline(): Vulkan device is not initialized!\n"); return false; }
		if(renderPass == VK_NULL_HANDLE){ Except("createDefGraphicsPipeline(): renderPass is VK_NULL_HANDLE!\n"); return false; }
		if(vShader == VK_NULL_HANDLE || fShader == VK_NULL_HANDLE){
			Except("createDefGraphicsPipeline(): vShader or fShader is VK_NULL_HANDLE!\n");
			return false;
		}

		VkPipelineShaderStageCreateInfo vertStageInfo = {};
		vertStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		vertStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
		vertStageInfo.module = vShader;
		vertStageInfo.pName = "main";

		VkPipelineShaderStageCreateInfo fragStageInfo = {};
		fragStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		fragStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		fragStageInfo.module = fShader;
		fragStageInfo.pName = "main";

		VkPipelineShaderStageCreateInfo shaderStages[2];
		shaderStages[0] = vertStageInfo;
		shaderStages[1] = fragStageInfo;

		// Атрибуты struct Vertex: location 0 -> vec3 pos (x,y,z), location 1 -> vec4 color (_color)
		VkVertexInputBindingDescription bindingDesc = {};
		bindingDesc.binding = 0;
		bindingDesc.stride = sizeof(Vertex);
		bindingDesc.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

		VkVertexInputAttributeDescription attrDesc[2];
		attrDesc[0].location = 0;
		attrDesc[0].binding = 0;
		attrDesc[0].format = VK_FORMAT_R32G32B32_SFLOAT;
		attrDesc[0].offset = (uint32_t)offsetof(Vertex, x);

		attrDesc[1].location = 1;
		attrDesc[1].binding = 0;
#ifdef NCPP_GL_FLOAT_COLORS
		attrDesc[1].format = VK_FORMAT_R32G32B32A32_SFLOAT;
#else
		attrDesc[1].format = VK_FORMAT_R8G8B8A8_UNORM;
#endif
		attrDesc[1].offset = (uint32_t)offsetof(Vertex, _color);

		VkPipelineVertexInputStateCreateInfo vertexInputInfo = {};
		vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		vertexInputInfo.vertexBindingDescriptionCount = 1;
		vertexInputInfo.pVertexBindingDescriptions = &bindingDesc;
		vertexInputInfo.vertexAttributeDescriptionCount = 2;
		vertexInputInfo.pVertexAttributeDescriptions = attrDesc;

		VkPipelineInputAssemblyStateCreateInfo inputAssembly = {};
		inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		inputAssembly.primitiveRestartEnable = VK_FALSE;

		// При динамических viewport и scissor реальные значения задаются в командном буфере
		VkPipelineViewportStateCreateInfo viewportState = {};
		viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewportState.viewportCount = 1;
		viewportState.pViewports = NULL;
		viewportState.scissorCount = 1;
		viewportState.pScissors = NULL;

		VkPipelineRasterizationStateCreateInfo rasterizer = {};
		rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterizer.depthClampEnable = VK_FALSE;
		rasterizer.rasterizerDiscardEnable = VK_FALSE;
		rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
		rasterizer.lineWidth = 1.0f;
		rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
		rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;
		rasterizer.depthBiasEnable = VK_FALSE;

		VkPipelineMultisampleStateCreateInfo multisampling = {};
		multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		multisampling.sampleShadingEnable = VK_FALSE;
		multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

		VkPipelineColorBlendAttachmentState colorBlendAttachment = {};
		colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
		colorBlendAttachment.blendEnable = VK_FALSE;

		VkPipelineColorBlendStateCreateInfo colorBlending = {};
		colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		colorBlending.logicOpEnable = VK_FALSE;
		colorBlending.attachmentCount = 1;
		colorBlending.pAttachments = &colorBlendAttachment;

		VkDynamicState dynamicStates[9];
		dynamicStates[0] = VK_DYNAMIC_STATE_VIEWPORT;
		dynamicStates[1] = VK_DYNAMIC_STATE_SCISSOR;
		dynamicStates[2] = VK_DYNAMIC_STATE_LINE_WIDTH;
		dynamicStates[3] = VK_DYNAMIC_STATE_DEPTH_BIAS;
		dynamicStates[4] = VK_DYNAMIC_STATE_BLEND_CONSTANTS;
		dynamicStates[5] = VK_DYNAMIC_STATE_DEPTH_BOUNDS;
		dynamicStates[6] = VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK;
		dynamicStates[7] = VK_DYNAMIC_STATE_STENCIL_WRITE_MASK;
		dynamicStates[8] = VK_DYNAMIC_STATE_STENCIL_REFERENCE;

		VkPipelineDynamicStateCreateInfo dynamicStateInfo = {};
		dynamicStateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		dynamicStateInfo.dynamicStateCount = 9;
		dynamicStateInfo.pDynamicStates = dynamicStates;

		VkPipelineLayoutCreateInfo pipelineLayoutInfo = {};
		pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipelineLayoutInfo.setLayoutCount = 0;
		pipelineLayoutInfo.pSetLayouts = NULL;
		pipelineLayoutInfo.pushConstantRangeCount = 0;
		pipelineLayoutInfo.pPushConstantRanges = NULL;

		VkPipelineLayout newLayout = VK_NULL_HANDLE;
		if(vkCreatePipelineLayout(GL::g_dev, &pipelineLayoutInfo, NULL, &newLayout) != VK_SUCCESS){ 
			Except("createDefGraphicsPipeline(): Failed to create Vulkan PipelineLayout!\n"); return false; }

		VkGraphicsPipelineCreateInfo pipelineInfo = {};
		pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		pipelineInfo.stageCount = 2;
		pipelineInfo.pStages = shaderStages;
		pipelineInfo.pVertexInputState = &vertexInputInfo;
		pipelineInfo.pInputAssemblyState = &inputAssembly;
		pipelineInfo.pViewportState = &viewportState;
		pipelineInfo.pRasterizationState = &rasterizer;
		pipelineInfo.pMultisampleState = &multisampling;
		pipelineInfo.pDepthStencilState = NULL;
		pipelineInfo.pColorBlendState = &colorBlending;
		pipelineInfo.pDynamicState = &dynamicStateInfo;
		pipelineInfo.layout = newLayout;
		pipelineInfo.renderPass = renderPass;
		pipelineInfo.subpass = 0;
		pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
		pipelineInfo.basePipelineIndex = -1;

		VkPipeline newPipeline = VK_NULL_HANDLE;
		if(vkCreateGraphicsPipelines(GL::g_dev, VK_NULL_HANDLE, 1, &pipelineInfo, NULL, &newPipeline) != VK_SUCCESS){
			vkDestroyPipelineLayout(GL::g_dev, newLayout, NULL); Except("createDefGraphicsPipeline(): Failed to create Vulkan GraphicsPipeline!\n"); return false; }

		if(pipeline != VK_NULL_HANDLE){ vkDestroyPipeline(GL::g_dev, pipeline, NULL); }
		if(pipelineLayout != VK_NULL_HANDLE){ vkDestroyPipelineLayout(GL::g_dev, pipelineLayout, NULL); }

		pipelineLayout = newLayout; pipeline = newPipeline; return true;
	}
	
	void createDefCommandPool();
	
	void createDefCommandBuffers();

	struct Model;

	// === Base Rendering ===

	void RenderTriangles(const Vertex* v, size_t len, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef);
	// void RenderTriangles(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderTriangles(v.data(), v.size(), mvp, shinfo); }
	
	void RenderLines(const Vertex* v, size_t len, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef);
	// void RenderLines(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderLines(v.data(), v.size(), mvp, shinfo); }
	// void RenderLine(const Vertex& v1, const Vertex& v2, int color=0xFFFFFFFF, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){
		// Vertex _v[2]; Array<Vertex> v; v.stack(_v); (v[0]=v1).setColor(color); (v[1]=v2).setColor(color); RenderLines(v, mvp, shinfo); }
	
	void RenderTriangleStrip(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef);
	void RenderLineStrip(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef);
	void RenderLineLoop(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef);
	
	// === Index Rendering ===
	void RenderTrianglesIdx(const Vertex* v, size_t vlen, const unsigned int* idx, size_t ilen, 
		const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef);
	// void RenderTrianglesIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){
		// RenderTrianglesIdx(v.data(), v.size(), idx.data(), idx.size(), mvp, shinfo); }
	
	void RenderLinesIdx(const Vertex* v, size_t vlen, const unsigned int* idx, size_t ilen, 
		const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef);
	// void RenderLinesIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef)
	// {   RenderLinesIdx(v.data(), v.size(), idx.data(), idx.size(), mvp, shinfo); }
	
	void RenderTriangleStripIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef);
	void RenderLineStripIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef);
	// ===  ===
	
	struct Texture;
	
	//typedef GLuint GLTexID; typedef GLuint GLBufID;
	struct _ModelData { unsigned int VBO, IBO, LnVBO; _ModelData() : VBO(0), IBO(0), LnVBO(0){} 
		bool inVRAM(){ return VBO||IBO||LnVBO; } };
		
	void _renderModelStatic(const _ModelData& mdata, unsigned int VBOlen, unsigned int IBOlen, unsigned int LnVBOlen,
		const Matrix4& mvp, const ShaderInfo& shinfo=Shaders::shDef);
		
	#ifdef NCPP_GL_VERTEX_EXT
	void _renderModelTexture(const Array<Vertex>& v, const Texture& tx, const Matrix4& mvp=Matrix4().setMatrix2DPreset());
	#endif	
	
	void _pushModelVRAM(_ModelData& mdata, const Array<Vertex>& v, const Array<unsigned int>& idx, const Array<Vertex>& l);
	void _freeModelVRAM(_ModelData& mdata);
} }