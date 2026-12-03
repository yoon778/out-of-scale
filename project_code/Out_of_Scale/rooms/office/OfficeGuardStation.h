#pragma once
#include "OfficeOverlook.h"
#include <GL/glm/gtc/type_ptr.hpp>
#include <array>

namespace officeGuard {
inline constexpr int columns=4,channels=columns*3,feedWidth=384,feedHeight=172;
inline constexpr float watchSeconds=.8f;
inline constexpr float halfWidth=1.34f,halfHeight=halfWidth*feedHeight/feedWidth;
inline constexpr float columnOffset=1.48f,topRow=2.81f,bottomRow=1.41f;
struct Wall {
    glm::vec3 center,right,inward;
};
inline constexpr std::array<Wall,3> walls{{
    {{officeOverlook::guardCenter,0,officeOverlook::guardBack-.18f},{-1,0,0},{0,0,-1}},
    {{officeOverlook::guardEast-.19f,0,(officeOverlook::guardBack+officeOverlook::balconyEdgeZ)*.5f},{0,0,1},{-1,0,0}},
    {{officeOverlook::guardCenter,0,officeOverlook::balconyEdgeZ+.19f},{1,0,0},{0,0,1}}
}};
struct Channel {
    const wchar_t* name;
    glm::vec3 tint;
};
inline constexpr glm::vec3 exterior{.53f,.81f,.95f},interior{.66f,.90f,.69f},exitRoute{.99f,.80f,.53f};
inline constexpr std::array<Channel,channels> channel{{
    {L"외부 · 상부",exterior},{L"외부 · 펜로즈 정렬",exterior},{L"외부 · 착시 해제",exterior},{L"외부 · 반대 측면",exterior},
    {L"내부 · 첫 계단",interior},{L"내부 · 둘째 계단",interior},{L"내부 · 셋째 계단",interior},{L"내부 · 3F 계단참",interior},
    {L"동선 · EXIT 접근",exitRoute},{L"동선 · 열린 EXIT",exitRoute},{L"동선 · 출구 통로",exitRoute},{L"동선 · 발코니",exitRoute}
}};
inline glm::vec3 screen(int index,float floor) {
    const auto& wall=walls[index/columns];
    // The two Penrose comparison feeds occupy the top row together.
    constexpr std::array<int,4> comparisonSlots{{2,0,1,3}};
    const int slot=index<columns?comparisonSlots[index]:index%columns;
    return wall.center+glm::vec3(0,floor+(slot<2?topRow:bottomRow),0)+
        wall.right*(slot%2==0?-columnOffset:columnOffset);
}
inline bool watching(glm::vec3 eye,glm::vec3 direction,float floor) {
    const auto& wall=walls.front();
    const float approach=glm::dot(direction,wall.inward);
    const float distance=glm::dot(eye-wall.center,wall.inward);
    if(!officeOverlook::inGuardRoom(eye) || approach>=-.05f || distance<=0.f) return false;
    const auto hit=eye-direction*(distance/approach);
    return std::abs(glm::dot(hit-wall.center,wall.right))<=columnOffset+halfWidth &&
        hit.y>=floor+bottomRow-halfHeight-.17f && hit.y<=floor+topRow+halfHeight;
}
inline unsigned visibleWalls(const glm::mat4& vp,glm::vec3 eye,float floor) {
    unsigned mask=0;
    for(size_t index=0;index<walls.size();++index) {
        const auto& wall=walls[index];
        if(glm::dot(eye-wall.center,wall.inward)<=0.f) continue;
        const auto center=wall.center+glm::vec3(0,floor+(topRow+bottomRow)*.5f-.07f,0);
        const auto extent=glm::abs(wall.right)*(columnOffset+halfWidth+.08f)+glm::vec3(.08f,1.42f,.08f);
        if(school::Renderer::visible(vp,center,extent)) mask|=1u<<index;
    }
    return mask;
}

inline void drawRoom(const glm::mat4& vp,glm::vec3 eye,float base,school::Renderer& hud) {
    using namespace officeOverlook;
    const glm::vec3 concrete{.40f,.43f,.42f},frame{.12f,.19f,.18f};
    hud.begin(vp,eye);
    const auto box=[&](glm::vec3 p,glm::vec3 size,glm::vec3 color) {
        hud.box(p+glm::vec3(0,base,0),size,color);
    };
    const float width=guardEast-passageRight,depth=guardBack-balconyEdgeZ;
    box({guardCenter,1.83f,guardBack-.06f},{width,3.66f,.12f},concrete);
    box({guardEast-.065f,1.83f,(balconyEdgeZ+guardBack)*.5f},{.13f,3.66f,depth},concrete);
    box({guardCenter,3.66f,(balconyEdgeZ+guardBack)*.5f},{width,.18f,depth},concrete*.83f);
    box({guardCenter,1.83f,balconyEdgeZ+.06f},{width,3.66f,.12f},concrete);
    box({guardCenter,3.54f,-41.f},{2.15f,.09f,.23f},{.92f,.87f,.72f});
    box({9.66f,.70f,-38.77f},{1.42f,.095f,1.16f},{.50f,.36f,.23f});
    box({10.04f,.33f,-38.77f},{.56f,.66f,1.04f},frame);
    box({9.49f,.77f,-38.92f},{.34f,.06f,.44f},{.25f,.32f,.33f});
    box({9.94f,.84f,-38.55f},{.19f,.18f,.15f},{.62f,.62f,.52f});
    for(int index=0;index<channels;++index) {
        const auto p=screen(index,0);
        const auto& wall=walls[index/columns];
        const auto width=glm::abs(wall.right);
        const auto depth=glm::abs(wall.inward);
        box(p-wall.inward*.055f,width*(2.f*halfWidth+.11f)+glm::vec3(0,2.f*halfHeight+.145f,0)+depth*.095f,{.085f,.11f,.12f});
        box(p+glm::vec3(0,-halfHeight-.091f,0)+wall.inward*.005f,
            width*(2.f*halfWidth)+glm::vec3(0,.164f,0)+depth*.025f,{.075f,.112f,.128f});
    }
    hud.flush();
    for(int index=0;index<channels;++index) {
        const auto& wall=walls[index/columns];
        const auto p=screen(index,base)+glm::vec3(0,-halfHeight-.091f,0)+wall.inward*.021f;
        hud.label(channel[index].name,p,wall.right*.84f,{0,.068f,0},channel[index].tint);
    }
}

// One depth buffer is reused by all cameras. Each camera retains the last frame
// in its own texture so only the scheduled camera needs to be redrawn.
class MonitorFeeds {
public:
    MonitorFeeds()=default;
    MonitorFeeds(const MonitorFeeds&)=delete;
    MonitorFeeds& operator=(const MonitorFeeds&)=delete;
    ~MonitorFeeds() {
        if(program_) glDeleteProgram(program_);
        if(vao_) glDeleteVertexArrays(1,&vao_);
        if(framebuffer_) glDeleteFramebuffers(1,&framebuffer_);
        if(depth_) glDeleteRenderbuffers(1,&depth_);
        glDeleteTextures(channels,textures_.data());
    }
    template<class Draw>
    void update(float clock,unsigned visible,int liveChannel,Draw draw) {
        if(clock<nextRefresh_ || failed_ || !visible) return;
        const auto onVisibleWall=[visible](int index) { return index>=0 && (visible&(1u<<(index/columns))); };
        int index=-1;
        for(int channel=0;channel<channels;++channel) {
            if(!ready_[channel] && onVisibleWall(channel)) {
                index=channel;
                break;
            }
        }
        const bool initializing=index>=0;
        // Retire the old live image when the moon moves to a different camera.
        const bool retire=!initializing && lastLive_!=liveChannel && onVisibleWall(lastLive_);
        if(!initializing) index=retire?lastLive_:(onVisibleWall(liveChannel)?liveChannel:-1);
        if(index<0) return;
        nextRefresh_=clock+.075f;
        GLint read,drawBuffer,viewport[4],renderbuffer,texture,activeTexture;
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&drawBuffer);
        glGetIntegerv(GL_VIEWPORT,viewport);
        glGetIntegerv(GL_RENDERBUFFER_BINDING,&renderbuffer);
        glGetIntegerv(GL_ACTIVE_TEXTURE,&activeTexture);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
        const auto scissor=glIsEnabled(GL_SCISSOR_TEST);
        glDisable(GL_SCISSOR_TEST);
        if(!framebuffer_) initialize();
        if(!failed_) {
            glBindFramebuffer(GL_FRAMEBUFFER,framebuffer_);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,textures_[index],0);
            failed_=glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE;
            if(!failed_) {
                glViewport(0,0,feedWidth,feedHeight);
                glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
                glClearColor(.075f,.10f,.125f,1.f);
                glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                draw(index,index==liveChannel && (!initializing || lastLive_<0));
                ready_[index]=true;
                if(retire) lastLive_=-1;
                else if(index==liveChannel && (!initializing || lastLive_<0)) lastLive_=index;
            }
        }
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,drawBuffer);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
        glBindRenderbuffer(GL_RENDERBUFFER,renderbuffer);glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);glActiveTexture(activeTexture);
        if(scissor) glEnable(GL_SCISSOR_TEST);
    }
    void draw(const glm::mat4& vp,glm::vec3 eye,float floor) const {
        if(!program_ || !vao_) return;
        const unsigned visible=visibleWalls(vp,eye,floor);
        if(!visible) return;
        glEnable(GL_DEPTH_TEST);
        glUseProgram(program_);glBindVertexArray(vao_);glActiveTexture(GL_TEXTURE0);
        glUniformMatrix4fv(vp_,1,GL_FALSE,glm::value_ptr(vp));
        for(int index=0;index<channels;++index) {
            if(!ready_[index] || !(visible&(1u<<(index/columns)))) continue;
            const auto p=screen(index,floor);
            glUniform3fv(center_,1,glm::value_ptr(p));
            glUniform3fv(right_,1,glm::value_ptr(walls[index/columns].right));
            glBindTexture(GL_TEXTURE_2D,textures_[index]);glDrawArrays(GL_TRIANGLE_STRIP,0,4);
        }
    }
