//#include "../media/images.cpp" //struct Image { int w, h; Array<PixelT> px; } //struct PixelT { unsigned char r,g,b,a; }; //[R, G, B, A]
//#include "../media/colors.h" //void HexToRGBA(unsigned char rgba[4], unsigned int hex);
#define FRAME_CNT 2
namespace ncpp { namespace GUI { struct GLWindow; } namespace GL { GUI::GLWindow* _glwnd=NULL; } namespace GUI {
	struct GLWindow : Window { char bmode; float aspect; Image frame[FRAME_CNT]; unsigned int imageIndex;
	
		GLWindow() : Window(){}
		GLWindow(App* app1, const char* name = "", int x = DEF_HWND_X, int y = DEF_HWND_Y, unsigned int width = DEF_HWND_WIDTH, unsigned int height = DEF_HWND_HEIGHT) 
			: Window(app1, name, x, y, width, height){ createGLContext(); }
		GLWindow(const char* name, int x = DEF_HWND_X, int y = DEF_HWND_Y, unsigned int width = DEF_HWND_WIDTH, unsigned int height = DEF_HWND_HEIGHT) 
			: Window(name, x, y, width, height){ createGLContext(); }

		~GLWindow(){ destroyGLContext(); }
		
		void createGLContext(bool useDoubleBuff = true){ useDoubleBuff?bmode=2:bmode=1; recalcWndSize(); }
		void destroyGLContext(){  }
		bool setContext(){ GL::_glwnd=this; return true; }
		void resetContext(){ setContext(); } // Заглушка для совместимости с интерфейсом OpenGL
		
		Image& _getRenderFrame(){ return frame[(imageIndex+1) % FRAME_CNT]; }
		void swapBuffers(){ imageIndex = (imageIndex+1) % FRAME_CNT; const Image& img = frame[imageIndex]; putImage(img.px.data(), img.w, img.h); }

		bool hasContext(){ return GL::_glwnd==this; }
		void draw(){ if(bmode <= 1){ const Image& img = frame[0]; putImage(img.px.data(), img.w, img.h); }else{ swapBuffers(); } }
		
		void recalcWndSize(){ int w=0, h=0; getSize(w, h); aspect = (float)w/h; for(int i=0;i<FRAME_CNT;i++) frame[i].resize(w,h); }
		#define _MOVE_T GLWindow 
		//#define _MOVE_T_NOCOPY
		#include "../../base/move_semantics.hpp"
		friend void move(GLWindow& dst, GLWindow& tmp){ if(&dst == &tmp) return; dst.destroyGLContext(); dst.destroy();
			dst.app = tmp.app; dst.wndID = tmp.wndID; tmp.wndID = 0;
			dst.bmode = tmp.bmode; dst.aspect = tmp.aspect; 
			for(int i=0;i<FRAME_CNT;i++) dst.frame[i]=tmp.frame[i];
			dst.imageIndex = tmp.imageIndex;
		}
	};
} }

namespace ncpp { namespace GL {
	String getCurrentGPU(){ return "(CPU)"; }
	const char* GLVersion(){ return "(CPU) ncpp GL (NGL) Render " NCPP_VER; }
	bool initGL(){ return true; }
	
	namespace Exts { inline void _clearDepth(int w, int h); }
	void clear(unsigned int hex=0){ if(!GL::_glwnd) return; Image& frame = GL::_glwnd->_getRenderFrame(); frame.fill(hex); Exts::_clearDepth(frame.w, frame.h); }
	void clear(float r, float g, float b, float a=1){ clear(RGBAfToHex(r, g, b, a)); }
	
	struct Texture;
	struct ShaderInfo { const Texture* tex; bool hasUV; float uRect[4]; //Vector4 uRect; //x, y, w, h;
		ShaderInfo() : tex(NULL), hasUV(true){}
		void (*vShaderFn)(Vertex& v);
		void (*fShaderFn)(Vertex& v);
	};

