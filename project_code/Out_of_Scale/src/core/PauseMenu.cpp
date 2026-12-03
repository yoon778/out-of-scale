#include "PauseMenu.h"

#include <windows.h>
#include <gdiplus.h>
#include <GL/glew.h>
#include <GL/glfw3.h>

#include <algorithm>
#include <filesystem>
#include <initializer_list>
#include <iostream>

namespace {
// The pause layer has no box: text and the ◆ marker sit straight on the dimmed game view,
// in the same style as the title screen.
constexpr int panelWidth = 820;
constexpr int panelHeight = 500;
enum PauseRow { resumeRow, controlsRow, quitRow, pauseRowCount };
constexpr RECT pauseRows[pauseRowCount]{
    {280, 178, 540, 234}, {280, 240, 540, 296}, {280, 302, 540, 358},
};
struct PausePaint {
    bool controls = false;
    int selected = resumeRow;
} pausePaint;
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
uniform float pauseLayer;
uniform vec2 titleMarker;
uniform float entrance;
uniform float doorLight;
uniform float credits;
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
    if (hallHit == farHit) return vec4(1); // The open doorway glows white; the room fades in after crossing.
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
    if (doorLight > 0.0) {
        pixel = vec4(1.0, 1.0, 1.0, doorLight);
        return;
    }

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
    if (credits > 0.0) {
        // Only the lettering is drawn, so the credits can rise while the last view darkens.
        bool inside = all(greaterThanEqual(uv, vec2(0))) && all(lessThan(uv, vec2(1)));
        vec3 ink = inside ? texture(menuTexture, uv).rgb : vec3(0.0);
        float cover = clamp(max(ink.r, max(ink.g, ink.b)) * 1.4, 0.0, 1.0);
        pixel = vec4(ink / max(cover, 0.001), cover);
        return;
    }
    bool inside = all(greaterThanEqual(uv, vec2(0))) && all(lessThan(uv, vec2(1)));
    if (pauseLayer > 0.5) {
        // Light text painted on black: add it over one even, dark veil with no panel edge.
        const vec3 veil = vec3(0.012, 0.020, 0.024);
        vec3 ink = inside ? texture(menuTexture, uv).rgb : vec3(0.0);
        float cover = clamp(max(ink.r, max(ink.g, ink.b)) * 1.4, 0.0, 1.0);
        pixel = vec4(ink + veil * (1.0 - cover), mix(0.8, 1.0, cover));
        return;
    }
    if (!inside) {
        pixel = vec4(0.022, 0.032, 0.035, 0.65);
        return;
    }
    vec3 color = texture(menuTexture, uv).rgb;
    vec2 menuPixel = uv * vec2(textureSize(menuTexture, 0));
    vec2 offset = abs(menuPixel - titleMarker);
    float diamond = 1.0 - smoothstep(8.0, 9.5, offset.x + offset.y);
    color = mix(color, vec3(0.46, 0.91, 0.81), diamond);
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

// Cursor position in the panel's own pixel units, if the window has a usable size.
bool cursorInPanel(GLFWwindow* window, int width, int height, const Panel& panel, double& x, double& y) {
    int windowWidth = 0;
    int windowHeight = 0;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);
    if (windowWidth <= 0 || windowHeight <= 0 || panel.scale <= 0.0f) {
        return false;
    }
    glfwGetCursorPos(window, &x, &y);
    x = (x * width / windowWidth - panel.x) / panel.scale;
    y = (y * height / windowHeight - panel.y) / panel.scale;
    return true;
}

const RECT* titleButtonAt(GLFWwindow* window, int width, int height, const Panel& panel) {
    double x = 0.0;
    double y = 0.0;
    if (!cursorInPanel(window, width, height, panel, x, y)) return nullptr;
    if (contains(startButton, x, y)) return &startButton;
    return contains(titleQuitButton, x, y) ? &titleQuitButton : nullptr;
}

