#include "PauseMenu.h"

#include <windows.h>
#include <gdiplus.h>
#include <GL/glew.h>
#include <GL/glfw3.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

namespace {
constexpr int panelWidth = 420;
constexpr int panelHeight = 244;
constexpr RECT resumeButton{32, 89, 388, 143};
constexpr RECT quitButton{32, 154, 388, 208};
constexpr int titleWidth = 1672;
constexpr int titleHeight = 941;
constexpr RECT startButton{712, 751, 955, 819};
constexpr RECT titleQuitButton{712, 820, 955, 887};

struct TitleInput {
    const std::function<bool(int)>& selectRoom;
    bool shortcut = false;
    bool quitSelected = false;
    bool start = false;
};

constexpr char vertexSource[] = R"(#version 330 core
void main() {
    const vec2 vertices[3] = vec2[3](vec2(-1, -1), vec2(3, -1), vec2(-1, 3));
    gl_Position = vec4(vertices[gl_VertexID], 0, 1);
}
)";

constexpr char fragmentSource[] = R"(#version 330 core
uniform sampler2D menuTexture;
uniform vec4 panel;
uniform float frameHeight;
uniform vec4 hover;
uniform vec2 titleMarker;
uniform float entrance;
uniform bool grade;
uniform sampler2D sceneDepth;
uniform float closingTime;
out vec4 pixel;
// Hall dimensions are measured on the far wall of the 1672 x 941 title painting.
// Z=0 is the threshold. A unit of depth equals one source pixel on that wall.
const vec2 artSize = vec2(1672, 941);
const vec2 horizon = vec2(836, 650);
const float focal = 900.0;
const vec2 jamb = vec2(861, 573);
const vec2 leafSize = vec2(50, 101);

vec3 hallPaint(vec2 source, float t) {
    if (any(lessThan(source, vec2(0))) || any(greaterThanEqual(source, artSize)))
        return vec3(0.041, 0.072, 0.076);
    vec2 uv = source / artSize;
    vec3 color = texture(menuTexture, uv).rgb;
    bool letters = (source.x > 484.0 && source.x < 1204.0 && source.y > 207.0 && source.y < 358.0) ||
                   (source.x > 752.0 && source.x < 954.0 && source.y > 752.0 && source.y < 885.0);
    if (letters) {
        vec3 nearby = min(texture(menuTexture, (source + vec2(7,4)) / artSize).rgb,
                          texture(menuTexture, (source - vec2(5,8)) / artSize).rgb);
        color = mix(color, min(color, nearby), smoothstep(0.0, 0.12, t));
    }
    float marker = 1.0 - smoothstep(8.0, 9.5, dot(abs(source - titleMarker), vec2(1)));
    return mix(color, vec3(0.46, 0.91, 0.81), marker * (1.0 - smoothstep(0.0, 0.09, t)));
}

