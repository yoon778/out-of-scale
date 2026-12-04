#pragma once
#include <GL/glm/glm.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <map>
#include <tuple>
#include <vector>

// Authoring topology stays indexed quads. Only this final renderer adapter
// emits triangles, as required by the OpenGL 3.3 core rendering backend.
namespace quadmesh {
template<class Renderer> void face(Renderer& r,glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color) {
    // A source quad; split only at the GPU adapter, without per-face allocations.
    r.triangle(a,b,c,color);r.triangle(a,c,d,color);
}
template<class Renderer>
void boxWithoutPositiveXFace(Renderer& r,glm::vec3 center,glm::vec3 size,glm::vec3 color) {
    const glm::vec3 x{size.x*.5f,0,0},y{0,size.y*.5f,0},z{0,0,size.z*.5f};
    r.quad(center-x,z,y,color);
    r.quad(center+y,x,-z,color);
    r.quad(center-y,x,z,color);
    r.quad(center+z,x,y,color);
    r.quad(center-z,-x,y,color);
}
struct Face { std::array<unsigned,4> vertices; glm::vec3 tint{1}; };
struct Mesh {
    std::vector<glm::vec3> vertices;
    std::vector<Face> faces;
    template<class Renderer> void draw(Renderer& r,glm::vec3 color,glm::vec3 offset=glm::vec3(0)) const {
        for(const auto& f:faces) {
            const auto& v=f.vertices;const auto tint=color*f.tint;
            face(r,offset+vertices[v[0]],offset+vertices[v[1]],offset+vertices[v[2]],offset+vertices[v[3]],tint);
        }
    }
};
struct Builder {
    struct Polygon {std::vector<unsigned> vertices;glm::vec3 tint;};
    std::vector<glm::vec3> vertices;
    std::vector<Polygon> polygons;
    std::map<std::tuple<long long,long long,long long>,unsigned> welded;
    unsigned vertex(glm::vec3 p) {
        const auto key=std::make_tuple(std::llround(p.x*100000.0),std::llround(p.y*100000.0),std::llround(p.z*100000.0));
        const auto found=welded.find(key);if(found!=welded.end())return found->second;
        const auto index=unsigned(vertices.size());vertices.push_back(p);welded.emplace(key,index);return index;
    }
    void face(std::vector<glm::vec3> points,glm::vec3 outward,glm::vec3 tint=glm::vec3(1)) {
        glm::vec3 normal(0);
        for(size_t i=0;i<points.size();++i)normal+=glm::cross(points[i]-points[0],points[(i+1)%points.size()]-points[0]);
        if(glm::dot(normal,outward)<0)std::reverse(points.begin(),points.end());
        Polygon p{{},tint};for(const auto point:points)p.vertices.push_back(vertex(point));polygons.push_back(p);
    }
    Mesh finish() const {
        Mesh out;out.vertices=vertices;
        const bool split=std::any_of(polygons.begin(),polygons.end(),[](const Polygon& p){return p.vertices.size()!=4;});
        std::map<std::pair<unsigned,unsigned>,unsigned> midpoints;
        auto midpoint=[&](unsigned a,unsigned b) {
            const auto key=std::minmax(a,b);const auto found=midpoints.find(key);
            if(found!=midpoints.end())return found->second;
            const auto index=unsigned(out.vertices.size());out.vertices.push_back((vertices[a]+vertices[b])*.5f);
            midpoints.emplace(key,index);return index;
        };
        for(const auto& p:polygons) {
            if(!split) {out.faces.push_back({{p.vertices[0],p.vertices[1],p.vertices[2],p.vertices[3]},p.tint});continue;}
            // Linear face subdivision: shared edge points, no smoothing or
            // shrinkage. Hard corners and the exact illusion silhouette stay.
            glm::vec3 center(0);for(auto i:p.vertices)center+=vertices[i];center/=float(p.vertices.size());
            const auto ci=unsigned(out.vertices.size());out.vertices.push_back(center);
            for(size_t i=0;i<p.vertices.size();++i) {
                const auto a=p.vertices[i],b=p.vertices[(i+1)%p.vertices.size()],before=p.vertices[(i+p.vertices.size()-1)%p.vertices.size()];
                out.faces.push_back({{a,midpoint(a,b),ci,midpoint(before,a)},p.tint});
            }
        }
        return out;
    }
};
inline Mesh beam(glm::vec3 a,glm::vec3 b,float width,float depth) {
    if(glm::length(b-a)<1e-5f || width<=0 || depth<=0)return {};
    const auto along=glm::normalize(b-a);auto side=glm::cross(along,glm::vec3(0,1,0));
    if(glm::length(side)<.01f)side={1,0,0};else side=glm::normalize(side);
    const auto r=side*width*.5f,u=glm::normalize(glm::cross(side,along))*depth*.5f;
    const std::array<glm::vec3,8> v{{a-r-u,a+r-u,a+r+u,a-r+u,b-r-u,b+r-u,b+r+u,b-r+u}};
    Builder mesh;
    for(const auto& f:std::array<std::array<int,4>,6>{{{{0,3,2,1}},{{4,5,6,7}},{{0,1,5,4}},{{3,7,6,2}},{{0,4,7,3}},{{1,2,6,5}}}}) {
        const auto center=(v[f[0]]+v[f[1]]+v[f[2]]+v[f[3]])*.25f;
        mesh.face({v[f[0]],v[f[1]],v[f[2]],v[f[3]]},center-(a+b)*.5f);
    }
    return mesh.finish();
}
inline Mesh prism(const std::vector<glm::vec3>& top,glm::vec3 down) {
    if(top.size()<3 || glm::length(down)<1e-5f)return {};
    Builder mesh;glm::vec3 center(0);std::vector<glm::vec3> bottom;
    for(auto p:top){center+=p;bottom.push_back(p+down);}center/=float(top.size());
    mesh.face(top,-down);mesh.face(bottom,down);
    for(size_t i=0;i<top.size();++i) {
        const auto j=(i+1)%top.size();
        mesh.face({top[i],top[j],bottom[j],bottom[i]},(top[i]+top[j])*.5f-center);
    }
    return mesh.finish();
}
// Successive rings share their edges. A narrower ring on the same plane
// makes an annulus (wheel rim) instead of stacking two coplanar disks.
struct Ring { float height, radius; glm::vec3 color; };
inline Mesh turned(glm::vec3 u,glm::vec3 v,std::initializer_list<Ring> profile,unsigned sides=16) {
    Mesh mesh;
    if(sides<6 || sides%2 || profile.size()<2) return mesh;
    const auto axis=glm::cross(u,v);
    mesh.vertices.reserve(sides*profile.size()+2);
    mesh.faces.reserve(sides*profile.size());
    unsigned base=0;
    for(const auto& ring:profile) {
        for(unsigned i=0;i<sides;++i) {
            const float a=6.283185307f*i/sides;
            mesh.vertices.push_back(axis*ring.height+(u*std::cos(a)+v*std::sin(a))*ring.radius);
        }
        if(base) for(unsigned i=0;i<sides;++i) {
            const unsigned j=(i+1)%sides;
            mesh.faces.push_back({{base-sides+i,base-sides+j,base+j,base+i},ring.color});
        }
        base+=sides;
    }
    auto cap=[&](unsigned start,const Ring& ring,bool top) {
        const unsigned center=unsigned(mesh.vertices.size());
        mesh.vertices.push_back(axis*ring.height);
        for(unsigned i=0;i<sides;i+=2) {
            const unsigned a=start+i,b=start+i+1,c=start+(i+2)%sides;
            mesh.faces.push_back({{center,top?a:c,b,top?c:a},ring.color});
        }
    };
    cap(0,*profile.begin(),false);
    cap(base-sides,*(profile.end()-1),true);
    return mesh;
}
// A cube sphere has no collapsed polar edges or duplicate longitude seam.
inline Mesh sphere(int steps) {
    if(steps<1) return {};
    Builder b;
    for(int k=0;k<3;++k) for(float sign:{-1.f,1.f}) {
        glm::vec3 n(0),u(0),v(0);
        n[k]=sign;u[(k+1)%3]=1;v[(k+2)%3]=1;
        auto point=[&](int i,int j) {
            return glm::normalize(n+u*(float(2*i-steps)/steps)+v*(float(2*j-steps)/steps));
        };
        for(int i=0;i<steps;++i) for(int j=0;j<steps;++j)
            b.face({point(i,j),point(i+1,j),point(i+1,j+1),point(i,j+1)},n);
    }
    return b.finish();
}
inline Mesh millRoof(glm::vec3 riseRun,glm::vec3 span,glm::vec3 wall,glm::vec3 roof,glm::vec3 glass) {
    const glm::vec3 up(0,riseRun.y,0),run=riseRun-up;
    const glm::vec3 a=run*.002f-up*.025f,b=run*.998f-up*.025f,c=run*.998f+up,d=run*.002f+up*.016f;
    const auto normal=glm::normalize(span);
    Builder mesh;
    mesh.face({a,b,c,d},-normal,wall);
    mesh.face({a+span,b+span,c+span,d+span},normal,wall);
    mesh.face({a,b,b+span,a+span},-up,wall);
    mesh.face({c,d,d+span,c+span},up,roof);
    mesh.face({b,c,c+span,b+span},run,glass);
    mesh.face({a,d,d+span,a+span},-run,wall);
    return mesh.finish();
}
inline Mesh beveledBoard(glm::vec3 center,glm::vec3 size,float bevel) {
    const auto h=size*.5f;bevel=std::clamp(bevel,0.f,std::min({h.x,h.y,h.z})*.95f);
    const std::array<glm::vec2,4> signs{{{-1,-1},{1,-1},{1,1},{-1,1}}};
    std::vector<glm::vec3> bottom,low,top;
    for(auto s:signs) {
        bottom.push_back(center+glm::vec3(s.x*h.x,-h.y,s.y*h.z));
        low.push_back(center+glm::vec3(s.x*h.x,h.y-bevel,s.y*h.z));
        top.push_back(center+glm::vec3(s.x*(h.x-bevel),h.y,s.y*(h.z-bevel)));
    }
    Builder mesh;mesh.face(bottom,{0,-1,0});mesh.face(top,{0,1,0},glm::vec3(1.025f));
    for(int i=0;i<4;++i) {const int j=(i+1)%4;const auto outward=(low[i]+low[j])*.5f-center;
        mesh.face({bottom[i],bottom[j],low[j],low[i]},outward);
        mesh.face({low[i],low[j],top[j],top[i]},outward);
    }
    return mesh.finish();
}
inline std::vector<glm::vec3> hullXZ(std::vector<glm::vec3> points) {
    std::sort(points.begin(),points.end(),[](auto a,auto b){return a.x==b.x?a.z<b.z:a.x<b.x;});
    auto cross=[](glm::vec3 a,glm::vec3 b,glm::vec3 c){return (b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x);};
    std::vector<glm::vec3> hull;
    for(auto p:points){while(hull.size()>1 && cross(hull[hull.size()-2],hull.back(),p)<=1e-5f)hull.pop_back();hull.push_back(p);}
    const auto lower=hull.size();
    for(int i=int(points.size())-2;i>=0;--i){const auto p=points[i];while(hull.size()>lower && cross(hull[hull.size()-2],hull.back(),p)<=1e-5f)hull.pop_back();hull.push_back(p);}
    if(!hull.empty())hull.pop_back();return hull;
}
inline Mesh stairs(glm::vec3 a,glm::vec3 b,float startWidth,float endWidth,float startDepth,float endDepth,int count=40) {
    Builder mesh;const auto delta=b-a,along=glm::normalize(glm::vec3(delta.x,0,delta.z));
    const auto side=glm::cross(along,glm::vec3(0,1,0));
    auto height=[&](int i){return glm::mix(a.y,b.y,float(i)/(count-1));};
    const float minimumDepth=std::abs(b.y-a.y)/float(count-1)+.02f;
    auto bottom=[&](int i){return height(i)-std::max(minimumDepth,glm::mix(startDepth,endDepth,float(i)/(count-1)));};
    auto point=[&](float t,float y,float sign){auto p=glm::mix(a,b,t)+side*(sign*glm::mix(startWidth,endWidth,t)*.5f);p.y=y;return p;};
    for(int i=0;i<count;++i) {
        const float lo=float(i)/count,hi=float(i+1)/count,h=height(i),bl=bottom(i),bh=bl;
        mesh.face({point(lo,h,-1),point(lo,h,1),point(hi,h,1),point(hi,h,-1)},{0,1,0});
        mesh.face({point(lo,bl,-1),point(lo,bl,1),point(hi,bh,1),point(hi,bh,-1)},{0,-1,0});
        if(i>0)mesh.face({point(lo,height(i-1),-1),point(lo,height(i-1),1),point(lo,h,1),point(lo,h,-1)},along*(h>height(i-1)?-1.f:1.f));
        if(i>0)mesh.face({point(lo,bottom(i-1),-1),point(lo,bottom(i-1),1),point(lo,bl,1),point(lo,bl,-1)},along*(bl>bottom(i-1)?1.f:-1.f));
        for(float sign:{-1.f,1.f}) {
            std::vector<glm::vec3> face{point(lo,h,sign),point(hi,h,sign)};
            if(i+1<count) {
                std::vector<float> cuts{height(i+1),bottom(i+1)};std::sort(cuts.rbegin(),cuts.rend());
                for(float cut:cuts)if(cut>bh+1e-5f && cut<h-1e-5f)face.push_back(point(hi,cut,sign));
            }
            face.push_back(point(hi,bh,sign));face.push_back(point(lo,bl,sign));
            if(i>0) {
                std::vector<float> cuts{height(i-1),bottom(i-1)};std::sort(cuts.begin(),cuts.end());
                for(float cut:cuts)if(cut>bl+1e-5f && cut<h-1e-5f)face.push_back(point(lo,cut,sign));
            }
            mesh.face(face,side*sign);
        }
    }
    mesh.face({point(0,a.y,-1),point(0,a.y,1),point(0,bottom(0),1),point(0,bottom(0),-1)},-along);
    mesh.face({point(1,b.y,-1),point(1,b.y,1),point(1,bottom(count-1),1),point(1,bottom(count-1),-1)},along);
    return mesh.finish();
}
inline Mesh foliageCrown(glm::vec4 tree) {
    Builder mesh;
    for(int segment=0;segment<9;++segment) {
        const float a=segment*6.283185307f/9+tree.x,b=a+6.283185307f/9;
        auto ring=[&](float angle,float radius,float height) {
            return glm::vec3(tree.x+std::cos(angle)*tree.w*radius,tree.y*height,tree.z+std::sin(angle)*tree.w*radius);
        };
        const auto la=ring(a,.64f,.47f),lb=ring(b,.64f,.47f),ma=ring(a,.98f,.70f),mb=ring(b,.98f,.70f);
        const auto ua=ring(a,.62f,.91f),ub=ring(b,.62f,.91f);
        const auto outward=glm::vec3(std::cos((a+b)*.5f),0,std::sin((a+b)*.5f));
        const glm::vec3 shade(1.f+.04f*(segment%3));
        mesh.face({la,ma,mb,lb},outward,shade*.85f);
        mesh.face({ma,ua,ub,mb},outward,shade);
        mesh.face({ua,{tree.x,tree.y,tree.z},ub},{0,1,0},shade*1.04f);
        mesh.face({la,lb,{tree.x,tree.y*.45f,tree.z}},{0,-1,0},shade*.82f);
    }
    return mesh.finish();
}
}
