// ========= GL Engine =========
namespace ncpp { namespace GL {
	struct Camera : Entity { float sensitivity; float speed; float angleFog; char mouseCapt; 
		enum CamMode { FREECAM, STRATEGY, FIRSTCAM }; char cmode;
		Camera(double x1=0, double y1=0, double z1=0) : Entity(x1, y1, z1), sensitivity(1.0f), speed(1.0f), angleFog(60.0f), mouseCapt(0){}
		
		Camera& rotate(float aX1, float aY1, float aZ1){ return (Camera&)Entity::rotate(aX1, aY1, aZ1); }
		//Matrix4 getMatrix() const { Matrix4 V; V.rotate(-aX, -aY, -aZ).translate(-x, -y, -z); return V; } //Old Abs Pos+Angle
		Matrix4 getMatrix() const { Matrix4 V; V.rotateX(-aX).rotateY(-aY).rotateZ(-aZ).translate(-x, -y, -z); return V; }
		
		bool isCaptured(){ return mouseCapt; }
		void Capture(GUI::GLWindow& glw, bool capt=true){ mouseCapt = capt?1:0; glw.hideCursor(capt); }
		void setCamMode(char mode=FREECAM){ cmode=mode; };
		
		void captureMouse(GUI::GLWindow& glw){ if(!mouseCapt) return; int w=0, h=0; glw.getSize(w, h); int centerX = w/2; int centerY = h/2;
			if(mouseCapt==1){ glw.setMousePos(centerX, centerY); mouseCapt=2; return; }
			int mX=0, mY=0; glw.getMousePos(mX, mY); float dx = (float)(mX - centerX); float dy = (float)(mY - centerY);
			if (dx!=0 || dy!=0){ rotate(-dy*sensitivity, -dx*sensitivity, 0); glw.setMousePos(centerX, centerY); }
			if(aX > 89.9f) aX = 89.9f; if(aX < -89.9f) aX = -89.9f; } // Ограничение, чтобы не было Gimbal Lock
			
		bool Controls(const GUI::WEvent& ev){ switch(cmode){ case FREECAM: default: return _Controls_FreeCam(ev); } }
		
		bool _Controls_FreeCam(const GUI::WEvent& ev){ switch(ev.key){
			case 313: speed++; return true; //+
			case 312: speed--; return true; //-
			case 87:  { moveForward(speed); return true; } //W
			case 65:  { moveRight(-speed); return true; } //A
			case 83:  { moveForward(-speed); return true; } //S
			case 68:  { moveRight(speed); return true; } //D
			case 32:  { y+=speed; return true; } //Space
			case 304: { y+=-speed; return true; } //LShift
			
			case 334: { rotate(sensitivity, 0, 0); //Up //if(aX > 89.9f) aX = 89.9f; // Ограничение, чтобы не было Gimbal Lock
				return true; }
			case 335: { rotate(-sensitivity, 0, 0); //Down //if(aX < -89.9f) aX = -89.9f;
				return true; }
			case 336: { rotate(0, sensitivity, 0); return true; }  //Left
			case 337: { rotate(0, -sensitivity, 0); return true; } //Right
			case 81:  { rotate(0, 0, sensitivity); return true; }  // Q (Крен влево)
			case 69:  { rotate(0, 0, -sensitivity); return true; } // E (Крен вправо)
		} return false; }
		
		bool getMouseRayIntersection(Vector3& outHit, const GUI::GLWindow& gwnd, const Matrix4& projection, char planeAxis=0, float planeOffset=0)
		{   int w=0, h=0; int mX=0, mY=0; gwnd.getSize(w, h); gwnd.getMousePos(mX, mY); if(w==0||h==0) return false;
			float xNDC = (2.0f * mX) / w - 1.0f; float yNDC = 1.0f - (2.0f * mY) / h; // Перевод в NDC
			Matrix4 invVP = (projection*getMatrix()).inverse();
			
			Vector4 start = Vector4(xNDC, yNDC, -1.0f, 1.0f)*invVP; // Начало (на Near плоскости) и конец (на Far плоскости) луча
			Vector4 end   = Vector4(xNDC, yNDC,  1.0f, 1.0f)*invVP;

			Vector3 rayOrigin(start.x / start.w, start.y / start.w, start.z / start.w);
			Vector3 rayEnd(end.x / end.w, end.y / end.w, end.z / end.w); Vector3 dir = (rayEnd-rayOrigin).norm();

			//enum class Plane { XZ, XY, YZ } planeAxis; // (0: XZ, 1: XY, 2: YZ)
			float denom = (planeAxis == 0) ? dir.y : (planeAxis == 1) ? dir.z : dir.x; if(fabs(denom) < 1e-6) return false; // Луч параллелен плоскости

			float numer = (planeAxis == 0) ? (planeOffset - rayOrigin.y) : 
						  (planeAxis == 1) ? (planeOffset - rayOrigin.z) : (planeOffset - rayOrigin.x);
			float t = numer/denom; if(t < 0.0f) return false; outHit = rayOrigin+(dir*t); return true;
		}
		