vec4 schoolDoorway(vec2 uv, float t) {
    float approach = smoothstep(0.0, 0.53, t);
    float crossDoor = smoothstep(0.53, 1.0, t);
    // Slow at the closed door, then carry the eye all the way across its plane.
    float eyeZ = -focal * exp(-1.98 * approach) + 181.0 * crossDoor;
    vec2 aim = mix(horizon, artSize * 0.5, approach);
    vec3 eye = vec3(horizon.x, mix(horizon.y, 623.0, approach), eyeZ);
    vec3 ray = vec3((uv * artSize - aim) / focal, 1);
    const float farHit = 1e6;
    float hallHit = farHit;
    if (eye.z < 0.0) {
        float back = -eye.z;
        vec2 wall = (eye + back * ray).xy;
        bool opening = wall.x > jamb.x - leafSize.x && wall.x < jamb.x &&
                       wall.y > jamb.y && wall.y < jamb.y + leafSize.y;
        if (!opening) hallHit = back;
        // Reproject the artwork separately on the side walls, ceiling and floor for parallax.
        if (abs(ray.x) > 0.00001) {
            float side = ((ray.x < 0.0 ? 735.0 : 939.0) - eye.x) / ray.x;
            if (side < back) hallHit = min(hallHit, side);
        }
        if (abs(ray.y) > 0.00001) {
            float horizontal = ((ray.y < 0.0 ? 517.0 : 675.0) - eye.y) / ray.y;
            if (horizontal < back) hallHit = min(hallHit, horizontal);
        }
    }

    // Intersect the actual swinging slab in hinge-local coordinates, including its latch edge.
    float swing = smoothstep(0.31, 0.75, t);
    float angle = radians(94.0) * swing;
    vec3 along = vec3(-cos(angle), 0, sin(angle));
    vec3 normal = vec3(sin(angle), 0, cos(angle));
    vec3 origin = eye - vec3(jamb, 0);
    vec3 localEye = vec3(dot(origin, along), origin.y, dot(origin, normal));
    vec3 localRay = vec3(dot(ray, along), ray.y, dot(ray, normal));
    vec3 safeRay = mix(vec3(-1), vec3(1), greaterThanEqual(localRay, vec3(0))) *
                   max(abs(localRay), vec3(0.000001));
    vec3 nearPlane = -localEye / safeRay;
    vec3 farPlane = (vec3(leafSize, 2.2) - localEye) / safeRay;
    vec3 entry = min(nearPlane, farPlane);
    vec3 leave = max(nearPlane, farPlane);
    float leafHit = max(max(entry.x, entry.y), entry.z);
    if (leafHit >= 0.0 && leafHit <= min(min(leave.x, leave.y), leave.z) && leafHit <= hallHit) {
        vec3 local = localEye + leafHit * localRay;
        vec2 face = vec2(jamb.x - local.x, jamb.y + local.y);
        vec3 paint = texture(menuTexture, clamp(face, jamb - vec2(leafSize.x-0.5,-0.5),
                                                jamb + vec2(-0.5,leafSize.y-0.5)) / artSize).rgb;
        if (entry.x > entry.z || entry.y > entry.z)
            return vec4(mix(vec3(0.12,0.19,0.17), vec3(0.46,0.47,0.35), local.z / 2.2), 1);
        // A metal lever remains attached to the moving panel as it turns edge-on.
        vec2 lever = abs(local.xy - vec2(44.0, 54.0)) - vec2(3.0, 0.65);
        float handle = 1.0 - smoothstep(-0.15, 0.35, max(lever.x, lever.y));
        paint = mix(paint, vec3(0.59,0.64,0.57), handle * approach);
        return vec4(paint * (1.0 - 0.34 * swing), 1);
    }
    if (hallHit == farHit) return vec4(0); // Only the unobstructed doorway exposes the live room.
    vec3 hit = eye + hallHit * ray;
    vec2 source = horizon + (hit.xy - horizon) * focal / (hit.z + focal);
    vec3 color = hallPaint(source, t);
    if (abs(hit.y - 675.0) < 0.01) {
        float spill = exp(-abs(hit.x - 835.0) / 27.0 + min(hit.z, 0.0) / 78.0);
        color += vec3(0.12,0.085,0.045) * swing * spill;
    }
    return vec4(color, 1);
}

