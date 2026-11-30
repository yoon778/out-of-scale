#pragma once
#include "../shared/PerspectiveCarry.h"
#include <vector>

namespace office {
using Polygon = std::vector<glm::vec2>;
inline float cross(glm::vec2 a, glm::vec2 b) { return a.x*b.y-a.y*b.x; }
inline bool contains(const Polygon& polygon, glm::vec2 p, float inset=0.f) {
    if(polygon.size()<3) return false;
    for(size_t i=0;i<polygon.size();++i) {
        const auto a=polygon[i], edge=polygon[(i+1)%polygon.size()]-a;
        if(cross(edge,p-a)<inset*glm::length(edge)-.0001f) return false;
    }
    return true;
}
inline Polygon hull(Polygon points) {
    if(points.size()<3) return {};
    std::sort(points.begin(),points.end(),[](auto a,auto b){return a.x==b.x?a.y<b.y:a.x<b.x;});
    Polygon result;
    for(auto p:points) {
        while(result.size()>1 && cross(result.back()-result[result.size()-2],p-result.back())<=0) result.pop_back();
        result.push_back(p);
    }
    const auto lower=result.size();
    for(int i=static_cast<int>(points.size())-2;i>=0;--i) {
        const auto p=points[i];
        while(result.size()>lower && cross(result.back()-result[result.size()-2],p-result.back())<=0) result.pop_back();
        result.push_back(p);
    }
    result.pop_back(); return result;
}
inline Polygon clip(Polygon p,glm::vec2 low,glm::vec2 high) {
    for(int axis=0;axis<2;++axis) for(int side=0;side<2;++side) {
        if(p.empty()) return {};
        Polygon next;
        const float boundary=side?high[axis]:low[axis];
        auto inside=[&](glm::vec2 v){return side?v[axis]<=boundary:v[axis]>=boundary;};
        for(size_t i=0;i<p.size();++i) {
            auto a=p[i],b=p[(i+1)%p.size()];
            const bool ia=inside(a),ib=inside(b);
            if(ia) next.push_back(a);
            if(ia!=ib) next.push_back(a+(b-a)*((boundary-a[axis])/(b[axis]-a[axis])));
        }
        p=std::move(next);
    }
    return hull(std::move(p));
}
inline bool supports(const Polygon& p,glm::vec3 eye,float radius=.25f) {
    for(float x:{-radius,radius}) for(float z:{-radius,radius})
        if(!contains(p,{eye.x+x,eye.z+z})) return false;
    return true;
}
inline glm::vec3 point(float u,float v,float h=0) { return {u-15,h,13-v}; }
inline glm::vec3 rotate(glm::vec3 d,glm::vec2 angles) {
    const float cp=std::cos(angles.y),sp=std::sin(angles.y);
    d={d.x,cp*d.y-sp*d.z,sp*d.y+cp*d.z};
    const float cy=std::cos(angles.x),sy=std::sin(angles.x);
    return {cy*d.x-sy*d.z,d.y,sy*d.x+cy*d.z};
}
inline glm::vec2 angles(glm::vec3 d) { return {std::atan2(d.x,-d.z),std::asin(std::clamp(d.y,-1.f,1.f))}; }
}