	namespace Shaders { ShaderInfo shDef; //Стандартный шейдер
		ShaderInfo shTexRect; //Шейдер с поддержкой прямоугольной текстуры
		ShaderInfo shTex; //Шейдер с поддержкой произвольной текстуры
		
		// Вспомогательная выборка RGBA8 из текстуры по нормализованным UV [0..1] (Имитация shTexRect шейдера прямоугольной текстуры)
		inline void _sampleTexRGBA8(const void* data, int tw, int th, float u, float v, unsigned char out[4]){
			if (!data || tw <= 0 || th <= 0) { out[0] = out[1] = out[2] = out[3] = 255; return; }
			// clamp [0, 1)
			u = u < 0.0f ? 0.0f : (u > 0.999999f ? 0.999999f : u);
			v = v < 0.0f ? 0.0f : (v > 0.999999f ? 0.999999f : v);
			int tx = (int)(u * tw); int ty = (int)(v * th);
			const unsigned char* px = static_cast<const unsigned char*>(data) + (ty * tw + tx) * 4;
			out[0] = px[0]; out[1] = px[1]; out[2] = px[2]; out[3] = px[3];
		}
	}
	
	bool InitDefaultShaders(){ return true; }
	
	struct Texture { Image img; Texture(){} //~Texture(){ this->free(); }
		void load(void* px, int width, int height){ img.loadRaw(px, width, height); } //unsigned int _GLCreateTexture(void* px, int width, int height);
		void free(){ img.free(); } //void _GLDeleteTexture(void* px, int width, int height);
			