void main() {
    if (grade) {
        vec2 size = vec2(textureSize(menuTexture, 0));
        vec2 pos = gl_FragCoord.xy / size;
        vec3 c = texture(menuTexture,pos).rgb;
        float d = texture(sceneDepth,pos).r;
        // Relative depth differences keep ink width independent of world scale.
        vec2 px = vec2(clamp(size.y/800.0,1.0,2.0)) / size;
        float edge = 0.0, contact = 0.0;
        const vec2 axis[4] = vec2[4](vec2(1,0),vec2(-1,0),vec2(0,1),vec2(0,-1));
        for (int i=0;i<4;++i) {
            vec2 stepUV=px*axis[i];
            float nearD=texture(sceneDepth,pos+stepUV).r;
            float farD=texture(sceneDepth,pos+stepUV*5.0).r;
            float delta=(d-nearD)/max(1.0-d,.0006);
            edge=max(edge,smoothstep(.05,.22,delta));
            float bend=(2.0*nearD-farD-d)/max(1.0-d,.0006);
            contact+=smoothstep(.004,.075,bend)*(1.0-smoothstep(.12,.6,bend));
        }
        float lum=dot(c,vec3(.2126,.7152,.0722));
        vec3 toned=mix(vec3(lum),c,.94)*vec3(1.02,1.005,.98);
        toned+=vec3(.005,.011,.013)*(1.0-lum);
        toned*=1.0-(.20*edge+.08*min(contact,1.6))*float(d<.99997);
        pixel=vec4(mix(toned,c,smoothstep(.82,1.,lum)),1);
        return;
    }
    vec2 uv = (vec2(gl_FragCoord.x, frameHeight - gl_FragCoord.y) - panel.xy) / panel.zw;
    if (closingTime > 0.0) {
        vec2 p = uv * artSize;
        float glow = exp(-length((p - vec2(836, 280)) * vec2(1.1, 0.8)) / 165.0);
        vec3 ink = vec3(.028,.064,.075) + vec3(.23,.17,.09)*glow;
        vec3 paper = texture(menuTexture, clamp(uv, 0.0, 1.0)).rgb;
        float delay = p.y < 420.0 ? 0.0 : (p.y < 730.0 ? .48 : 1.35);
        pixel = vec4(ink * smoothstep(0.0,1.0,closingTime) +
                     paper * smoothstep(delay,delay+.85,closingTime), 1.0);
        return;
    }
    if (entrance >= 0.0) {
        pixel = schoolDoorway(uv, entrance);
        return;
    }
    if (any(lessThan(uv, vec2(0))) || any(greaterThanEqual(uv, vec2(1)))) {
        pixel = vec4(0.022, 0.032, 0.035, 0.65);
        return;
    }
    vec3 color = texture(menuTexture, uv).rgb;
    vec2 menuPixel = uv * vec2(textureSize(menuTexture, 0));
    if (all(greaterThanEqual(menuPixel, hover.xy)) && all(lessThan(menuPixel, hover.zw))) {
        color = mix(color, vec3(0.83, 0.89, 0.87), 0.15);
    }
    if (titleMarker.x > 0.0) {
        vec2 offset = abs(menuPixel - titleMarker);
        float diamond = 1.0 - smoothstep(8.0, 9.5, offset.x + offset.y);
        color = mix(color, vec3(0.46, 0.91, 0.81), diamond);
    }
    pixel = vec4(color, 1.0);
}
)";

struct Panel {
    float x;
    float y;
    float scale;
};

Panel panelFor(int width, int height, bool title = false) {
    const float scale = title ? std::min(float(width) / titleWidth, float(height) / titleHeight)
                              : std::min(width / 1024.0f, height / 640.0f);
    return {(width - (title ? titleWidth : panelWidth) * scale) * 0.5f,
            (height - (title ? titleHeight : panelHeight) * scale) * 0.5f, scale};
}

bool contains(const RECT& rect, double x, double y) {
    return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
}

const RECT* buttonAtCursor(GLFWwindow* window, int width, int height, const Panel& panel, bool title = false) {
    int windowWidth = 0;
    int windowHeight = 0;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);
    if (windowWidth <= 0 || windowHeight <= 0 || panel.scale <= 0.0f) {
        return nullptr;
    }

    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(window, &x, &y);
    x = (x * width / windowWidth - panel.x) / panel.scale;
    y = (y * height / windowHeight - panel.y) / panel.scale;
    if (title) {
        if (contains(startButton, x, y)) return &startButton;
        return contains(titleQuitButton, x, y) ? &titleQuitButton : nullptr;
    }
    if (contains(resumeButton, x, y)) {
        return &resumeButton;
    }
    return contains(quitButton, x, y) ? &quitButton : nullptr;
}

GLuint compileShader(GLenum type, const char* source) {
    const GLuint shader = glCreateShader(type);
    if (!shader) {
        return 0;
    }
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint createMenuProgram() {
    const GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource);
    const GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    GLuint program = 0;
    if (vertex && fragment) {
        program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glLinkProgram(program);

        GLint linked = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE) {
            glDeleteProgram(program);
            program = 0;
        }
    }
    if (vertex) {
        glDeleteShader(vertex);
    }
    if (fragment) {
        glDeleteShader(fragment);
    }
    return program;
}

void fill(HDC dc, RECT rect, COLORREF color) {
    const HBRUSH brush = CreateSolidBrush(color);
    if (brush) {
        FillRect(dc, &rect, brush);
        DeleteObject(brush);
    }
}

bool drawLabel(HDC dc, const wchar_t* label, RECT rect, int size, int weight, COLORREF color, UINT align) {
    const HFONT font = CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE, HANGEUL_CHARSET,
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                  DEFAULT_PITCH | FF_DONTCARE, L"Malgun Gothic");
    if (!font) {
        return false;
    }
    const HGDIOBJ previousFont = SelectObject(dc, font);
    SetTextColor(dc, color);
    const bool drawn = DrawTextW(dc, label, -1, &rect, align | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX) > 0;
    SelectObject(dc, previousFont);
    DeleteObject(font);
    return drawn;
}

