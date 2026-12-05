#pragma once
#include <GL/glew.h>
#include <GL/glm/glm.hpp>
#include <GL/glm/gtc/type_ptr.hpp>
#include <iostream>

// Office light and visibility passes reconstruct visible positions from the scene depth.
class OfficePortableLight {
public:
    static constexpr float roomStrength=.45f;
    OfficePortableLight()=default;
    OfficePortableLight(const OfficePortableLight&)=delete;
    OfficePortableLight& operator=(const OfficePortableLight&)=delete;
    ~OfficePortableLight() {
        if(program_) glDeleteProgram(program_);
        if(depth_) glDeleteTextures(1,&depth_);
        if(vao_) glDeleteVertexArrays(1,&vao_);
    }
    bool draw(const glm::mat4& vp,glm::vec3 eye,glm::vec3 emitter,float radius,float strength,
              glm::vec3 tint={.62f,.48f,.25f},float reach=6.5f,glm::vec3 beamDirection={},
              bool hideOccludedEmitter=false,bool reuseDepth=false) {
        return render(vp,eye,emitter,radius,strength,tint,reach,beamDirection,0.f,1.f,hideOccludedEmitter,reuseDepth);
    }
    bool limitVisibility(const glm::mat4& vp,glm::vec3 eye,float amount,float sightScale=1.f) {
        return render(vp,eye,{},0.f,0.f,{},0.f,{},amount,sightScale,false,false);
    }

private:
    bool render(const glm::mat4& vp,glm::vec3 eye,glm::vec3 emitter,float radius,float strength,
                glm::vec3 tint,float reach,glm::vec3 beamDirection,float visibility,float sightScale,
                bool hideOccludedEmitter,bool reuseDepth) {
        if(!program_ && !initialize()) return false;
        GLint viewport[4];glGetIntegerv(GL_VIEWPORT,viewport);
        if(viewport[2]<=0 || viewport[3]<=0) return true;
        GLint previousProgram,previousVao,previousActive,previousTexture;
        glGetIntegerv(GL_CURRENT_PROGRAM,&previousProgram);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&previousVao);
        glGetIntegerv(GL_ACTIVE_TEXTURE,&previousActive);glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&previousTexture);
        const auto wasDepth=glIsEnabled(GL_DEPTH_TEST),wasBlend=glIsEnabled(GL_BLEND);
        GLboolean depthMask;glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);
        GLint srcRGB,dstRGB,srcAlpha,dstAlpha,eqRGB,eqAlpha;
        glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB);glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);
        glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);
        glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRGB);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqAlpha);
        glBindTexture(GL_TEXTURE_2D,depth_);
        if(width_!=viewport[2] || height_!=viewport[3]) {
            width_=viewport[2];height_=viewport[3];
            glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,width_,height_,0,GL_DEPTH_COMPONENT,GL_FLOAT,nullptr);
            reuseDepth=false;
        }
        // The visibility pass does not write depth, so the following moon pass can sample its copy.
        if(!reuseDepth) glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,viewport[0],viewport[1],width_,height_);
        glUseProgram(program_);
        // The stairwell's projective lens makes this inverse badly conditioned in float: the depth
        // and constant columns nearly cancel. Folding them into the far-plane point and feeding the
        // exact 1-depth keeps reconstructed normals steady instead of a striped pattern.
        const auto precise=glm::inverse(glm::dmat4(vp));
        const glm::mat4 inverse(precise);
        const glm::vec4 farPoint(precise[2]+precise[3]);
        glUniformMatrix4fv(glGetUniformLocation(program_,"inverseVP"),1,GL_FALSE,glm::value_ptr(inverse));
        glUniform4fv(glGetUniformLocation(program_,"farPoint"),1,glm::value_ptr(farPoint));
        glUniformMatrix4fv(glGetUniformLocation(program_,"vp"),1,GL_FALSE,glm::value_ptr(vp));
        glUniform3fv(glGetUniformLocation(program_,"eye"),1,glm::value_ptr(eye));
        glUniform4f(glGetUniformLocation(program_,"emitter"),emitter.x,emitter.y,emitter.z,radius);
        glUniform1f(glGetUniformLocation(program_,"strength"),strength);
        glUniform3fv(glGetUniformLocation(program_,"lightTint"),1,glm::value_ptr(tint));
        glUniform1f(glGetUniformLocation(program_,"lightReach"),reach);
        glUniform1f(glGetUniformLocation(program_,"visibility"),visibility);
        glUniform1f(glGetUniformLocation(program_,"sightScale"),sightScale);
        glUniform1i(glGetUniformLocation(program_,"hideOccludedEmitter"),hideOccludedEmitter);
        glUniform3fv(glGetUniformLocation(program_,"beamDirection"),1,glm::value_ptr(beamDirection));
        glUniform2f(glGetUniformLocation(program_,"size"),float(width_),float(height_));
        glUniform1i(glGetUniformLocation(program_,"depthImage"),0);
        glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        if(visibility>0.f) glBlendFuncSeparate(GL_ZERO,GL_SRC_COLOR,GL_ZERO,GL_ONE);
        else glBlendFunc(GL_ONE,GL_ONE);
        glBindVertexArray(vao_);glDrawArrays(GL_TRIANGLES,0,3);
        glBindVertexArray(previousVao);glUseProgram(previousProgram);
        glBlendEquationSeparate(eqRGB,eqAlpha);glBlendFuncSeparate(srcRGB,dstRGB,srcAlpha,dstAlpha);
        if(!wasBlend) glDisable(GL_BLEND);
        if(wasDepth) glEnable(GL_DEPTH_TEST);
        glDepthMask(depthMask);
        glBindTexture(GL_TEXTURE_2D,previousTexture);glActiveTexture(previousActive);
        return true;
    }
    GLuint program_=0,depth_=0,vao_=0;
    int width_=0,height_=0;
    bool initialize() {
        const char* vertex=R"(#version 330 core
out vec2 uv;
void main() {
    vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    uv=p;gl_Position=vec4(p*2.0-1.0,0,1);
})";
        const char* fragment=R"(#version 330 core