		void lookAt(double x1=0, double y1=0, double z1=0){
			double dx = x1-x, dy = y1-y, dz = z1-z; double lenXZ = sqrt(dx*dx + dz*dz);
			if(lenXZ==0.0f&&dy==0.0f) return; float rad = 180.0f/M_PIf; setAngle(atan2f(dy, lenXZ)*rad, atan2f(-dx, -dz)*rad, 0.0f);
			if(aX>89.9f) aX=89.9f; if (aX<-89.9f) aX=-89.9f; } // Ограничение угла наклона (Gimbal Lock)
		void lookAt(const Entity& e){ lookAt(e.x, e.y, e.z); }
		void lookAt(const Vector3& v){ lookAt(v.x, v.y, v.z); }
	};
	
} }
#include "gl-geometry.cpp"
#include "gl-vfont.cpp"

namespace ncpp { namespace GL {
	void Texture::renderRect(float x, float y, float w, float h, const Matrix4& mvp, float scale, bool center){
		Array<Vertex> tmpV; genRect(tmpV, w, h, 0xFFFFFFFF, x, y, true, center); _renderTexRect(*this, tmpV, x, y, w, h, mvp, scale); }
	
	void Texture::load(const Image& img){ load(img.px.data(), img.w, img.h); }
	void Texture::loadImg(const CString& fpath){ load(Image::fromFile(fpath)); }
	
	struct Model { Array<Vertex> v, l; Array<unsigned int> idx;
		void (Model::*PFN_render)(const Matrix4& mvp, const ShaderInfo& shinfo) const; // Указатель на метод-член класса
		
		// struct { const Model* _this;
			// void operator()(const Matrix4& mvp = Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo = Shaders::shDef) const 
			// { (_this->*PFN_render)(mvp, shinfo); } } render; //Функтор-хак для простого вызова указателя члена-класса
		
		Model& translate(float x, float y, float z=0){ Vertex::translate(v, x, y, z); if(!l.empty()) Vertex::translate(l, x, y, z); return *this; }
		Model& rotateX(float aX){ Vertex::rotateX(v, aX); if(!l.empty()) Vertex::rotateX(l, aX); return *this; }
		Model& rotateY(float aY){ Vertex::rotateY(v, aY); if(!l.empty()) Vertex::rotateY(l, aY); return *this; }
		Model& rotateZ(float aZ){ Vertex::rotateZ(v, aZ); if(!l.empty()) Vertex::rotateZ(l, aZ); return *this; } //rotateX(v, aX); rotateY(v, aY); rotateZ(v, aZ);
		Model& rotate(float aX, float aY, float aZ){ Vertex::rotate(v, aX, aY, aZ); if(!l.empty()) Vertex::rotate(l, aX, aY, aZ); return *this; }
		
		Model& applyMatrix(const Matrix4& M){ Matrix4::applyMatrix(v, M); if(!l.empty()) Matrix4::applyMatrix(l, M); return *this; }
		
		Model& setVertexColor(unsigned int hex){ Vertex::setColors(v, hex); return *this; }
		Model& setLinesColor(unsigned int hex){ Vertex::setColors(l, hex); return *this; }
		Model& randVertexColors(){ Vertex::randColors(v); return *this; }
		Model& randLinesColors(){ Vertex::randColors(l); return *this; }
		
		void render(const Matrix4& mvp = Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo = Shaders::shDef) const 
		{	(this->*PFN_render)(mvp, shinfo); }
		void render(const Entity& entity, const Matrix4& vp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef) const 
		{   render(vp*entity.getMatrix(), shinfo); }
		
		Model& freeRAM(){ v.clear().shrink(); l.clear().shrink(); idx.clear().shrink(); return *this; }
		
		bool loadOBJ(const CString& fname);
		// --- Render derived ---
        _ModelData mdata;
		Model() : PFN_render(&Model::renderDef), mdata(){} ~Model(){ freeVRAM(); }
		
		void renderDef(const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef) const {
			if(idx.empty()){ RenderTriangles(v, mvp, shinfo); }else{ RenderTrianglesIdx(v, idx, mvp, shinfo); }
			if(!l.empty()){ RenderLines(l, mvp, shinfo); } }
			
		void renderStatic(const Matrix4& mvp, const ShaderInfo& shinfo=Shaders::shDef) const { 
			_renderModelStatic(mdata, v.size(), idx.size(), l.size(), mvp, shinfo); }
			
		#ifdef NCPP_GL_VERTEX_EXT
		void renderTexture(const Texture& tx, const Matrix4& mvp=Matrix4().setMatrix2DPreset()) const { _renderModelTexture(v, idx, tx, mvp); }
		void renderShadows(const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef) const;
		#else
		void renderTexture(const Texture& tx, const Matrix4& mvp=Matrix4().setMatrix2DPreset()) const;
		void renderShadows(const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef) const;
		#endif
		