bool paintPause(HDC dc) {
    fill(dc, {0, 0, panelWidth, panelHeight}, RGB(74, 91, 89));
    fill(dc, {1, 1, panelWidth - 1, panelHeight - 1}, RGB(28, 39, 40));
    fill(dc, resumeButton, RGB(56, 91, 82));
    fill(dc, quitButton, RGB(61, 72, 73));
    return
        drawLabel(dc, L"일시정지", {32, 23, 388, 73}, 30, FW_BOLD, RGB(247, 248, 240), DT_LEFT) &&
        drawLabel(dc, L"이어하기", {49, 89, 250, 143}, 22, FW_SEMIBOLD, RGB(250, 250, 244), DT_LEFT) &&
        drawLabel(dc, L"Esc / Enter", {255, 89, 369, 143}, 15, FW_MEDIUM, RGB(224, 239, 232), DT_RIGHT) &&
        drawLabel(dc, L"종료", {49, 154, 250, 208}, 22, FW_SEMIBOLD, RGB(250, 250, 244), DT_LEFT) &&
        drawLabel(dc, L"Q", {255, 154, 369, 208}, 15, FW_MEDIUM, RGB(225, 232, 231), DT_RIGHT);
}

bool paintEnding(HDC dc) {
    fill(dc, {0,0,titleWidth,titleHeight}, RGB(0,0,0));
    // The last landing, the open door and the star from the school notebook.
    const COLORREF warm = RGB(223,204,163);
    fill(dc, {797,162,875,310}, warm);
    for (int i=0; i<4; ++i) {
        const int y = 310 + 12*i;
        fill(dc, {775-20*i,y,897+20*i,y+3}, RGB(160-24*i,152-20*i,127-15*i));
    }
    const POINT star[] = {{835,201},{847,241},{814,217},{855,217},{823,241},{835,201}};
    const auto pen = CreatePen(PS_SOLID, 3, RGB(92,101,86));
    const auto old = SelectObject(dc, pen);
    Polyline(dc, star, 6);
    SelectObject(dc, old);
    DeleteObject(pen);
    return drawLabel(dc, L"나가도 되나요?", {0,422,titleWidth,528}, 74, FW_BOLD, RGB(236,227,204), DT_CENTER) &&
           drawLabel(dc, L"김새누     ·     최윤서", {0,564,titleWidth,634}, 33, FW_MEDIUM, RGB(167,193,183), DT_CENTER) &&
           drawLabel(dc, L"처음 화면으로     Enter  /  클릭", {0,771,titleWidth,841}, 27, FW_MEDIUM, RGB(156,180,174), DT_CENTER);
}

bool paintTitle(HDC dc) {
    wchar_t module[32768]{};
    if (!GetModuleFileNameW(nullptr, module, 32768)) return false;
    const auto path = std::filesystem::path(module).parent_path() / "assets" / "title-night-corridor.png";

    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR token = 0;
    if (Gdiplus::GdiplusStartup(&token, &startup, nullptr) != Gdiplus::Ok) return false;
    bool drawn = false;
    {
        Gdiplus::Bitmap artwork(path.c_str());
        Gdiplus::Graphics graphics(dc);
        // Replace the baked-in diamond with adjacent floor so the selection can move.
        const Gdiplus::Rect markerPatch(732, 773, 24, 24);
        drawn = artwork.GetLastStatus() == Gdiplus::Ok &&
                graphics.DrawImage(&artwork, 0, 0, titleWidth, titleHeight) == Gdiplus::Ok &&
                graphics.DrawImage(&artwork, markerPatch, 707, 773, 24, 24, Gdiplus::UnitPixel) == Gdiplus::Ok;
    }
    Gdiplus::GdiplusShutdown(token);
    if (!drawn) std::wcerr << L"Cannot draw title artwork: " << path << L'\n';
    return drawn;
}

const RECT* titleButtonAtCursor(GLFWwindow* window) {
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    return buttonAtCursor(window, width, height, panelFor(width, height, true), true);
}

