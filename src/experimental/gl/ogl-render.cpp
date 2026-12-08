//void HexToRGBAf(float rgba[4], unsigned int hex); 
namespace ncpp { namespace GL { unsigned int g_VBO, g_IBO, g_VAO; //Глабльные буферы для динамического рендера
	#ifdef NCPP_GL_FLOAT_COLORS
		const GLenum ColorGL_T = GL_FLOAT; const GLboolean Color_Norm = GL_FALSE; //const int ColorT_Elems = 4; //float c[4];
	#else
		const GLenum ColorGL_T = GL_UNSIGNED_BYTE; const GLboolean ColorGL_Norm = GL_TRUE; //unsigned char c[4];
	#endif
	const char* OGLVersion(){ return (const char*)glGetString(GL_VERSION); }
	const char* GLVersion(){ return OGLVersion(); }
	void OGLVersion(int oglv[2]){ oglv[0]=0; oglv[1]=0; glGetIntegerv(GL_MAJOR_VERSION, &oglv[0]); glGetIntegerv(GL_MINOR_VERSION, &oglv[1]); }
	String getCurrentGPU(){ return (const char*)glGetString(GL_RENDERER); } //glGetString(GL_VENDOR)
	
	void clear(float r, float g, float b, float a=1){ glClearColor(r, g, b, a); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); }
	#ifdef USE_EXPERIMENTAL
	void clear(unsigned int hex=0){ float rgba[4]; HexToRGBAf(rgba, hex); clear(rgba[0], rgba[1], rgba[2], rgba[3]); }
	#endif
	//=== OpenGL 2.0 API ===
	struct ShaderInfo { GLuint program; unsigned int vShader, fShader; GLint mvpLoc, posLoc, colorLoc, rectParamsLoc, uvLoc, vnLoc; 
		ShaderInfo() : program(-1), vShader(0), fShader(0){}
		
		bool compile(const char* vShader_src, const char* fShader_src){
			GLint isCompiled; if(!glCreateShader){ if(!glCreateShader){ Except("ShaderInfo::compile ERROR: glCreateShader is a NULL.\n"); return false; } }
			vShader = glCreateShader(GL_VERTEX_SHADER); glShaderSource(vShader, 1, &vShader_src, NULL); glCompileShader(vShader);
			fShader = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(fShader, 1, &fShader_src, NULL); glCompileShader(fShader);
			glGetShaderiv(vShader, GL_COMPILE_STATUS, &isCompiled); if(isCompiled == GL_FALSE){ Except("ShaderInfo::compile: vShader compile failed.\n"); return false; }
			glGetShaderiv(fShader, GL_COMPILE_STATUS, &isCompiled); if(isCompiled == GL_FALSE){ Except("ShaderInfo::compile: fShader compile failed.\n"); return false; }
			return true; }
		bool compileVertex(const char* vShader_src){ GLint isCompiled; vShader = glCreateShader(GL_VERTEX_SHADER); 
			glShaderSource(vShader, 1, &vShader_src, NULL); glCompileShader(vShader); glGetShaderiv(vShader, GL_COMPILE_STATUS, &isCompiled); 
			if(isCompiled == GL_FALSE){ Except("ShaderInfo::compile: vShader compile failed.\n"); return false; } return true; }
		bool compileFragment(const char* fShader_src){ GLint isCompiled; fShader = glCreateShader(GL_FRAGMENT_SHADER); 
			glShaderSource(fShader, 1, &fShader_src, NULL); glCompileShader(fShader); glGetShaderiv(fShader, GL_COMPILE_STATUS, &isCompiled); 
			if(isCompiled == GL_FALSE){ Except("ShaderInfo::compile: fShader compile failed.\n"); return false; } return true; }
		