int pauseRowAtCursor(GLFWwindow* window) {
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    double x = 0.0;
    double y = 0.0;
    if (!cursorInPanel(window, width, height, panelFor(width, height), x, y)) return -1;
    for (int row = 0; row < pauseRowCount; ++row)
        if (contains(pauseRows[row], x, y)) return row;
    return -1;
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

constexpr COLORREF pauseInk = RGB(244, 245, 238);
constexpr COLORREF pauseMuted = RGB(118, 132, 130);
constexpr COLORREF pauseHint = RGB(96, 110, 108);
constexpr Gdiplus::ARGB pauseAccent = 0xFF75E8CF;  // the title screen's mint marker

// Mint accents (title rule and the selection diamond) drawn with anti-aliasing.
bool paintPauseAccents(HDC dc, int ruleY, int markedRow) {
    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR token = 0;
    if (Gdiplus::GdiplusStartup(&token, &startup, nullptr) != Gdiplus::Ok) return false;
    {
        Gdiplus::Graphics graphics(dc);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::SolidBrush accent{Gdiplus::Color(pauseAccent)};
        graphics.FillRectangle(&accent, panelWidth / 2 - 22, ruleY, 44, 3);
        if (markedRow >= 0) {
            const auto& row = pauseRows[markedRow];
            const float x = row.left + 14.0f;
            const float y = (row.top + row.bottom) * 0.5f;
            const Gdiplus::PointF diamond[]{{x, y - 9.0f}, {x + 9.0f, y}, {x, y + 9.0f}, {x - 9.0f, y}};
            graphics.FillPolygon(&accent, diamond, 4);
        }
    }
    Gdiplus::GdiplusShutdown(token);
    return true;
}

bool paintPauseMenu(HDC dc) {
    constexpr const wchar_t* labels[pauseRowCount]{L"이어하기", L"조작법", L"게임 종료"};
    if (!paintPauseAccents(dc, 138, pausePaint.selected) ||
        !drawLabel(dc, L"일시정지", {0, 66, panelWidth, 128}, 46, FW_BOLD, pauseInk, DT_CENTER))
        return false;
    for (int row = 0; row < pauseRowCount; ++row) {
        const auto& rect = pauseRows[row];
        const bool selected = row == pausePaint.selected;
        if (!drawLabel(dc, labels[row], {rect.left + 40, rect.top, rect.right, rect.bottom}, 28,
                       selected ? FW_BOLD : FW_SEMIBOLD, selected ? pauseInk : pauseMuted, DT_LEFT))
            return false;
    }
    return drawLabel(dc, L"↑ ↓  선택     Enter  확인     Esc  계속하기", {0, 402, panelWidth, 430}, 15,
                     FW_NORMAL, pauseHint, DT_CENTER);
}

// A keyboard fragment and a mouse; keys used in the game glow mint and say what they do.
struct KeyCap {
    const wchar_t* label;
    const wchar_t* action;  // nullptr for keys the game does not use
    float units;
};
struct KeyRow {
    int y;
    std::initializer_list<KeyCap> keys;
};
const KeyRow keyboardRows[]{
    {118, {{L"Esc", L"멈춤", 1.0f}}},
    {180, {{L"Tab", nullptr, 1.5f}, {L"Q", nullptr, 1.0f}, {L"W", L"앞", 1.0f}, {L"E", L"집기", 1.0f},
           {L"R", L"회전", 1.0f}, {L"T", nullptr, 1.0f}}},
    {236, {{L"Caps", nullptr, 1.8f}, {L"A", L"왼쪽", 1.0f}, {L"S", L"뒤", 1.0f}, {L"D", L"오른쪽", 1.0f},
           {L"F", nullptr, 1.0f}, {L"G", nullptr, 1.0f}}},
    {292, {{L"Shift", nullptr, 2.3f}, {L"Z", nullptr, 1.0f}, {L"X", nullptr, 1.0f}, {L"C", nullptr, 1.0f},
           {L"V", nullptr, 1.0f}}},
    {348, {{L"Ctrl", nullptr, 1.3f}, {L"Alt", nullptr, 1.2f}, {L"Space   점프", L"", 4.5f}}},
};
constexpr int keyLeft = 48;
constexpr int keyUnit = 52;
constexpr int keyHeight = 50;
constexpr int mouseX = 560;
constexpr int mouseY = 150;
constexpr int mouseWidth = 120;
constexpr int mouseHeight = 190;

template<class Visit>
void forEachKey(Visit visit) {
    for (const auto& row : keyboardRows) {
        float x = keyLeft;
        for (const auto& key : row.keys) {
            const int width = static_cast<int>(key.units * keyUnit) - 6;
            visit(RECT{static_cast<int>(x), row.y, static_cast<int>(x) + width, row.y + keyHeight}, key);
            x += key.units * keyUnit;
        }
    }
}

void roundedPath(Gdiplus::GraphicsPath& path, float x, float y, float width, float height, float radius) {
    const float d = radius * 2.0f;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + width - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + width - d, y + height - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + height - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

bool paintControlShapes(HDC dc) {
    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR token = 0;
    if (Gdiplus::GdiplusStartup(&token, &startup, nullptr) != Gdiplus::Ok) return false;
    {
        Gdiplus::Graphics graphics(dc);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::SolidBrush accent{Gdiplus::Color(pauseAccent)};
        graphics.FillRectangle(&accent, panelWidth / 2 - 22, 92, 44, 3);

        Gdiplus::SolidBrush idleFill(Gdiplus::Color(255, 26, 32, 34));
        Gdiplus::SolidBrush activeFill(Gdiplus::Color(255, 34, 92, 80));
        Gdiplus::Pen idleEdge(Gdiplus::Color(255, 60, 70, 70), 1.5f);
        Gdiplus::Pen activeEdge(Gdiplus::Color(pauseAccent), 2.0f);
        forEachKey([&](const RECT& rect, const KeyCap& key) {
            Gdiplus::GraphicsPath cap;
            roundedPath(cap, float(rect.left), float(rect.top), float(rect.right - rect.left),
                        float(rect.bottom - rect.top), 7.0f);
            graphics.FillPath(key.action ? &activeFill : &idleFill, &cap);
            graphics.DrawPath(key.action ? &activeEdge : &idleEdge, &cap);
        });

        // Mouse body, button split, mint wheel and the four look directions around it.
        Gdiplus::GraphicsPath body;
        roundedPath(body, mouseX, mouseY, mouseWidth, mouseHeight, mouseWidth * 0.46f);
        Gdiplus::SolidBrush bodyFill(Gdiplus::Color(255, 26, 34, 36));
        Gdiplus::Pen bodyEdge(Gdiplus::Color(255, 150, 170, 166), 2.0f);
        graphics.FillPath(&bodyFill, &body);
        graphics.DrawPath(&bodyEdge, &body);
        const float centerX = mouseX + mouseWidth * 0.5f;
        graphics.DrawLine(&bodyEdge, centerX, float(mouseY), centerX, mouseY + 72.0f);
        graphics.DrawLine(&bodyEdge, mouseX + 2.0f, mouseY + 72.0f, mouseX + mouseWidth - 2.0f, mouseY + 72.0f);
        Gdiplus::GraphicsPath wheel;
        roundedPath(wheel, centerX - 8.0f, mouseY + 20.0f, 16.0f, 36.0f, 7.0f);
        graphics.FillPath(&accent, &wheel);
        const float centerY = mouseY + mouseHeight * 0.5f;
        const auto arrow = [&](float x, float y, float dx, float dy) {
            const Gdiplus::PointF tip{x + dx * 10.0f, y + dy * 10.0f};
            const Gdiplus::PointF left{x - dy * 8.0f, y + dx * 8.0f};
            const Gdiplus::PointF right{x + dy * 8.0f, y - dx * 8.0f};
            const Gdiplus::PointF triangle[]{tip, left, right};
            graphics.FillPolygon(&accent, triangle, 3);
        };
        arrow(mouseX - 26.0f, centerY, -1.0f, 0.0f);
        arrow(mouseX + mouseWidth + 26.0f, centerY, 1.0f, 0.0f);
        arrow(centerX, mouseY - 24.0f, 0.0f, -1.0f);
        arrow(centerX, mouseY + mouseHeight + 24.0f, 0.0f, 1.0f);
    }
    Gdiplus::GdiplusShutdown(token);
    return true;
}

bool paintPauseControls(HDC dc) {
    if (!paintControlShapes(dc) ||
        !drawLabel(dc, L"조작법", {0, 28, panelWidth, 82}, 38, FW_BOLD, pauseInk, DT_CENTER))
        return false;
    bool drawn = true;
    forEachKey([&](const RECT& rect, const KeyCap& key) {
        const bool active = key.action != nullptr;
        if (active && *key.action) {
            // Key letter on top, its job underneath in small mint text.
            drawn &= drawLabel(dc, key.label, {rect.left, rect.top + 3, rect.right, rect.top + 28}, 18, FW_BOLD,
                               pauseInk, DT_CENTER);
            drawn &= drawLabel(dc, key.action, {rect.left, rect.top + 26, rect.right, rect.bottom - 3}, 11,
                               FW_SEMIBOLD, RGB(150, 240, 220), DT_CENTER);
        } else {
            drawn &= drawLabel(dc, key.label, rect, active ? 18 : 14, active ? FW_BOLD : FW_NORMAL,
                               active ? pauseInk : RGB(92, 104, 102), DT_CENTER);
        }
    });
    constexpr int mouseCenter = mouseX + mouseWidth / 2;
    return drawn &&
        drawLabel(dc, L"움직이기  ·  둘러보기", {mouseCenter - 130, 384, mouseCenter + 130, 408}, 16,
                  FW_SEMIBOLD, RGB(226, 230, 224), DT_CENTER) &&
        drawLabel(dc, L"휠 굴리기  ·  물건 크기 조절", {mouseCenter - 130, 410, mouseCenter + 130, 434}, 16,
                  FW_SEMIBOLD, RGB(226, 230, 224), DT_CENTER) &&
        drawLabel(dc, L"E로 문 열기·물건 집기/놓기  ·  들고 있을 때 휠로 크기, R로 회전", {0, 414, 470, 438}, 13,
                  FW_NORMAL, pauseMuted, DT_CENTER) &&
        drawLabel(dc, L"Esc · Enter · 클릭  돌아가기", {0, 458, panelWidth, 484}, 15, FW_NORMAL,
                  pauseHint, DT_CENTER);
}

bool paintPause(HDC dc) {
    return pausePaint.controls ? paintPauseControls(dc) : paintPauseMenu(dc);
}

constexpr int creditsWidth = 900;
constexpr int creditsHeight = 1700;
float creditsLastLineCenter = creditsHeight * 0.5f;  // set while painting the credits

bool paintCredits(HDC dc) {
    RECT all{0, 0, creditsWidth, creditsHeight};
    const HBRUSH black = CreateSolidBrush(RGB(0, 0, 0));
    if (black) {
        FillRect(dc, &all, black);
        DeleteObject(black);
    }
    struct Line {
        const wchar_t* text;
        int size;
        int weight;
        COLORREF color;
        int gapAfter;
    };
    constexpr COLORREF heading = RGB(117, 232, 207);
    constexpr COLORREF body = RGB(236, 238, 232);
    constexpr COLORREF quiet = RGB(150, 166, 162);
    constexpr Line lines[]{
        {L"나가도 되나요?", 54, FW_BOLD, body, 6},
        {L"OUT OF SCALE", 20, FW_SEMIBOLD, quiet, 120},
        {L"기획 · 개발", 18, FW_SEMIBOLD, heading, 18},
        {L"김새누  —  팀장 · 학교 · 회사", 28, FW_SEMIBOLD, body, 12},
        {L"최윤서  —  군대 · 내 방 · 엔딩", 28, FW_SEMIBOLD, body, 90},
        {L"함께", 18, FW_SEMIBOLD, heading, 18},
        {L"전체 동선 · 통합 테스트 · 보고서 · 발표", 24, FW_NORMAL, body, 90},
        {L"사운드", 18, FW_SEMIBOLD, heading, 18},
        {L"발소리 · 착지음  —  Oculus Audio Pack 01, Oculus VR, LLC", 22, FW_NORMAL, body, 8},
        {L"CC BY 4.0 · 필터 · 음량 조정 후 사용", 18, FW_NORMAL, quiet, 90},
        {L"AI 협업", 18, FW_SEMIBOLD, heading, 18},
        {L"OpenAI Codex · Claude Code", 24, FW_NORMAL, body, 90},
        {L"만든 곳", 18, FW_SEMIBOLD, heading, 18},
        {L"컴퓨터그래픽스 프로젝트 · 2026", 24, FW_NORMAL, body, 8},
        {L"C++20 · OpenGL · GLFW · GLEW · GLM", 18, FW_NORMAL, quiet, 260},
        {L"플레이해 주셔서 감사합니다", 34, FW_SEMIBOLD, body, 0},
    };
    int y = 40;
    for (const auto& line : lines) {
        const int height = line.size + 18;
        if (!drawLabel(dc, line.text, {0, y, creditsWidth, y + height}, line.size, line.weight, line.color, DT_CENTER))
            return false;
        creditsLastLineCenter = y + height * 0.5f;
        y += height + line.gapAfter;
    }
    return y <= creditsHeight;
}

void fill(HDC dc, RECT rect, COLORREF color) {
    const HBRUSH brush = CreateSolidBrush(color);
    if (brush) {
        FillRect(dc, &rect, brush);
        DeleteObject(brush);
    }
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
    return titleButtonAt(window, width, height, panelFor(width, height, true));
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
    if (creditsTexture_) glDeleteTextures(1, &creditsTexture_);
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
    pauseLayerLocation_ = glGetUniformLocation(program_, "pauseLayer");
    markerLocation_ = glGetUniformLocation(program_, "titleMarker");
    entranceLocation_ = glGetUniformLocation(program_, "entrance");
    doorLightLocation_ = glGetUniformLocation(program_, "doorLight");
    creditsLocation_ = glGetUniformLocation(program_, "credits");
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
        // Wake regularly so the title music can fade in without input; window fitting
        // still checks the monitor at most every 0.25 s on its own.
        glfwWaitEventsTimeout(1.0 / 30.0);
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
    // Every pause opens on the menu with "resume" selected.
    if (paused && !paused_) {
        selected_ = resumeRow;
        primeCursor_ = true;
    }
    paused_ = paused;
    showingControls_ = false;
}

void PauseMenu::activate(GLFWwindow* window, int row) {
    if (row == resumeRow) {
        setPaused(false);
    } else if (row == controlsRow) {
        showingControls_ = true;
    } else if (row == quitRow) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

bool PauseMenu::keyPressed(GLFWwindow* window, int key) {
    if (key == GLFW_KEY_ESCAPE) {
        if (paused_ && showingControls_) {
            showingControls_ = false;
        } else {
            setPaused(!paused_);
        }
        return true;
    }
    if (!paused_) {
        return false;
    }
    const bool confirm = key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER || key == GLFW_KEY_SPACE;
    if (showingControls_) {
        if (confirm || key == GLFW_KEY_BACKSPACE) showingControls_ = false;
        return confirm || key == GLFW_KEY_BACKSPACE;
    }
    switch (key) {
    case GLFW_KEY_UP: case GLFW_KEY_W:
        selected_ = (selected_ + pauseRowCount - 1) % pauseRowCount;
        return true;
    case GLFW_KEY_DOWN: case GLFW_KEY_S: case GLFW_KEY_TAB:
        selected_ = (selected_ + 1) % pauseRowCount;
        return true;
    case GLFW_KEY_Q:
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        return true;
    default:
        if (!confirm) return false;
        activate(window, selected_);
        return true;
    }
}

void PauseMenu::click(GLFWwindow* window) {
    if (!paused_) {
        return;
    }
    if (showingControls_) {
        showingControls_ = false;
        return;
    }
    const int row = pauseRowAtCursor(window);
    if (row >= 0) activate(window, row);
}

void PauseMenu::draw(GLFWwindow* window, int width, int height) {
    if (!paused_ || width <= 0 || height <= 0) {
        return;
    }
    // A moving mouse picks the row under it; a still cursor leaves keyboard selection alone.
    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(window, &x, &y);
    // The first frame of a pause only records where the released cursor appeared.
    const bool moved = !primeCursor_ && (x != cursorX_ || y != cursorY_);
    primeCursor_ = false;
    cursorX_ = x;
    cursorY_ = y;
    if (moved && !showingControls_) {
        if (const int row = pauseRowAtCursor(window); row >= 0) selected_ = row;
    }
    if (paintedSelected_ != selected_ || paintedControls_ != showingControls_) {
        pausePaint = {showingControls_, selected_};
        if (const unsigned int fresh = createMenuTexture(panelWidth, panelHeight, paintPause)) {
            if (texture_) glDeleteTextures(1, &texture_);
            texture_ = fresh;
            paintedSelected_ = selected_;
            paintedControls_ = showingControls_;
        }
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

void PauseMenu::drawDoorLight(float opacity) const {
    const OverlayState state;
    glUseProgram(program_);
    glBindVertexArray(vertexArray_);
    glUniform1f(doorLightLocation_, opacity);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glUniform1f(doorLightLocation_, 0.0f);
}


void PauseMenu::drawCredits(int width, int height, float progress) {
    if (progress <= 0.0f || width <= 0 || height <= 0) return;
    if (!creditsTexture_) creditsTexture_ = createMenuTexture(creditsWidth, creditsHeight, paintCredits);
    if (!creditsTexture_) return;
    const float scale = std::min(width / 1280.0f, height / 800.0f);
    // The last line, "thanks for playing", stops at the middle of the screen.
    const float start = static_cast<float>(height);
    const float stop = height * 0.5f - creditsLastLineCenter * scale;
    // Scroll at a steady pace, then hold the final line for the last part of the roll.
    const float y = start + (stop - start) * std::min(progress / 0.88f, 1.0f);

    const OverlayState state;
    glUseProgram(program_);
    glBindVertexArray(vertexArray_);
    glBindTexture(GL_TEXTURE_2D, creditsTexture_);
    glUniform4f(panelLocation_, (width - creditsWidth * scale) * 0.5f, y, creditsWidth * scale, creditsHeight * scale);
    glUniform1f(heightLocation_, static_cast<float>(height));
    glUniform1f(entranceLocation_, -1.0f);
    glUniform2f(markerLocation_, 0.0f, 0.0f);
    glUniform1f(pauseLayerLocation_, 0.0f);
    glUniform1f(creditsLocation_, 1.0f);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glUniform1f(creditsLocation_, 0.0f);
}

void PauseMenu::drawMenu(GLFWwindow* window, int width, int height, unsigned int texture, bool title,
                         bool quitSelected, float entrance) const {
    (void)window;
    const Panel panel = panelFor(width, height, title);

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
    glUniform1f(pauseLayerLocation_, title ? 0.0f : 1.0f);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