GLuint createMenuTexture(int width, int height, bool (*paint)(HDC)) {
    const HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) {
        return 0;
    }

    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* pixels = nullptr;
    const HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!bitmap) {
        DeleteDC(dc);
        return 0;
    }

    const HGDIOBJ previousBitmap = SelectObject(dc, bitmap);
    SetBkMode(dc, TRANSPARENT);
    const bool labeled = paint(dc);
    GdiFlush();

    GLuint texture = 0;
    if (labeled) {
        GLint previousTexture = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE, pixels);
        glBindTexture(GL_TEXTURE_2D, previousTexture);
    }

    SelectObject(dc, previousBitmap);
    DeleteObject(bitmap);
    DeleteDC(dc);
    return texture;
}

class OverlayState {
public:
    OverlayState() {
        glGetIntegerv(GL_CURRENT_PROGRAM, &program_);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vertexArray_);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTexture_);
        glGetIntegerv(GL_BLEND_SRC_RGB, &blendSrcRgb_);
        glGetIntegerv(GL_BLEND_DST_RGB, &blendDstRgb_);
        glGetIntegerv(GL_BLEND_SRC_ALPHA, &blendSrcAlpha_);
        glGetIntegerv(GL_BLEND_DST_ALPHA, &blendDstAlpha_);
        glGetIntegerv(GL_BLEND_EQUATION_RGB, &blendEquationRgb_);
        glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &blendEquationAlpha_);

        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture_);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    ~OverlayState() {
        glBindTexture(GL_TEXTURE_2D, texture_);
        glActiveTexture(activeTexture_);
        glUseProgram(program_);
        glBindVertexArray(vertexArray_);
        glBlendEquationSeparate(blendEquationRgb_, blendEquationAlpha_);
        glBlendFuncSeparate(blendSrcRgb_, blendDstRgb_, blendSrcAlpha_, blendDstAlpha_);
        restore(GL_DEPTH_TEST, depth_);
        restore(GL_SCISSOR_TEST, scissor_);
        restore(GL_CULL_FACE, cull_);
        restore(GL_BLEND, blend_);
    }

private:
    static void restore(GLenum capability, GLboolean enabled) {
        if (enabled) {
            glEnable(capability);
        } else {
            glDisable(capability);
        }
    }

    GLboolean depth_ = glIsEnabled(GL_DEPTH_TEST);
    GLboolean scissor_ = glIsEnabled(GL_SCISSOR_TEST);
    GLboolean cull_ = glIsEnabled(GL_CULL_FACE);
    GLboolean blend_ = glIsEnabled(GL_BLEND);
    GLint program_ = 0;
    GLint vertexArray_ = 0;
    GLint activeTexture_ = GL_TEXTURE0;
    GLint texture_ = 0;
    GLint blendSrcRgb_ = GL_ONE;
    GLint blendDstRgb_ = GL_ZERO;
    GLint blendSrcAlpha_ = GL_ONE;
    GLint blendDstAlpha_ = GL_ZERO;
    GLint blendEquationRgb_ = GL_FUNC_ADD;
    GLint blendEquationAlpha_ = GL_FUNC_ADD;
};
} // namespace

PauseMenu::~PauseMenu() {
    glDeleteTextures(2,sceneTextures_);
    if (titleTexture_) glDeleteTextures(1, &titleTexture_);
    if (texture_) {
        glDeleteTextures(1, &texture_);
    }
    if (vertexArray_) {
        glDeleteVertexArrays(1, &vertexArray_);
    }
    if (program_) {
        glDeleteProgram(program_);
    }
}

bool PauseMenu::initialize() {
    program_ = createMenuProgram();
    if (!program_) {
        return false;
    }
    texture_ = createMenuTexture(panelWidth, panelHeight, paintPause);
    if (!texture_) {
        return false;
    }
    glGenVertexArrays(1, &vertexArray_);
    panelLocation_ = glGetUniformLocation(program_, "panel");
    heightLocation_ = glGetUniformLocation(program_, "frameHeight");
    hoverLocation_ = glGetUniformLocation(program_, "hover");
    markerLocation_ = glGetUniformLocation(program_, "titleMarker");
    entranceLocation_ = glGetUniformLocation(program_, "entrance");
    gradeLocation_=glGetUniformLocation(program_,"grade");
    glGenTextures(2,sceneTextures_);
    GLint prior;
    glGetIntegerv(GL_CURRENT_PROGRAM,&prior);
    glUseProgram(program_);
    glUniform1i(glGetUniformLocation(program_,"sceneDepth"),1);
    // Binding our program can retire the previous scene's pending deletion.
    glUseProgram(glIsProgram(prior) ? prior : 0);
    return vertexArray_ != 0;
}