in vec2 uv;
out vec4 pixel;
uniform sampler2D depthImage;
uniform mat4 inverseVP,vp;
uniform vec4 farPoint;
uniform vec3 eye;
uniform vec4 emitter;
uniform vec2 size;
uniform float strength;
uniform float lightReach,visibility,sightScale;
uniform bool hideOccludedEmitter;
uniform vec3 lightTint,beamDirection;
vec3 world(vec2 at) {
    // Same as inverseVP*vec4(ndc,depth*2-1,1), written around the far plane so 1-depth stays exact.
    float nearer=2.0*(1.0-texture(depthImage,at).r);
    vec4 p=inverseVP[0]*(at.x*2.0-1.0)+inverseVP[1]*(at.y*2.0-1.0)+farPoint-inverseVP[2]*nearer;
    return p.xyz/p.w;
}
void main() {
    vec3 p=world(uv);
    if(visibility>0.0) {
        float distanceFactor=mix(.48,1.0,visibility);
        float nearField=1.0-smoothstep(2.6,7.4,length(p-eye)*distanceFactor/sightScale);
        vec2 screen=(uv*2.0-1.0)*vec2(1.0,.82);
        float peripheral=1.0-.53*smoothstep(.35,1.17,length(screen));
        float transmission=mix(1.0,max(.045,nearField*peripheral),visibility);
        pixel=vec4(vec3(transmission),1.0);
        return;
    }
    vec3 toLight=emitter.xyz-p;
    float distanceToLight=length(toLight);
    vec3 normal=normalize(cross(dFdx(p),dFdy(p)));
    if(dot(normal,eye-p)<0) normal=-normal;
    vec3 towardLight=toLight/max(distanceToLight,.001);
    float facing=max(0.0,dot(normal,towardLight));
    float falloff=pow(1.0-smoothstep(0.0,lightReach,distanceToLight),2.0)/(1.0+.35*distanceToLight*distanceToLight);
    float beam=dot(beamDirection,beamDirection)>.5?smoothstep(.74,.93,dot(-towardLight,beamDirection)):1.0;
    // Diffuse spill only; avoid unstable screen-space shadow silhouettes at step edges.
    float outsideEmitter=step(emitter.w*1.05,distanceToLight);
    vec3 light=lightTint*strength*falloff*facing*outsideEmitter*beam;
    // Soft halo is depth-tested against both the centre and each covered pixel.
    vec4 center=vp*vec4(emitter.xyz,1);
    if(center.w>0) {
        vec2 centerUV=center.xy/center.w*.5+.5;
        if(all(greaterThanEqual(centerUV,vec2(0))) && all(lessThanEqual(centerUV,vec2(1)))) {
            vec3 right=normalize(cross(emitter.xyz-eye,vec3(0,1,0)));
            vec4 edge=vp*vec4(emitter.xyz+right*emitter.w,1);
            float screenRadius=max(1.0,length((edge.xy/edge.w*.5+.5-centerUV)*size));
            float r=length((uv-centerUV)*size)/screenRadius;
            float front=length(emitter.xyz-eye)-emitter.w;
            float clearCenter=step(front-.08,length(world(centerUV)-eye));
            if(hideOccludedEmitter) light*=clearCenter;
            float clearPixel=step(front-.10,length(p-eye));
            light+=vec3(1.0,.80,.40)*exp(-r*r*1.5)*.09*clearCenter*clearPixel;
        }
    }
    pixel=vec4(light,0);
})";
        auto compile=[](GLenum kind,const char* source) {
            GLuint shader=glCreateShader(kind);glShaderSource(shader,1,&source,nullptr);glCompileShader(shader);
            GLint ok=0;glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
            if(!ok) { char log[2048]{};glGetShaderInfoLog(shader,sizeof(log),nullptr,log);std::cerr<<log<<'\n';glDeleteShader(shader);return GLuint(0); }
            return shader;
        };
        const GLuint v=compile(GL_VERTEX_SHADER,vertex),f=compile(GL_FRAGMENT_SHADER,fragment);
        if(!v || !f) { if(v) glDeleteShader(v);if(f) glDeleteShader(f);return false; }
        program_=glCreateProgram();glAttachShader(program_,v);glAttachShader(program_,f);glLinkProgram(program_);
        glDeleteShader(v);glDeleteShader(f);
        GLint ok=0;glGetProgramiv(program_,GL_LINK_STATUS,&ok);
        if(!ok) { char log[2048]{};glGetProgramInfoLog(program_,sizeof(log),nullptr,log);std::cerr<<log<<'\n';glDeleteProgram(program_);program_=0;return false; }
        glGenVertexArrays(1,&vao_);glGenTextures(1,&depth_);
        GLint binding;glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding);
        glBindTexture(GL_TEXTURE_2D,depth_);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D,binding);return true;
    }
};
