#pragma once

#include <GL/glew.h>
#include <GL/glm/glm.hpp>
#include <array>
#include <map>
#include <string>
#include <vector>

namespace school {
struct Vertex {
    glm::vec3 position, normal, color;
    glm::vec2 uv;
};

// Room-owned renderer; it does not change the team's shared renderer.
class Renderer {
  public:
    Renderer() = default;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    ~Renderer();
    bool initialize();
    bool initializeOverlay();
    void begin(const glm::mat4& viewProjection, glm::vec3 eye, glm::vec4 clipPlane = {0, 0, 0, 1});
    bool visible(glm::vec3 center, glm::vec3 halfExtents) const;
    static bool visible(const glm::mat4& viewProjection, glm::vec3 center, glm::vec3 halfExtents);
    void box(glm::vec3 center, glm::vec3 size, glm::vec3 color, float yaw = 0);
    void quad(glm::vec3 center, glm::vec3 right, glm::vec3 up, glm::vec3 color);
    void triangle(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 color);
    void softShadow(glm::vec3 center, glm::vec3 right, glm::vec3 up, glm::vec3 color);
    void beginProjection(glm::vec3 origin, const glm::mat3& inverseRotation, glm::vec4 slideBounds,
                         float planeZ, const std::vector<float>& mask, int resolution,
                         const glm::mat3& artworkInverse, glm::vec4 artworkFrame, float brightness);
    void projectionStrokes(float opacity = 1);
    void projectionWash(float opacity);
    void opacity(float value);
    void projectedStroke(glm::vec3 a, glm::vec3 b, glm::vec3 normal, float width, glm::vec3 color);
    void endProjection();
    void line(glm::vec3 a, glm::vec3 b, float width, glm::vec3 color);
    void flush();
    void label(const std::wstring& text, glm::vec3 center, glm::vec3 right, glm::vec3 up,
               glm::vec3 color = {1, 1, 1});
    void sign(const std::wstring& text, glm::vec3 center, glm::vec3 right, glm::vec3 up);
    void masonryPaint(glm::vec3 projectionEye, float planeX, float amount);
    void printImage(const std::wstring& asset, glm::vec3 center, glm::vec3 right, glm::vec3 up);
    void mirror(glm::vec3 center, glm::vec3 right, glm::vec3 up, const glm::mat4& reflectedViewProjection);
    void beginReflection();
    void drawStaticClassroom(void (*build)(Renderer&));
    void endReflection(int width, int height);
    void overlay(int width, int height);
    void text(const std::wstring& value, float x, float y, float height,
              glm::vec3 color = {0.94f, 0.94f, 0.87f});
    float textWidth(const std::wstring& text, float height);
    void panel(float x, float y, float width, float height, glm::vec3 color);
    bool saveFrame(const std::string& path, int width, int height) const;
    static glm::vec3 reflectPoint(glm::vec3 p, glm::vec3 center, glm::vec3 normal);

  private:
    struct TextTexture {
        GLuint id = 0;
        float aspect = 1;
    };
    void appendQuad(glm::vec3 center, glm::vec3 right, glm::vec3 up, glm::vec3 color);
    TextTexture& textureFor(const std::wstring& text);
    void drawTexture(GLuint texture, int mode, glm::vec3 center, glm::vec3 right, glm::vec3 up,
                     glm::vec3 color, const glm::mat4& reflected);
    struct Uniforms {
        GLint viewProjection = -1;
        GLint eye = -1;
        GLint clipPlane = -1;
        GLint mode = -1;
        GLint image = -1;
        GLint opacity = -1;
        GLint projectorOrigin = -1;
        GLint projectorInverse = -1;
        GLint slideBounds = -1;
        GLint slidePlane = -1;
        GLint artworkInverse = -1;
        GLint artwork = -1;
        GLint artworkFrame = -1;
        GLint reflectedViewProjection = -1;
        GLint masonryAmount = -1;
    } uniforms_;
    GLuint program_ = 0, vertexArray_ = 0, vertexBuffer_ = 0;
    GLuint reflectionBuffer_ = 0, reflectionTexture_ = 0, reflectionDepth_ = 0;
    GLuint classroomArray_ = 0, classroomBuffer_ = 0;
    GLsizei classroomVertices_ = 0;
    GLuint projectionMask_ = 0;
    GLuint artworkTexture_ = 0;
    std::map<std::wstring, GLuint> printTextures_;
    std::array<glm::vec4, 7> viewPlanes_{};
    std::vector<Vertex> vertices_;
    std::map<std::wstring, TextTexture> textTextures_;
};
} // namespace school