bool PauseMenu::isPaused() const {
    return paused_;
}

bool PauseMenu::showEnding(GLFWwindow* window, bool (*updateWindow)(GLFWwindow*)) {
    const GLuint texture = createMenuTexture(titleWidth, titleHeight, paintEnding);
    if (!texture) return false;
    const auto timeLocation = glGetUniformLocation(program_, "closingTime");
    glfwSetWindowTitle(window, "Out of Scale | End");
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    struct Input { bool ready = false, done = false; } input;
    glfwSetWindowUserPointer(window, &input);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
        if (action != GLFW_PRESS || !glfwGetWindowAttrib(w, GLFW_FOCUSED)) return;
        auto& state = *static_cast<Input*>(glfwGetWindowUserPointer(w));
        if (state.ready && (key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER || key == GLFW_KEY_ESCAPE))
            state.done = true;
    });
    glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int button, int action, int) {
        if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS || !glfwGetWindowAttrib(w, GLFW_FOCUSED)) return;
        auto& state = *static_cast<Input*>(glfwGetWindowUserPointer(w));
        if (state.ready) state.done = true;
    });
    const double start = glfwGetTime();
    while (!input.done && !glfwWindowShouldClose(window)) {
        updateWindow(window);
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        const float t = float(glfwGetTime() - start);
        if (width > 0 && height > 0) {
            glViewport(0,0,width,height);
            {
                const OverlayState state;
                glUseProgram(program_);
                glUniform1f(timeLocation, std::max(.0001f,t));
                drawMenu(window,width,height,texture,true);
                glUniform1f(timeLocation, 0.f);
            }
            glfwSwapBuffers(window);
            input.ready = t >= 1.35f;
        }
        glfwWaitEventsTimeout(t < 2.25f ? .01 : .2);
    }
    glfwSetKeyCallback(window, nullptr);
    glfwSetMouseButtonCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
    glDeleteTextures(1, &texture);
    return true;
}

bool PauseMenu::showTitle(GLFWwindow* window, bool (*restoreFullscreen)(GLFWwindow*),
                          const std::function<bool(int)>& selectRoom) {
    titleTexture_ = createMenuTexture(titleWidth, titleHeight, paintTitle);
    if (!titleTexture_) return false;

    TitleInput input{selectRoom};
    glfwSetWindowUserPointer(window, &input);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
        if (action != GLFW_PRESS || !glfwGetWindowAttrib(w, GLFW_FOCUSED)) return;
        auto& input = *static_cast<TitleInput*>(glfwGetWindowUserPointer(w));
        if (input.start) return;
        if (input.selectRoom(key)) {
            input.shortcut = true;
            input.start = true;
            return;
        }
        switch (key) {
        case GLFW_KEY_UP: case GLFW_KEY_DOWN: case GLFW_KEY_TAB:
            input.quitSelected = !input.quitSelected;
            break;
        case GLFW_KEY_ENTER: case GLFW_KEY_KP_ENTER:
            if (input.quitSelected) glfwSetWindowShouldClose(w, GLFW_TRUE);
            else input.start = true;
            break;
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(w, GLFW_TRUE);
            break;
        }
    });
    glfwSetCursorPosCallback(window, [](GLFWwindow* w, double, double) {
        if (const auto* button = titleButtonAtCursor(w)) {
            auto& input = *static_cast<TitleInput*>(glfwGetWindowUserPointer(w));
            input.quitSelected = button == &titleQuitButton;
        }
    });
    glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int button, int action, int) {
        if (action != GLFW_PRESS || button != GLFW_MOUSE_BUTTON_LEFT || !glfwGetWindowAttrib(w, GLFW_FOCUSED)) return;
        if (static_cast<TitleInput*>(glfwGetWindowUserPointer(w))->start) return;
        const auto* target = titleButtonAtCursor(w);
        if (target == &titleQuitButton) glfwSetWindowShouldClose(w, GLFW_TRUE);
        if (target == &startButton) static_cast<TitleInput*>(glfwGetWindowUserPointer(w))->start = true;
    });
    while (!input.start && !glfwWindowShouldClose(window)) {
        restoreFullscreen(window);
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width > 0 && height > 0) {
            glViewport(0, 0, width, height);
            glClearColor(0.075f, 0.145f, 0.153f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            drawMenu(window, width, height, titleTexture_, true, input.quitSelected);
            glfwSwapBuffers(window);
        }
        glfwWaitEventsTimeout(0.25);
    }
    glfwSetCursorPosCallback(window, nullptr);
    glfwSetKeyCallback(window, nullptr);
    glfwSetMouseButtonCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
    if (input.shortcut) {
        glDeleteTextures(1, &titleTexture_);
        titleTexture_ = 0;
    }
    return true;
}