		bool LinkProg(){ if(program!=(GLuint)-1) return false; program = glCreateProgram(); 
			glAttachShader(program, vShader); glAttachShader(program, fShader); glLinkProgram(program);
			GLint linked; glGetProgramiv(program, GL_LINK_STATUS, &linked); if(!linked) return false;
			glDeleteShader(vShader); glDeleteShader(fShader); return true; }
		bool initLoc(){ if(!LinkProg()) return false;  
			mvpLoc = glGetUniformLocation(program, "uMVP"); posLoc = glGetAttribLocation(program, "pos");
			colorLoc = glGetAttribLocation(program, "color"); //GLint baseColorLoc = glGetUniformLocation(shinfo.program, "uBaseColor");
			return true; }
		GLint getAttrLoc(const char* name){ return glGetAttribLocation(program, name); }
		GLint getULoc(const char* name){   return glGetUniformLocation(program, name); }
		bool initTexRect(){ rectParamsLoc = glGetUniformLocation(program, "uRectParams"); return true; }
		bool initTexUV(){ uvLoc = glGetAttribLocation(program, "uv"); return true; }
		bool initLightVN(){ vnLoc = glGetAttribLocation(program, "vn"); return true; }
	};
	namespace Shaders { ShaderInfo shDef; //стандартный шейдер
		ShaderInfo shDef_sim; //Шейдер-пример
		ShaderInfo shTexRect; //Шейдер с поддержкой прямоугольной текстуры
		ShaderInfo shTex; //Шейдер с поддержкой произвольной текстуры
	}
	
	bool InitExampleShaders(){ //Использует GLSL 1.10
		//Вершинный шейдер: Возвращает вершины без изменений
		const char* vShader_src = "#version 110\n"
			"attribute vec2 pos;\n"
			"void main(){ gl_Position = vec4(pos, 0.0, 1.0); }";
		//Фрагментный шейдер: Красит все пиксели в красный цвет
		const char* fShader_src = "#version 110\n" "void main(){ gl_FragColor = vec4(1.0, 0.0, 0.0, 1.0); }";
		if(!Shaders::shDef_sim.compile(vShader_src, fShader_src)) return false; return true; }
		
	bool InitMinimalShaders(){ using namespace Shaders; //Вершинный шейдер (GLSL 1.10)
		const char* vShader_src = "#version 110\n"
			"attribute vec3 pos;\n"
			"attribute vec4 color;\n"
			"varying vec4 vColor;\n"
			"uniform mat4 uMVP;\n"
			//"varying vec2 vTexCoord;\n"
			"void main(){ gl_Position = uMVP * vec4(pos, 1.0); vColor = color; }\n"; //vTexCoord = pos.xy;

		// Фрагментный шейдер
		const char* fShader_src = "#version 110\n"
			"varying vec4 vColor; // Цвет от вершин (интерполированный)\n"
			//"uniform vec4 uBaseColor; // Базовый цвет из glUniform4f\n"
			//"varying vec2 vTexCoord;\n"
			"void main(){ gl_FragColor = vColor; }\n"; //gl_FragColor = vColor * uBaseColor;
		if(!shDef.compile(vShader_src, fShader_src)) return false; return shDef.initLoc(); }
		
