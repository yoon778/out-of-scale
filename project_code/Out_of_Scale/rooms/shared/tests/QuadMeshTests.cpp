#include "../../office/OfficePenroseShowcase.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>

struct Audit {int boundaries=0,nonmanifold=0,winding=0,degenerate=0,warped=0,duplicates=0,overlap=0;double volume=0;};
Audit audit(const quadmesh::Mesh& mesh) {
    Audit a;std::map<std::pair<unsigned,unsigned>,std::pair<int,int>> edges;
    std::set<std::array<unsigned,4>> faces;
    for(const auto& face:mesh.faces) {
        const auto& f=face.vertices;auto canonical=f;std::sort(canonical.begin(),canonical.end());
        if(!faces.insert(canonical).second)++a.duplicates;
        const auto p=mesh.vertices[f[0]],q=mesh.vertices[f[1]],r=mesh.vertices[f[2]],s=mesh.vertices[f[3]];
        const auto n=glm::cross(q-p,r-p);const float area=glm::length(n);
        if(area<1e-7f || glm::length(glm::cross(r-p,s-p))<1e-7f)++a.degenerate;
        else if(std::abs(glm::dot(n/area,s-p))>2e-4f)++a.warped;
        // Translate before computing signed volume to avoid world-origin cancellation.
        const auto origin=mesh.vertices.front();
        a.volume+=(glm::dot(p-origin,glm::cross(q-origin,r-origin))+glm::dot(p-origin,glm::cross(r-origin,s-origin)))/6.0;
        for(int i=0;i<4;++i){const auto x=f[i],y=f[(i+1)%4];auto& edge=edges[std::minmax(x,y)];++edge.first;edge.second+=x<y?1:-1;}
    }
    for(const auto& item:edges) {
        if(item.second.first==1)++a.boundaries;
        else if(item.second.first!=2)++a.nonmanifold;
        else if(item.second.second!=0)++a.winding;
    }
    for(size_t i=0;i<mesh.faces.size();++i)for(size_t j=i+1;j<mesh.faces.size();++j) {
        std::array<glm::vec3,4> p,q;
        for(int k=0;k<4;++k){p[k]=mesh.vertices[mesh.faces[i].vertices[k]];q[k]=mesh.vertices[mesh.faces[j].vertices[k]];}
        auto n=glm::cross(p[1]-p[0],p[2]-p[0]);if(glm::length(n)<1e-7f)continue;n=glm::normalize(n);
        bool coplanar=true;for(auto v:q)coplanar &= std::abs(glm::dot(n,v-p[0]))<.0002f;
        if(!coplanar)continue;
        bool overlap=true;
        for(const auto* poly:{&p,&q})for(int k=0;k<4;++k) {
            auto axis=glm::cross(n,(*poly)[(k+1)%4]-(*poly)[k]);if(glm::length(axis)<1e-7f)continue;axis=glm::normalize(axis);
            float loP=1e9f,hiP=-1e9f,loQ=1e9f,hiQ=-1e9f;
            for(auto v:p){const float d=glm::dot(axis,v-p[0]);loP=std::min(loP,d);hiP=std::max(hiP,d);}
            for(auto v:q){const float d=glm::dot(axis,v-p[0]);loQ=std::min(loQ,d);hiQ=std::max(hiQ,d);}
            if(std::min(hiP,hiQ)-std::max(loP,loQ)<.0002f)overlap=false;
        }
        if(overlap)++a.overlap;
    }
    return a;
}
int main(int argc,char** argv) {
    const auto folder=std::filesystem::path(argc>1?argv[1]:"build/quad-mesh");std::filesystem::create_directories(folder);
    std::ofstream obj(folder/"authored-quads.obj"),report(folder/"audit.json");
    obj.precision(9);
    obj<<"# Indexed quad authoring meshes; flat procedural materials, no texture bake.\n";
    report<<"{\"meshes\":[";int failed=0;unsigned offset=1,total=0,objects=0;
    auto test=[&](const std::string& name,const quadmesh::Mesh& mesh) {
        const auto a=audit(mesh);const bool ok=!mesh.faces.empty() && a.volume>0 && !(a.boundaries+a.nonmanifold+a.winding+a.degenerate+a.warped+a.duplicates+a.overlap);
        failed+=!ok;total+=unsigned(mesh.faces.size());
        std::cout<<name<<": "<<mesh.vertices.size()<<" vertices, "<<mesh.faces.size()<<" quads; boundary="<<a.boundaries<<" nonmanifold="<<a.nonmanifold<<" winding="<<a.winding<<" degenerate="<<a.degenerate<<" warped="<<a.warped<<" duplicate="<<a.duplicates<<" coplanarOverlap="<<a.overlap<<" volume="<<a.volume<<"\n";
        if(objects++)report<<",";
        report<<"{\"name\":\""<<name<<"\",\"quads\":"<<mesh.faces.size()<<",\"triangles\":0,\"boundary_edges\":"<<a.boundaries<<",\"nonmanifold\":"<<a.nonmanifold<<",\"inconsistent_winding\":"<<a.winding<<",\"degenerate\":"<<a.degenerate<<",\"warped\":"<<a.warped<<",\"duplicate_faces\":"<<a.duplicates<<",\"coplanar_overlap\":"<<a.overlap<<",\"positive_volume\":"<<(a.volume>0?"true":"false")<<"}";
        obj<<"o "<<name<<"\n";for(auto p:mesh.vertices)obj<<"v "<<p.x<<' '<<p.y<<' '<<p.z<<"\n";
        for(auto f:mesh.faces)obj<<"f "<<offset+f.vertices[0]<<' '<<offset+f.vertices[1]<<' '<<offset+f.vertices[2]<<' '<<offset+f.vertices[3]<<"\n";
        offset+=unsigned(mesh.vertices.size());
    };
    // The sphere is curved: only the planar solid tests below require planar quads.
    const auto moon=quadmesh::sphere(9);
    const auto lunar=audit(moon);
    if(moon.faces.size()!=486 || moon.vertices.size()!=488 || lunar.volume<=0 ||
       lunar.boundaries || lunar.nonmanifold || lunar.winding || lunar.degenerate || lunar.duplicates) {
        ++failed;
        std::cerr<<"Moon has an open seam, collapsed pole or inconsistent topology.\n";
    }
    const glm::vec3 paint(1);
    for(float side:{-1.f,1.f})
        test(side<0?"wheel_left":"wheel_right",quadmesh::turned({0,1,0},{0,0,side},
            {{-.12f,.34f,paint},{.12f,.34f,paint},{.12f,.1768f,paint},{.126f,.1768f,paint}}));
    test("silo",quadmesh::turned({1,0,0},{0,0,-1},{{-.04f,3.f,paint},{12,3.f,paint},{13.5f,.08f,paint}}));
    test("lamp_shade",quadmesh::turned({1,0,0},{0,0,-1},{{13,4.8f,paint},{17,1.7f,paint}},32));
    test("crank_pin",quadmesh::turned({1,0,0},{0,1,0},{{0,.019f,paint},{.015f,.019f,paint}}));
    test("mill_roof",quadmesh::millRoof({0,1.3f,5.f},{4.8f,0,0},paint,paint,paint));
    test("model_roof",quadmesh::millRoof({1.12f,.72f,0},{0,0,3.4f},paint,paint,paint));
    test("office_beam_horizontal",quadmesh::beam({0,0,0},{0,0,4},.2f,.3f));
    test("office_beam_vertical",quadmesh::beam({0,0,0},{0,4,0},.1f,.1f));
    test("school_beveled_board",quadmesh::beveledBoard({0,0,0},{2,.12f,1},.02f));
    test("school_formed_bridge_patch",quadmesh::prism({{0,0,0},{0,0,1},{1,0,1},{1,0,0}},{0,-.036f,0}));
    std::vector<glm::vec3> lens;for(int i=0;i<12;++i){const float a=i*6.2831853f/12;lens.push_back({std::cos(a)*.092f,std::sin(a)*.092f,0});}
    test("school_projector_lens",quadmesh::prism(lens,{0,0,-.178f}));
    test("school_tree_crown",quadmesh::foliageCrown({4,2.8f,-6,.8f}));
    test("office_walked_stair",quadmesh::stairs({0,-.18f,-10},{0,-7.2f,-30},4.8f,4.8f,.26f,.26f,40));
    for(int arm=0;arm<3;++arm){test("office_flight_"+std::to_string(arm),officeShowcase::flightMesh(arm));for(int end=0;end<2;++end)test("office_landing_"+std::to_string(arm)+"_"+std::to_string(end),officeShowcase::landingMesh(arm,end));}
    report<<"],\"total_quads\":"<<total<<",\"failed\":"<<failed<<"}\n";
    std::cout<<objects<<" meshes, "<<total<<" quads, "<<failed<<" failures\n";return failed?1:0;
}