bool PauseMenu::drawSchoolEntrance(GLFWwindow* window, int width, int height, float progress) {
    if (progress >= 1.0f) {
        glDeleteTextures(1, &titleTexture_);
        titleTexture_ = 0;
        return true;
    }
    drawMenu(window, width, height, titleTexture_, true, false, progress);
    return false;
}

void PauseMenu::setPaused(bool paused) {
    paused_ = paused;
}

bool PauseMenu::keyPressed(GLFWwindow* window, int key) {
    if (key == GLFW_KEY_ESCAPE) {
        setPaused(!paused_);
        return true;
    }
    if (!paused_) {
        return false;
    }
    if (key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) {
        setPaused(false);
        return true;
    }
    if (key == GLFW_KEY_Q) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        return true;
    }
    return false;
}

void PauseMenu::click(GLFWwindow* window) {
    if (!paused_) {
        return;
    }
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    const RECT* button = buttonAtCursor(window, width, height, panelFor(width, height));
    if (button == &resumeButton) {
        setPaused(false);
    } else if (button == &quitButton) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

void PauseMenu::draw(GLFWwindow* window, int width, int height) const {
    if (!paused_ || width <= 0 || height <= 0) {
        return;
    }
    drawMenu(window, width, height, texture_, false);
}

void PauseMenu::gradeScene(int width,int height) {
    if (width<=0 || height<=0) return;
    const OverlayState state;
    glUseProgram(program_);
    glBindVertexArray(vertexArray_);
    GLint previousDepth;
    glActiveTexture(GL_TEXTURE1);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&previousDepth);
    for (int i=1;i>=0;--i) {
        glActiveTexture(GL_TEXTURE0+i);
        glBindTexture(GL_TEXTURE_2D,sceneTextures_[i]);
        if (width!=sceneWidth_ || height!=sceneHeight_) {
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D,0,i?GL_DEPTH_COMPONENT24:GL_RGB8,width,height,0,
                         i?GL_DEPTH_COMPONENT:GL_RGB,i?GL_UNSIGNED_INT:GL_UNSIGNED_BYTE,nullptr);
        }
        glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,width,height);
    }
    sceneWidth_=width;
    sceneHeight_=height;
    glUniform1i(gradeLocation_,1);
    glDrawArrays(GL_TRIANGLES,0,3);
    glUniform1i(gradeLocation_,0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D,previousDepth);
    glActiveTexture(GL_TEXTURE0);
}

void PauseMenu::drawMenu(GLFWwindow* window, int width, int height, unsigned int texture, bool title,
                         bool quitSelected, float entrance) const {
    const Panel panel = panelFor(width, height, title);
    const RECT* hover = title ? nullptr : buttonAtCursor(window, width, height, panel);

    const OverlayState state;
    glUseProgram(program_);
    glBindVertexArray(vertexArray_);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform4f(panelLocation_, panel.x, panel.y, (title ? titleWidth : panelWidth) * panel.scale,
                (title ? titleHeight : panelHeight) * panel.scale);
    glUniform1f(heightLocation_, static_cast<float>(height));
    glUniform1f(entranceLocation_, entrance);
    glUniform2f(markerLocation_, title ? (quitSelected ? 779.0f : 744.0f) : 0.0f,
                quitSelected ? 853.0f : 785.0f);
    if (hover) {
        glUniform4f(hoverLocation_, static_cast<float>(hover->left), static_cast<float>(hover->top),
                    static_cast<float>(hover->right), static_cast<float>(hover->bottom));
    } else {
        glUniform4f(hoverLocation_, 0, 0, 0, 0);
    }
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