	bool InitOtherShaders(){ using namespace Shaders;
		//=== Шейдер с поддержкой текстур без честной UV ===
		// --- Vetex (Вершинный шейдер прямоугольной текстуры без UV) ---
		const char* vShader_src = "#version 110\n"
			"attribute vec3 pos;\n"
			"attribute vec4 color;\n"
			"uniform mat4 uMVP;\n"
			"uniform vec4 uRectParams; //x: minX, y: minY, z: width, w: height\n"
			"varying vec4 vColor;\n"
			"varying vec2 vTexCoord; //проброс UV cords\n"
			"void main(){\n"
			"  gl_Position = uMVP * vec4(pos, 1.0); vColor = color;\n"
			"  vTexCoord = (pos.xy - uRectParams.xy) / uRectParams.zw; } // Вычисляем UV на основе позиции\n";
			//"  vTexCoord.y = 1.0-((pos.y - uRectParams.y) / uRectParams.w); } // Инверсия UV для Y (опционально)\n";
		// --- Vetex (Вершинный шейдер произвольной текстуры) ---
		const char* vShaderTex_src = "#version 110\n"
			"attribute vec3 pos;\n"
			"attribute vec4 color;\n"
			"attribute vec2 uv; // Принимаем UV\n"
			"uniform mat4 uMVP;\n"
			"varying vec4 vColor;\n"
			"varying vec2 vTexCoord; //проброс UV cords\n"
			"void main(){ gl_Position = uMVP * vec4(pos, 1.0); vColor = color; vTexCoord = uv; }\n";
		// --- Fragment ---
		const char* fShader_src = "#version 110\n"
			"varying vec4 vColor; // Цвет от вершин (интерполированный)\n"
			"varying vec2 vTexCoord;\n"
			"uniform sampler2D uTexture;\n"
			"void main(){\n"
			"  gl_FragColor = texture2D(uTexture, vTexCoord) * vColor;\n"
			"}\n";
		if(!shTexRect.compile(vShader_src, fShader_src)||!shTexRect.initLoc()||!shTexRect.initTexRect()) return false; 
		if(!shTex.compile(vShaderTex_src, fShader_src)||!shTex.initLoc()||!shTex.initTexUV()) return false; return true; }
		