		void load(const Image& img);
		void loadImg(const CString& fpath);
		static void _renderTexRect(const Texture& tx, const Array<Vertex>& v, float x, float y, float w, float h, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), float scale=1.0f);
		void renderRect(float x, float y, float w, float h, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), float scale=1.0f, bool center=false);
	};
	
	namespace Exts { bool g_extDepthTest=false, g_extBlend=false; static Array<float> g_depthBuffer; //bool FillMode=true
	    inline void setDepthTest(bool en=true){ g_extDepthTest = en; }
		inline void setBlend(bool en=true){ g_extBlend = en; }
		inline void _clearDepth(int w, int h){ if(!Exts::g_extDepthTest || w <= 0 || h <= 0) return;
			size_t n = (size_t)w * (size_t)h; if(Exts::g_depthBuffer.size() != n) Exts::g_depthBuffer.resize(n);
			for (size_t i = 0; i < n; ++i) Exts::g_depthBuffer[i] = 1.0f; }
	}

	struct Model;
	
	// === Base Rendering ===

	// Перевод клип-координат (x, y, z, w) в экранные (sx, sy) и глубину
	inline bool _clipToScreen(const Vector4& clip, int wndW, int wndH, float& sx, float& sy, float& depth){ if(fabsf(clip.w) < 1e-6f) return false;
		float invW = 1.0f / clip.w; float ndcX = clip.x * invW; float ndcY = clip.y * invW; float ndcZ = clip.z * invW;
		if (ndcZ < -1.0f || ndcZ > 1.0f) return false;

		sx = (ndcX * 0.5f + 0.5f) * (float)wndW;
		sy = (1.0f - (ndcY * 0.5f + 0.5f)) * (float)wndH; // экран Y сверху вниз
		depth = ndcZ * 0.5f + 0.5f; return true; }
		
	// Общая запись пикселя с опциональным Z-тестом и альфа-блендингом
	inline void _putPixel(Image& frame, int x, int y, float depth, const float srcRGBA[4]){ if (x < 0 || x >= frame.w || y < 0 || y >= frame.h) return; 
		size_t idx = (size_t)y * (size_t)frame.w + (size_t)x;
		if(Exts::g_extDepthTest){ if(idx >= Exts::g_depthBuffer.size()) return; if(depth >= Exts::g_depthBuffer[idx]) return; }
		float outRGBA[4] = { srcRGBA[0], srcRGBA[1], srcRGBA[2], srcRGBA[3] }; unsigned char* dst = (unsigned char*)frame.px.data() + idx * 4;

		if(Exts::g_extBlend){ float a = outRGBA[3]; float dstRGBA[4]; UCharToRGBAf(dstRGBA, dst);
			outRGBA[0] = outRGBA[0] * a + dstRGBA[0] * (1.0f - a); outRGBA[1] = outRGBA[1] * a + dstRGBA[1] * (1.0f - a);
			outRGBA[2] = outRGBA[2] * a + dstRGBA[2] * (1.0f - a); outRGBA[3] = a + dstRGBA[3] * (1.0f - a); }

		if(Exts::g_extDepthTest){ Exts::g_depthBuffer[idx] = depth; } 
		unsigned char px[4]; RGBAfToUChar(px, outRGBA); dst[0] = px[0]; dst[1] = px[1]; dst[2] = px[2]; dst[3] = px[3]; }

	void RenderTriangles(const Vertex* v, size_t len, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ //Bounding-Box + Barycentric / Edge
		if (!v || len < 3 || !GL::_glwnd) return; Image& frame = GL::_glwnd->_getRenderFrame(); int w = frame.w, h = frame.h; if(w <= 0 || h <= 0) return;

		for (size_t i = 0; i + 2 < len; i += 3){
			Vector4 c0 = Vector4(v[i + 0].x, v[i + 0].y, v[i + 0].z, 1.0f) * mvp;
			Vector4 c1 = Vector4(v[i + 1].x, v[i + 1].y, v[i + 1].z, 1.0f) * mvp;
			Vector4 c2 = Vector4(v[i + 2].x, v[i + 2].y, v[i + 2].z, 1.0f) * mvp;

			float x0, y0, z0, x1, y1, z1, x2, y2, z2; if(!_clipToScreen(c0, w, h, x0, y0, z0)) continue; 
			if(!_clipToScreen(c1, w, h, x1, y1, z1)) continue; if(!_clipToScreen(c2, w, h, x2, y2, z2)) continue;

			// Bounding box с отсечением по экрану
			int minX = (int)floorf(fminf(x0, fminf(x1, x2))); int maxX = (int)ceilf (fmaxf(x0, fmaxf(x1, x2)));
			int minY = (int)floorf(fminf(y0, fminf(y1, y2))); int maxY = (int)ceilf (fmaxf(y0, fmaxf(y1, y2)));

			if(minX < 0) minX = 0; if (minY < 0) minY = 0; if(maxX >= w) maxX = w-1; if (maxY >= h) maxY = h-1; if(minX > maxX || minY > maxY) continue;
			float col0[4], col1[4], col2[4]; // Цвета вершин в [0..1]
	#ifdef NCPP_GL_FLOAT_COLORS
			memcpy(col0, v[i + 0]._color.c, sizeof(col0)); memcpy(col1, v[i + 1]._color.c, sizeof(col1)); memcpy(col2, v[i + 2]._color.c, sizeof(col2));
	#else
			UCharToRGBAf(col0, const_cast<unsigned char*>(v[i + 0]._color.c));
			UCharToRGBAf(col1, const_cast<unsigned char*>(v[i + 1]._color.c));
			UCharToRGBAf(col2, const_cast<unsigned char*>(v[i + 2]._color.c));
	#endif
			float iw0 = 1.0f / c0.w, iw1 = 1.0f / c1.w, iw2 = 1.0f / c2.w; // Перспективные веса 1/w для корректной интерполяции

			for(int py = minY; py <= maxY; ++py){
				for(int px = minX; px <= maxX; ++px){ float w0, w1, w2;
					if(!isPXInTriangle2((float)px + 0.5f, (float)py + 0.5f, x0, y0, x1, y1, x2, y2, w0, w1, w2)) continue;
					float fragDepth = z0 * w0 + z1 * w1 + z2 * w2; //DepthTest

					// Перспективно-корректные веса
					float pw0 = w0 * iw0, pw1 = w1 * iw1, pw2 = w2 * iw2; float invSum = 1.0f / (pw0 + pw1 + pw2); pw0 *= invSum; pw1 *= invSum; pw2 *= invSum;
					float vcol[4]; for(int ch = 0; ch < 4; ++ch){ vcol[ch] = col0[ch] * pw0 + col1[ch] * pw1 + col2[ch] * pw2; } // Интерполяция вершинного цвета

					float outF[4];
					if(shinfo.tex){ float u = 0.0f, tv = 0.0f;
						if(shinfo.hasUV){
						#ifdef NCPP_GL_VERTEX_EXT
							float u0 = v[i + 0].u / 65535.0f, v0 = v[i + 0].v / 65535.0f;
							float u1 = v[i + 1].u / 65535.0f, v1 = v[i + 1].v / 65535.0f;
							float u2 = v[i + 2].u / 65535.0f, v2 = v[i + 2].v / 65535.0f;
							u  = u0 * pw0 + u1 * pw1 + u2 * pw2; tv = v0 * pw0 + v1 * pw1 + v2 * pw2;
						#endif
						}else{ // UV по позиции (если прямоугольник задан rectX, rectY, rectW, rectH): // либо по интерполированной позиции точки, либо по вершинам
							float pxWorld = v[i + 0].x * w0 + v[i + 1].x * w1 + v[i + 2].x * w2;
							float pyWorld = v[i + 0].y * w0 + v[i + 1].y * w1 + v[i + 2].y * w2;
							float denomW = (fabsf(shinfo.uRect[2]) > 1e-6f) ? shinfo.uRect[2] : 1.0f;
							float denomH = (fabsf(shinfo.uRect[3]) > 1e-6f) ? shinfo.uRect[3] : 1.0f;
							u  = (pxWorld - shinfo.uRect[0]) / denomW; tv = (pyWorld - shinfo.uRect[1]) / denomH; }
						unsigned char tcol[4]; Shaders::_sampleTexRGBA8(shinfo.tex->img.px.data(), shinfo.tex->img.w, shinfo.tex->img.h, u, tv, tcol);
						float tf[4]; UCharToRGBAf(tf, tcol);
						outF[0] = tf[0] * vcol[0]; outF[1] = tf[1] * vcol[1]; outF[2] = tf[2] * vcol[2]; outF[3] = tf[3] * vcol[3];
					}else{ outF[0] = vcol[0]; outF[1] = vcol[1]; outF[2] = vcol[2]; outF[3] = vcol[3]; } //RGBAfToUChar(finalPx, vcol);
					_putPixel(frame, px, py, fragDepth, outF);
				}
			}
		}
	}
	void RenderTriangles(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderTriangles(v.data(), v.size(), mvp, shinfo); }
	
	void RenderLines(const Vertex* v, size_t len, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ //(void)shinfo;
		if (!v || len < 2 || !GL::_glwnd) return; Image& frame = GL::_glwnd->_getRenderFrame(); int w = frame.w, h = frame.h; if(w <= 0 || h <= 0) return;

		for (size_t i = 0; i + 1 < len; i += 2){
			Vector4 c0 = Vector4(v[i + 0].x, v[i + 0].y, v[i + 0].z, 1.0f) * mvp; Vector4 c1 = Vector4(v[i + 1].x, v[i + 1].y, v[i + 1].z, 1.0f) * mvp;
			float sx0, sy0, sz0, sx1, sy1, sz1; if(!_clipToScreen(c0, w, h, sx0, sy0, sz0)) continue; if(!_clipToScreen(c1, w, h, sx1, sy1, sz1)) continue;
			float col0[4], col1[4];
#ifdef NCPP_GL_FLOAT_COLORS
			memcpy(col0, v[i + 0]._color.c, sizeof(col0)); memcpy(col1, v[i + 1]._color.c, sizeof(col1));
#else
			UCharToRGBAf(col0, const_cast<unsigned char*>(v[i + 0]._color.c)); UCharToRGBAf(col1, const_cast<unsigned char*>(v[i + 1]._color.c));
#endif
			int x0 = (int)lroundf(sx0), y0 = (int)lroundf(sy0); int x1 = (int)lroundf(sx1), y1 = (int)lroundf(sy1);
			int dx = abs(x1 - x0); int dy = abs(y1 - y0); int steps = dx > dy ? dx : dy;

			if(steps == 0){ if(x0 >= 0 && x0 < w && y0 >= 0 && y0 < h){ frame.setColor((size_t)y0 * w + x0, RGBAfToHex(col0)); } continue; }
			int sx = (x0 < x1) ? 1 : -1; int sy = (y0 < y1) ? 1 : -1; int err = dx - dy;
			
			int x = x0, y = y0;
			for(int s = 0; s <= steps; ++s){
				if(x >= 0 && x < w && y >= 0 && y < h){ float t = (float)s / (float)steps; float rgba[4];
					for(int ch = 0; ch < 4; ++ch){ rgba[ch] = col0[ch] + (col1[ch] - col0[ch]) * t; }
					frame.setColor((size_t)y * w + x, RGBAfToHex(rgba)); }
				int e2 = 2 * err;
				if (e2 > -dy) { err -= dy; x += sx; } if (e2 <  dx) { err += dx; y += sy; } }
		}
	}
	void RenderLines(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){ RenderLines(v.data(), v.size(), mvp, shinfo); }
	void RenderLine(const Vertex& v1, const Vertex& v2, int color=0xFFFFFFFF, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){
		Vertex _v[2]; Array<Vertex> v; v.stack(_v); (v[0]=v1).setColor(color); (v[1]=v2).setColor(color); RenderLines(v, mvp, shinfo); }
	
	void RenderTriangleStrip(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){
		if(v.size() < 3) return; Array<Vertex> tris; tris.reserve((v.size() - 2) * 3); 
		for(size_t i = 0; i + 2 < v.size(); ++i){
			if((i & 1) == 0){ tris.push(v[i]); tris.push(v[i + 1]); tris.push(v[i + 2]); } 
			else{ tris.push(v[i + 1]); tris.push(v[i]); tris.push(v[i + 2]); } } RenderTriangles(tris, mvp, shinfo); }
	void RenderLineStrip(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){
		if(v.size() < 2) return; Array<Vertex> segs; segs.reserve((v.size() - 1) * 2);
		for(size_t i = 0; i + 1 < v.size(); ++i){ segs.push(v[i]); segs.push(v[i + 1]); } RenderLines(segs, mvp, shinfo); }
	void RenderLineLoop(const Array<Vertex>& v, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){
		if(v.size() < 2) return; Array<Vertex> segs; segs.reserve(v.size() * 2);
		for(size_t i = 0; i + 1 < v.size(); ++i){ segs.push(v[i]); segs.push(v[i + 1]); }
		segs.push(v[v.size() - 1]); segs.push(v[0]); RenderLines(segs, mvp, shinfo); }
	
	// === Index Rendering ===
	void RenderTrianglesIdx(const Vertex* v, size_t vlen, const unsigned int* idx, size_t ilen, 
		const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef)
	{	if(vlen==0 || ilen < 3 || !GL::_glwnd) return; Array<Vertex> tris;
		for(size_t i = 0; i + 2 < ilen; i += 3){ unsigned int i0 = idx[i], i1 = idx[i + 1], i2 = idx[i + 2];
			if(i0 < vlen && i1 < vlen && i2 < vlen){ tris.push(v[i0]).push(v[i1]).push(v[i2]); } }
		RenderTriangles(tris.data(), tris.size(), mvp, shinfo); }
	void RenderTrianglesIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){
		RenderTrianglesIdx(v.data(), v.size(), idx.data(), idx.size(), mvp, shinfo); }
	
	void RenderLinesIdx(const Vertex* v, size_t vlen, const unsigned int* idx, size_t ilen, 
		const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef)
	{	if(!v || vlen == 0 || !idx || ilen < 2 || !GL::_glwnd) return; Array<Vertex> segs;
		for(size_t i = 0; i + 1 < ilen; i += 2){ unsigned int i0 = idx[i], i1 = idx[i + 1];
			if(i0 < vlen && i1 < vlen){ segs.push(v[i0]).push(v[i1]); } } RenderLines(segs, mvp, shinfo); }
	void RenderLinesIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef)
	{   RenderLinesIdx(v.data(), v.size(), idx.data(), idx.size(), mvp, shinfo); }
	
	void RenderTriangleStripIdx(const Array<Vertex>& v, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){
		if (v.empty() || idx.size() < 3 || !GL::_glwnd) return; Array<Vertex> stripVerts; size_t n = v.size();
		for(size_t i = 0; i < idx.size(); ++i){ if (idx[i] < n) stripVerts.push(v[idx[i]]); } 
		RenderTriangleStrip(stripVerts, mvp, shinfo); }
	void RenderLineStripIdx(const Array<Vertex>& vertices, const Array<unsigned int>& idx, const Matrix4& mvp=Matrix4().setMatrix2DPreset(), const ShaderInfo& shinfo=Shaders::shDef){
		if(vertices.empty() || idx.size() < 2 || !GL::_glwnd) return; Array<Vertex> stripVerts; size_t n = vertices.size();
		for(size_t i = 0; i < idx.size(); ++i){ if(idx[i] < n) stripVerts.push(vertices[idx[i]]); }
		RenderLineStrip(stripVerts, mvp, shinfo); }
	// ===  ===
	
	void Texture::_renderTexRect(const Texture& tx, const Array<Vertex>& v, float x, float y, float w, float h, const Matrix4& mvp, float scale)
	{	ShaderInfo sh = Shaders::shTexRect; sh.tex = &tx; sh.hasUV = 0; 
		sh.uRect[0]=x; sh.uRect[1]=y; sh.uRect[2]=w*scale; sh.uRect[3]=h*scale; RenderTriangles(v, mvp, sh); }
	
	//typedef GLuint GLTexID; typedef GLuint GLBufID;
	struct _ModelData { bool inVRAM(){ return false; } };
		
	// === Модели и текстуры (базовая совместимость с интерфейсом) ===
	void _renderModelStatic(const _ModelData& mdata, unsigned int VBOlen, unsigned int IBOlen, unsigned int LnVBOlen,
		const Matrix4& mvp, const ShaderInfo& shinfo=Shaders::shDef){
		(void)mdata; (void)VBOlen; (void)IBOlen; (void)LnVBOlen; (void)mvp; (void)shinfo;
	}
#ifdef NCPP_GL_VERTEX_EXT
    void _renderModelTexture(const Array<Vertex>& v, const Array<unsigned int>& idx, const Texture& tx, const Matrix4& mvp=Matrix4().setMatrix2DPreset())
	{	ShaderInfo sh = Shaders::shTex; sh.tex = &tx; if(idx.empty()){ RenderTriangles(v, mvp, sh); }else{ RenderTrianglesIdx(v, idx, mvp, sh); } }
#endif
	void _pushModelVRAM(_ModelData& mdata, const Array<Vertex>& v, const Array<unsigned int>& idx, const Array<Vertex>& l){}
	//{ (void)mdata; (void)v; (void)idx; (void)l; }
	void _freeModelVRAM(_ModelData& mdata){}
} }