		bool inVRAM(){ return mdata.inVRAM(); }
		
		Model& pushVRAM(){ PFN_render = &Model::renderStatic; _pushModelVRAM(mdata, v, idx, l); return *this; } //if(inVRAM()) return *this;
		Model& freeVRAM(){ PFN_render = &Model::renderDef; _freeModelVRAM(mdata); return *this; } //if(!inVRAM()) return *this;
	};
	
	struct GConsole { String inpbuff, outbuff; GUI::GLWindow* gwnd; bool enabled;
		GConsole(GUI::GLWindow* glwnd=NULL) : gwnd(glwnd), enabled(false), onCommand(NULL){}
		
		bool keysHandle(const GUI::WEvent& ev){ if(ev.key==301){ enabled=!enabled; return false; } if(!enabled) return false; // (`)
			if(ev.key==314){ inpbuff.pop(); return true; } //Backspace
			if(ev.key==320){ if(onCommand) onCommand(inpbuff); inpbuff.clear(); return true; } //Enter
			if(ev.x!=0){ inpbuff.push(ev.x); } return true; }
		
		void clear(){ outbuff.clear(); }
		void log(const String& s){ *this << s << "\n"; }
		GConsole& operator<<(const String& s){ outbuff << s; return *this; }
		GConsole& operator<<(long long num){ outbuff << num; return *this; }
		
		void render(){ if(!enabled) return; float aspect=1.0f; if(gwnd){ aspect=gwnd->aspect; }
			RenderString("Console> "+inpbuff+"\n\n"+outbuff,0.005f,0.05f, 0.02f, 0xFFFFFFFF, 0, aspect); }
		
		void (*onCommand)(const String& cmdtxt);
		static void defCmdHandle(const String& cmdtxt, GConsole& cons){ if(cmdtxt=="cls"||cmdtxt=="clear"){ cons.outbuff.clear(); }
			if(cmdtxt.startsWith("echo")){ Array<String> cmd = cmdtxt.splitTokens(); cons.outbuff << cmd.slice(1).join(" ") << "\n"; } }
		
	};
	
	bool Model::loadOBJ(const CString& fname){ Array<String> lines = fs::readLines(fname);
	#ifdef NCPP_GL_VERTEX_EXT
		Array<Vector2> vt; Array<Vector3> vn; //Array<unsigned int> _vtIdx, _vnIdx;
	#endif
		for(size_t i=0;i<lines.size();i++){ String& line = lines[i]; if(line[0]=='#') continue;
			if(line.startsWith("v ")){ Array<String> parts = line.splitTokens(); if(parts.size()<4) continue;
				v.push(Vertex(stofn(parts[1]), stofn(parts[2]), stofn(parts[3]))); }
			#ifdef NCPP_GL_VERTEX_EXT
			else if(line.startsWith("vt ")){ Array<String> parts = line.splitTokens(); if(parts.size()<3) continue;
				vt.push(Vector2(stofn(parts[1]), stofn(parts[2]))); }
			else if(line.startsWith("vn ")){ Array<String> parts = line.splitTokens(); if(parts.size()<4) continue;
				vn.push(Vector3(stofn(parts[1]), stofn(parts[2]), stofn(parts[3]))); }
			#endif
			else if(line.startsWith("f ")){ Array<String> parts = line.splitTokens(); if(parts.size()<4) continue; //f v/vt/vn
				for(size_t f=1;f<=3;f++){ if(line.indexOf("/")==NPOS){ idx.push(stoin(parts[f])-1); continue; }
					Array<String> sub = parts[f].split("/"); unsigned int vIdx = stoin(sub[0])-1; idx.push(vIdx);
				#ifdef NCPP_GL_VERTEX_EXT
					unsigned int vtIdx = sub.size()>1?(stoin(sub[1])-1):0, vnIdx = sub.size()>2?(stoin(sub[2])-1):0;
					v[vIdx].setUV(vt[vtIdx].x, vt[vtIdx].y); v[vIdx].setVN(vn[vnIdx].x, vn[vnIdx].y, vn[vnIdx].z);
				#endif
				} }
			else if(line.startsWith("l ")){ Array<String> parts = line.splitTokens(); if(parts.size()<3) continue; 
				for(size_t f=1;f<=parts.size()-1;f++){ l.push(v[stoin(parts[f])-1]); } }
			else{ continue; }
		} return true; }
} }

//Свет: Модель Блинна-Фонга?

//Вместо того чтобы делать мир огромным вокруг нулевой точки (0,0,0), мы делаем камеру центром вселенной.
//dvec3 playerPos = {12500000.5, 64.0, -800000.2}; 
//dvec3 objectPos = {12500000.9, 65.0, -800000.1};
//vec3 relativePos = vec3(objectPos - playerPos); // Вычисляем разницу (результат всегда маленький float)