	bool InitDefaultShaders(){ if(!LoadOGL_20()){ Except("GL::InitDefaultShaders failed: OpenGL 2.0 extensions unavailable.\n"); return false; }
		if(!LoadOGL_30()){ print("(!) Loading extensions OpenGL 3.0 failed.\n"); }
		if(!LoadOGL_31()){ print("(!) Loading extensions OpenGL 3.1 failed.\n"); }
		if(!InitExampleShaders()) return false; if(!InitMinimalShaders()) return false; 
		if(!InitOtherShaders()){ print("(!) GL::InitOtherShaders: Compile Shaders failed.\n"); }
		
		glGenBuffers(1, &g_VBO); glBindBuffer(GL_ARRAY_BUFFER, g_VBO); //glBufferData(GL_ARRAY_BUFFER, MAX_SIZE, NULL, GL_DYNAMIC_DRAW);
		if(glGenVertexArrays){ glGenVertexArrays(1, &g_VAO); glBindVertexArray(g_VAO); } //VAO для новых драйверов.
		glGenBuffers(1, &g_IBO); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_IBO); return true; }
		
	struct Texture { unsigned int tID; Texture() : tID(0){} //~Texture(){ this->free(); }
		void load(void* px, int width, int height){ if(tID!=0) free(); glGenTextures(1, &tID); glBindTexture(GL_TEXTURE_2D, tID);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, px); } //unsigned int _GLCreateTexture(void* px, int width, int height);
		void free(){ if(tID==0) return; glDeleteTextures(1, &tID); tID=0; } //void _GLDeleteTexture(void* px, int width, int height);
			
		void load(const Image& img);
		void loadImg(const CString& fpath);
		static void _renderTexRect(const Texture& tx, const Array<Vertex>& v, float x, float y, float w, float h, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), float scale=1.0f);
		void renderRect(float x, float y, float w, float h, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), float scale=1.0f, bool center=false);
	};
	
	namespace Exts { bool FillMode=true;
		inline void SetFillMode(bool mode=true){ FillMode=mode; if(!mode){ glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); }else{ glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); } } //deprecated
	    inline void setDepthTest(bool en=true){ if(en){ glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); }else{ glDisable(GL_DEPTH_TEST); } }
		inline void setBlend(bool en=true){ if(en){ glEnable(GL_BLEND); }else{ glDisable(GL_BLEND); } }
	}
	
	void _applyState(const Vertex* v, size_t len, const Matrix4& mvp, GLenum mode, const ShaderInfo& shinfo){
		glUseProgram(shinfo.program); glUniformMatrix4fv(shinfo.mvpLoc, 1, GL_FALSE, mvp.m); //передача MVP в шейдер.
		glBindBuffer(GL_ARRAY_BUFFER, g_VBO); glBufferData(GL_ARRAY_BUFFER, len*sizeof(Vertex), v, GL_STREAM_DRAW);
		
		glEnableVertexAttribArray(shinfo.posLoc); glEnableVertexAttribArray(shinfo.colorLoc);
		glVertexAttribPointer(shinfo.posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0); // Указываем откуда брать позицию
		glVertexAttribPointer(shinfo.colorLoc, 4, ColorGL_T, ColorGL_Norm, sizeof(Vertex), (void*)offsetof(Vertex, _color)); } // Указываем откуда брать цвет
	
	// === Base Rendering ===
	void RenderVertices(const Vertex* v, size_t len, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), GLenum mode=GL_POINTS, const ShaderInfo& shinfo=Shaders::shDef){ 
		if(len==0) return; _applyState(v, len, mvp, mode, shinfo); glDrawArrays(mode, 0, len); 
		glDisableVertexAttribArray(shinfo.posLoc); glDisableVertexAttribArray(shinfo.colorLoc); }
	
	void RenderTriangles(const Vertex* v, size_t len, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderVertices(v, len, mvp, GL_TRIANGLES, shinfo); } //Main Core Standard
	void RenderTriangles(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderVertices(v.data(), v.size(), mvp, GL_TRIANGLES, shinfo); }
	
	void RenderLines(const Vertex* v, size_t len, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderVertices(v, len, mvp, GL_LINES, shinfo); } //Core Standard
	void RenderLines(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderVertices(v.data(), v.size(), mvp, GL_LINES, shinfo); }
	void RenderLine(const Vertex& v1, const Vertex& v2, int color=0xFFFFFFFF, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){
		Vertex _v[2]; Array<Vertex> v; v.stack(_v); (v[0]=v1).setColor(color); (v[1]=v2).setColor(color); RenderLines(v, mvp, shinfo); }
	
	void RenderTriangleStrip(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderVertices(v.data(), v.size(), mvp, GL_TRIANGLE_STRIP, shinfo); }
	void RenderLineStrip(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderVertices(v.data(), v.size(), mvp, GL_LINE_STRIP, shinfo); } //Vulkan Supported
	void RenderLineLoop(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderVertices(v.data(), v.size(), mvp, GL_LINE_LOOP, shinfo); }
	
	// === Index Rendering ===
	void RenderVerticesIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), GLenum mode=GL_TRIANGLES, const ShaderInfo& shinfo=Shaders::shDef){
		if(v.empty() || idx.empty()) return; _applyState(v.data(), v.size(), mvp, mode, shinfo);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_IBO); glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size()*sizeof(unsigned int), idx.data(), GL_STREAM_DRAW);
		glDrawElements(mode, idx.size(), GL_UNSIGNED_INT, 0); glDisableVertexAttribArray(shinfo.posLoc); glDisableVertexAttribArray(shinfo.colorLoc); 
	}
	
	void RenderTrianglesIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderVerticesIdx(v, idx, mvp, GL_TRIANGLES, shinfo); }
	void RenderLinesIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderVerticesIdx(v, idx, mvp, GL_LINES, shinfo); }
	
	void RenderTriangleStripIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderVerticesIdx(v, idx, mvp, GL_TRIANGLE_STRIP, shinfo); }
	void RenderLineStripIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderVerticesIdx(v, idx, mvp, GL_LINE_STRIP, shinfo); }
	// ===  ===
	
	void Texture::_renderTexRect(const Texture& tx, const Array<Vertex>& v, float x, float y, float w, float h, const Matrix4& mvp, float scale)
	{	glUseProgram(Shaders::shTexRect.program); glUniform4f(Shaders::shTexRect.rectParamsLoc, x, y, w*scale, h*scale);
		glBindTexture(GL_TEXTURE_2D, tx.tID); RenderTriangles(v, mvp, Shaders::shTexRect); }
	
	typedef GLuint GLTexID; typedef GLuint GLBufID;
	struct _ModelData { unsigned int VBO, IBO, LnVBO; _ModelData() : VBO(0), IBO(0), LnVBO(0){} 
		bool inVRAM(){ return VBO||IBO||LnVBO; } };
	
	void _renderModelStatic(const _ModelData& mdata, unsigned int VBOlen, unsigned int IBOlen, unsigned int LnVBOlen,
		const Matrix4& mvp, const ShaderInfo& shinfo=Shaders::shDef){
		glUseProgram(shinfo.program); glUniformMatrix4fv(shinfo.mvpLoc, 1, GL_FALSE, mvp.m);
		glBindBuffer(GL_ARRAY_BUFFER, mdata.VBO);

		glEnableVertexAttribArray(shinfo.posLoc); glEnableVertexAttribArray(shinfo.colorLoc);
		glVertexAttribPointer(shinfo.posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
		glVertexAttribPointer(shinfo.colorLoc, 4, ColorGL_T, ColorGL_Norm, sizeof(Vertex), (void*)offsetof(Vertex, _color));
		
		if(mdata.IBO){ glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mdata.IBO); glDrawElements(GL_TRIANGLES, IBOlen, GL_UNSIGNED_INT, 0); }
		else{ glDrawArrays(GL_TRIANGLES, 0, VBOlen); }
		if(mdata.LnVBO){ glBindBuffer(GL_ARRAY_BUFFER, mdata.LnVBO); glDrawArrays(GL_LINES, 0, LnVBOlen); }

		glDisableVertexAttribArray(shinfo.posLoc); glDisableVertexAttribArray(shinfo.colorLoc);
		glBindBuffer(GL_ARRAY_BUFFER, 0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); }
		
	#ifdef NCPP_GL_VERTEX_EXT
	void _renderModelTexture(const Array<Vertex>& v, const Array<unsigned int>& idx, const Texture& tx, const Matrix4& mvp=Matrix4().setMatrix2DPreset()){ const ShaderInfo& shinfo=Shaders::shTex;
		glUseProgram(shinfo.program); glEnableVertexAttribArray(shinfo.uvLoc);
		glVertexAttribPointer(shinfo.uvLoc, 2, GL_UNSIGNED_SHORT, GL_TRUE, sizeof(Vertex), (void*)offsetof(Vertex, u));
		glBindTexture(GL_TEXTURE_2D, tx.tID); if(idx.empty()){ RenderTriangles(v, mvp, shinfo); }else{ RenderTrianglesIdx(v, idx, mvp, shinfo); }
		glDisableVertexAttribArray(shinfo.uvLoc); }
	#endif
	
	void _pushModelVRAM(_ModelData& mdata, const Array<Vertex>& v, const Array<unsigned int>& idx, const Array<Vertex>& l){
		if(!v.empty()){ if(!mdata.VBO) glGenBuffers(1, &mdata.VBO);
			glBindBuffer(GL_ARRAY_BUFFER, mdata.VBO);
			glBufferData(GL_ARRAY_BUFFER, v.size()*sizeof(Vertex), v.data(), GL_STATIC_DRAW); }
		if(!idx.empty()){ if(!mdata.IBO) glGenBuffers(1, &mdata.IBO);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mdata.IBO);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size()*sizeof(unsigned int), idx.data(), GL_STATIC_DRAW); }
		if(!l.empty()){ if(!mdata.LnVBO) glGenBuffers(1, &mdata.LnVBO);
			glBindBuffer(GL_ARRAY_BUFFER, mdata.LnVBO);
			glBufferData(GL_ARRAY_BUFFER, l.size()*sizeof(Vertex), l.data(), GL_STATIC_DRAW); }

		glBindBuffer(GL_ARRAY_BUFFER, 0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); }

	void _freeModelVRAM(_ModelData& mdata){
		if(mdata.VBO){ glDeleteBuffers(1, &mdata.VBO); mdata.VBO=0; }
		if(mdata.IBO){ glDeleteBuffers(1, &mdata.IBO); mdata.IBO=0; }
		if(mdata.LnVBO){ glDeleteBuffers(1, &mdata.LnVBO); mdata.LnVBO=0; } }
} }