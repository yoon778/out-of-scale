#include "../../school/SchoolRenderer.h"
#include "../QuadMesh.h"
#include <GL/glfw3.h>
#include <GL/glm/gtc/matrix_transform.hpp>
#include <array>
#include <iostream>

int main(int argc,char** argv) {
    if(!glfwInit())return 2;
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    auto* window=glfwCreateWindow(800,600,"Quad render checks",nullptr,nullptr);
    if(!window){glfwTerminate();return 2;}
    glfwMakeContextCurrent(window);glewExperimental=GL_TRUE;
    if(glewInit()!=GLEW_OK){glfwDestroyWindow(window);glfwTerminate();return 2;}
    while(glGetError()!=GL_NO_ERROR){}
    int checks=0,failures=0;
    auto check=[&](bool ok,const char* label){++checks;if(!ok){++failures;std::cerr<<"FAIL "<<label<<'\n';}};
    {
        school::Renderer renderer;
        if(!renderer.initializeOverlay())return 2;
        glViewport(0,0,64,64);glDisable(GL_DEPTH_TEST);
        for(bool blend:{false,true})for(bool depthWrite:{false,true}) {
            glClearColor(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT);
            if(blend)glEnable(GL_BLEND);else glDisable(GL_BLEND);
            glBlendFuncSeparate(GL_ONE,GL_ZERO,GL_ZERO,GL_ONE);
            glDepthMask(depthWrite?GL_TRUE:GL_FALSE);
            renderer.begin(glm::mat4(1),{0,0,2});
            renderer.softShadow({0,0,0},{.9f,0,0},{0,.9f,0},{0,0,0});
            std::array<unsigned char,3> center{},edge{};
            glReadPixels(32,32,1,1,GL_RGB,GL_UNSIGNED_BYTE,center.data());
            glReadPixels(5,32,1,1,GL_RGB,GL_UNSIGNED_BYTE,edge.data());
            check(center[0]>180 && center[0]<220,"shadow blends over floor instead of opaque black");
            check(edge[0]>center[0]+20,"shadow fades toward edge");
            check(bool(glIsEnabled(GL_BLEND))==blend,"blend enable restored");
            GLboolean mask;glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);
            check(bool(mask)==depthWrite,"depth write restored");
            GLint src,dst,srcAlpha,dstAlpha;
            glGetIntegerv(GL_BLEND_SRC_RGB,&src);glGetIntegerv(GL_BLEND_DST_RGB,&dst);
            glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);
            check(src==GL_ONE && dst==GL_ZERO && srcAlpha==GL_ZERO && dstAlpha==GL_ONE,"blend factors restored");
        }
        check(glGetError()==GL_NO_ERROR,"no OpenGL error");
        if(argc>1) {
            glViewport(0,0,800,600);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);
            const auto mesh=quadmesh::stairs({0,-.18f,-10},{0,-7.2f,-30},4.8f,4.8f,.26f,.26f,40);
            const glm::vec3 eye(7,4,-5);
            const auto vp=glm::perspective(glm::radians(60.f),800.f/600.f,.1f,100.f)*glm::lookAt(eye,{0,-3,-20},{0,1,0});
            for(bool wire:{false,true}) {
                glClearColor(.12f,.16f,.19f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                renderer.begin(vp,eye);
                if(wire) {
                    // Show authoring edges only; GPU triangle diagonals are not topology edges.
                    for(const auto& face:mesh.faces)for(int e=0;e<4;++e)
                        renderer.line(mesh.vertices[face.vertices[e]],mesh.vertices[face.vertices[(e+1)%4]],.008f,{.8f,.9f,.8f});
                } else mesh.draw(renderer,{.53f,.55f,.5f});
                if(!wire)for(int i=0;i<40;++i)renderer.quad({0,-(i+1)*.18f+.003f,-10-(i+1)*.5f+.035f},{2.4f,0,0},{0,0,-.035f},{.77f,.68f,.35f});
                renderer.flush();renderer.saveFrame(std::string(argv[1])+(wire?"/stairs-wire.ppm":"/stairs-solid.ppm"),800,600);
            }
        }
    }
    glfwDestroyWindow(window);glfwTerminate();
    std::cout<<checks<<" checks, "<<failures<<" failures\n";return failures?1:0;
}