private:
    static GLuint compile(GLenum kind,const char* source) {
        const GLuint shader=glCreateShader(kind);
        glShaderSource(shader,1,&source,nullptr);glCompileShader(shader);
        GLint ok=0;glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
        if(ok) return shader;
        glDeleteShader(shader);return 0;
    }
    void initialize() {
        const GLuint vertex=compile(GL_VERTEX_SHADER,R"(#version 330 core
uniform mat4 vp;
uniform vec3 center;
uniform vec3 screenRight;
uniform vec2 halfSize;
out vec2 uv;
void main() {
    uv=vec2(gl_VertexID&1,gl_VertexID>>1);
    vec2 point=(uv*2.0-1.0)*halfSize;
    gl_Position=vp*vec4(center+screenRight*point.x+vec3(0,point.y,0),1.0);
})");
        const GLuint fragment=compile(GL_FRAGMENT_SHADER,R"(#version 330 core
uniform sampler2D cameraFeed;
in vec2 uv;
out vec4 pixel;
void main() {
    vec3 rgb=texture(cameraFeed,uv).rgb;
    pixel=vec4(clamp(rgb*vec3(.89,1.0,1.08)+vec3(.018,.031,.039),0.0,1.0),1.0);
})");
        if(vertex && fragment) {
            program_=glCreateProgram();
            glAttachShader(program_,vertex);glAttachShader(program_,fragment);glLinkProgram(program_);
            GLint linked=0;glGetProgramiv(program_,GL_LINK_STATUS,&linked);
            if(!linked) {glDeleteProgram(program_);program_=0;}
        }
        if(vertex) glDeleteShader(vertex);
        if(fragment) glDeleteShader(fragment);
        if(!program_) {failed_=true;return;}
        vp_=glGetUniformLocation(program_,"vp");center_=glGetUniformLocation(program_,"center");
        right_=glGetUniformLocation(program_,"screenRight");
        glUseProgram(program_);
        glUniform2f(glGetUniformLocation(program_,"halfSize"),halfWidth,halfHeight);
        glUniform1i(glGetUniformLocation(program_,"cameraFeed"),0);
        glGenVertexArrays(1,&vao_);
        glGenFramebuffers(1,&framebuffer_);glBindFramebuffer(GL_FRAMEBUFFER,framebuffer_);
        glGenRenderbuffers(1,&depth_);glBindRenderbuffer(GL_RENDERBUFFER,depth_);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,feedWidth,feedHeight);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth_);
        glGenTextures(channels,textures_.data());
        for(GLuint id:textures_) {
            glBindTexture(GL_TEXTURE_2D,id);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,feedWidth,feedHeight,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        }
    }
    std::array<GLuint,channels> textures_{};
    std::array<bool,channels> ready_{};
    GLuint framebuffer_=0,depth_=0,program_=0,vao_=0;
    GLint vp_=-1,center_=-1,right_=-1;
    int lastLive_=-1;
    float nextRefresh_=0.f;
    bool failed_=false;
};
}
