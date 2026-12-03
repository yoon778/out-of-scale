#pragma once
#include "../school/SchoolRenderer.h"
#include <algorithm>
#include <string_view>

namespace interactionHud {
enum class Area { School, Military, Office, Road, Home };
inline constexpr glm::vec3 ink{.10f,.19f,.18f}, paper{.96f,.95f,.85f};
inline constexpr glm::vec3 active{.62f,.91f,.77f}, blocked{1.f,.61f,.45f};

inline void controls(school::Renderer& r,int w,int h,bool remote,Area area) {
    const wchar_t* first=L"E로 집고 놓기    ·    멀리 놓을수록 커집니다.";
    const wchar_t* second=L"그림을 맞춘 뒤 E를 누르면 실물화됩니다.";
    switch(area) {
    case Area::School: second=L"마우스  거울·프로젝터 조정    ·    E  실물화"; break;
    case Area::Military: second=L"달을 들고 휠을 몸 쪽으로 굴리면 커집니다."; break;
    case Area::Office:
        first=L"E  사물 조작    ·    한 번 더 눌러 내려놓기";
        second=L"스탠드와 달은 시선을 따라 움직입니다."; break;
    case Area::Road:
        first=L"W / S  주행·후진    ·    E  승하차와 장치 조작";
        second=L"마우스  방향 조정    ·    E  실물화"; break;
    case Area::Home:
        first=L"E  집기·놓기·화면 클릭";
        second=L"기억 홀에서 휠로 크기 조절    ·    R  회전"; break;
    }
    const float s=std::min(w/1280.f,h/800.f);
    // The shared controls card ends 312.5 units below centre at 1280 x 800.
    const float x=w*.5f-480*s, y=h*.5f+319*s;
    r.overlay(w,h);
    r.panel(x,y,960*s,72*s,ink);
    r.text(remote?L"WASD  이동    ·    왼쪽 버튼 드래그  시점    ·    Space  점프"
                 :L"WASD  이동    ·    마우스  시점    ·    Space  점프",
           x+18*s,y+7*s,20*s,paper);
    r.text(first,x+18*s,y+37*s,19*s,paper);
    r.text(second,x+480*s,y+37*s,19*s,paper);
    r.flush();
    glEnable(GL_DEPTH_TEST);
}

inline void dot(school::Renderer& r,int w,int h,bool available=false,bool invalid=false) {
    const float unit=std::clamp(std::min(w/1280.f,h/800.f),.85f,2.f);
    const float radius=(available?3.f:2.f)*unit;
    const float x=w*.5f,y=h*.5f;
    r.panel(x-radius-unit,y-radius-unit,2*(radius+unit),2*(radius+unit),ink);
    r.panel(x-radius,y-radius,2*radius,2*radius,invalid?blocked:available?active:paper);
}
// Only input bindings appear on the HUD. Descriptions go to the subtitle channel.
inline std::wstring_view thought(const wchar_t* label) {
    std::wstring_view text=label?label:L"";
    if(text.starts_with(L"! ")) return text.substr(2);
    if(text.starts_with(L"E · ") || text.starts_with(L"W · ") || text.starts_with(L"S · ") ||
       text.starts_with(L"A/D ") || text.starts_with(L"마우스 / ")) return {};
    return text;
}
inline void draw(school::Renderer& r,int w,int h,const wchar_t* label,bool reticle=true) {
    if(w<=0 || h<=0) return;
    std::wstring_view text=label?label:L"";
    const bool action=text.starts_with(L"E · ");
    const bool invalid=text.starts_with(L"! ");
    if(action) text.remove_prefix(4);
    if(!thought(label).empty() || invalid) text={};
    r.overlay(w,h);
    if(reticle) dot(r,w,h,action,invalid);
    if(!text.empty()) {
        const std::wstring caption(text);
        float s=std::max(.76f,std::min(w/1280.f,h/800.f));
        const float inset=action?36.f:13.f;
        const float base=r.textWidth(caption,23.f)+inset+13.f;
        s=std::min(s,w*.94f/base);
        const float x=(w-base*s)*.5f,y=action?h*.5f+15*s:h-66*s;
        r.panel(x,y,base*s,34*s,ink);
        if(action) {
            r.panel(x+4*s,y+4*s,26*s,26*s,active);
            r.text(L"E",x+10*s,y+5*s,22*s,ink);
        }
        r.text(caption,x+inset*s,y+5*s,23*s,invalid?blocked:paper);
    }
    r.flush();
    glEnable(GL_DEPTH_TEST);
}
}
