//#define USE_EXPERIMENTAL
//#define USE_VULKAN
#define USE_CPU_RENDER
#include "../../src/ncpp.cpp"
using namespace ncpp;
using namespace ncpp::GUI;
using namespace ncpp::GL;
#include "../tests-header.h"

App app; GLWindow glwnd; 
Matrix4 projection, view;

void GPURender(){ projection.setMatrix2DPreset(1, 100, 100);
    Array<Vertex> v; // 1. Создаем треугольник (координаты в пикселях, раз у нас Ortho)
    v.push(Vertex(15.0f,  5.0f, 0.0f, 0xFFFF0000)); // Красный
	v.push(Vertex( 5.0f, 20.0f, 0.0f, 0xFF00FF00)); // Зеленый
	v.push(Vertex(25.0f, 20.0f, 0.0f, 0xFF0000FF)); // Синий
	//glApp.updateProjection();

    GL::clear(0x222222); RenderTriangles(v, projection);
	
	Array<Vertex> arc; genArc(arc, 5, 0xFFFFFFFF, 30, 30, true, 10, 1.0f);
	RenderTriangles(arc, projection);
	arc.clear(); arc.push(Vertex(10,20)).push(Vertex(80,60));
	RenderLines(arc, projection);
}

bool initGLEx(){ glwnd.setContext(); bool loaded = GL::InitDefaultShaders(); if(!loaded) return false;
	//glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glEnable(GL_BLEND); return true;
	return true; }

int main(){ print(NCPP_COMPILE_INFO); print(os_version()); //VkInstance g_instance; VkPhysicalDevice g_physDev; VkDevice g_dev; VkQueue g_Queue;
    print("GPU Render API: "); print(NCPP_GPU_API); print("\n"); GL::initGL();
	#ifdef USE_VULKAN
	print("[GL::getDeviceNames()]: "); print(GL::getDeviceNames()); print("\n");
	#endif
	
	move(glwnd, GLWindow(&app, "GLWindow Test", 600, 100, 600, 600)); initGLEx();
	print("[GL Version]: "); print(GL::GLVersion()); print("\n");
	print("[GPU]: "); print(GL::getCurrentGPU()); print("\n");
	
	while(app.nextEvent()); GPURender(); glwnd.swapBuffers();
	//while(app.nextEvent());
	
	app.run(); return 0; }