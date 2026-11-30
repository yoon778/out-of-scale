// The same cupboard is solid before impact and compresses into paint afterwards.
// Shared parts drive both states; there is no replacement image or view-triggered swap.
namespace officeCabinet {
struct Part { glm::vec3 center,size,color; };
inline constexpr float plane=-37.168f,centerZ=-36.8f,flatDepth=.001f,collapseSeconds=.45f;
inline const std::vector<Part>& parts() {
    static const auto cached=[] {
        std::vector<Part> result;
        auto box=[&](glm::vec3 center,glm::vec3 size,glm::vec3 color) {
            center.z*=.65f/.92f;size.z*=.65f/.92f;
            result.push_back({center,size,color});
        };
        // A continuous recessed toe kick meets the real wall/floor junction.
        // Separate projected feet made the cabinet look suspended on the wall.
        box({0,.065f,0},{1.68f,.13f,.88f},{.19f,.24f,.24f});
        box({0,1.15f,0},{1.72f,2.1f,.92f},{.53f,.60f,.61f});
        // Inset doors, folded lip, ventilators, locks, toe kick and paper ID.
        box({0,2.19f,.03f},{1.78f,.055f,.99f},{.66f,.71f,.7f});
        box({0,.16f,.485f},{1.65f,.1f,.025f},{.21f,.27f,.28f});
        for(float x:{-.423f,.423f}) {
            box({x,1.185f,.467f},{.813f,1.94f,.018f},{.23f,.29f,.3f});
            box({x,1.185f,.481f},{.775f,1.9f,.025f},{.77f,.84f,.82f});
            for(float y:{.46f,.51f,.56f,1.86f,1.91f,1.96f}) {
                box({x,y,.498f},{.43f,.018f,.008f},{.16f,.22f,.23f});
                box({x,y-.012f,.502f},{.43f,.008f,.012f},{.7f,.73f,.69f});
            }
            const float handle=x<0?-.08f:.08f;
            box({handle,1.16f,.508f},{.055f,.3f,.024f},{.13f,.19f,.2f});
            box({handle,1.17f,.539f},{.025f,.22f,.052f},{.78f,.78f,.68f});
            box({handle,1.38f,.514f},{.041f,.041f,.028f},{.8f,.77f,.64f});
            for(float y:{.54f,1.82f}) box({x<0?-.832f:.832f,y,.494f},{.028f,.13f,.025f},{.71f,.72f,.66f});
        }
        box({-.423f,1.62f,.513f},{.34f,.15f,.009f},{.81f,.8f,.68f});
        for(int i=0;i<3;++i) box({-.46f,1.66f-i*.035f,.519f},{.19f,.009f,.003f},{.25f,.3f,.3f});
        return result;
    }();
    return cached;
}
inline float depth(float flattening) {
    const float t=glm::clamp(flattening,0.f,1.f);
    return glm::mix(1.f,flatDepth,t*t*(3-2*t));
}
inline glm::vec3 center(float flattening) {
    return {0,1.11f,plane+(centerZ-plane)*depth(flattening)};
}
inline glm::vec3 halfSize(float flattening) { return {.89f,1.11f,.4f*depth(flattening)}; }
}
inline glm::mat4 OfficeCorridor::panelModel(float base,float angle) const {
    return glm::rotate(glm::translate(glm::mat4(1),{panelWidth*.5f,base,panelZ}),glm::radians(angle),glm::vec3(0,1,0));
}
inline bool OfficeCorridor::cabinetContact(glm::vec3 p,float radius) const {
    if(cabinetFlatness_>=1) return false;
    const auto c=officeCabinet::center(cabinetFlatness_),h=officeCabinet::halfSize(cabinetFlatness_);
    const auto d=glm::max(glm::abs(glm::vec2(p.x-c.x,p.z-c.z))-glm::vec2(h.x,h.z),glm::vec2(0));
    return glm::length(d)<radius;
}
inline bool OfficeCorridor::panelContact(glm::vec3 p,float radius,float angle) const {
    const auto q=glm::vec3(glm::inverse(panelModel(0,angle))*glm::vec4(p.x,0,p.z,1));
    return glm::length(glm::vec2(q.x-glm::clamp(q.x,-panelWidth,0.f),q.z))<radius+.02f;
}
inline glm::vec3 OfficeCorridor::panelGrip(glm::vec3 eye) const {
    return glm::vec3(panelModel(levelBase(eye)-flightDrop,panelAngle_)*glm::vec4(-panelWidth+.025f,1.12f,-.035f,1));
}
inline bool OfficeCorridor::panelGripAimed(glm::vec3 eye,glm::vec3 direction) const {
    if(!panelUnlatched_ || panelAngle_<1.8f || panelAngle_>75 || !aimed(eye,direction,panelGrip(eye),1.85f)) return false;
    const auto inv=glm::inverse(panelModel(levelBase(eye)-flightDrop,panelAngle_));
    const auto p=glm::vec3(inv*glm::vec4(eye,1));
    const auto ray=glm::normalize(panelGrip(eye)-eye);
    for(float x:{-1.38f,1.38f}) {
        const auto wall=perspective::rayBoxDistance(eye,ray,{x,levelBase(eye)-flightDrop+1.75f,-39.35f},{.08f,1.75f,2.15f});
        if(wall && *wall<glm::distance(eye,panelGrip(eye))) return false;
    }
    for(const auto& wing:std::array<std::pair<glm::vec3,glm::vec3>,2>{{
        {{-1.63f,levelBase(eye)-flightDrop+1.75f,panelZ+.024f},{.77f,1.75f,.004f}},
        {{1.81f,levelBase(eye)-flightDrop+1.75f,panelZ+.024f},{.95f,1.75f,.004f}}
    }}) {
        const auto hit=perspective::rayBoxDistance(eye,ray,wing.first,wing.second);
        if(hit && *hit<glm::distance(eye,panelGrip(eye))) return false;
    }
    const auto hit=perspective::rayBoxDistance(p,glm::vec3(inv*glm::vec4(ray,0)),
        {-panelWidth*.5f,panelHeight*.5f,0},{panelWidth*.5f,panelHeight*.5f,.021f});
    return !hit || *hit>glm::distance(eye,panelGrip(eye))-.025f;
}
inline void OfficeCorridor::updatePanel(float dt,glm::vec3 eye) {
    if(!panelUnlatched_ || dt<=0) return;
    if(cabinetFlatness_<1) {
        const float remaining=(1-cabinetFlatness_)*officeCabinet::collapseSeconds;
        cabinetFlatness_=std::min(1.f,cabinetFlatness_+dt/officeCabinet::collapseSeconds);
        dt=std::max(0.f,dt-remaining);
        if(dt<=0) return;
    }
    panelWobble_=std::max(0.f,panelWobble_-dt);
    const float target=panelRequested_?88.f:2.5f+std::sin(panelWobble_*36)*panelWobble_*.5f;
    const int steps=std::max(1,int(std::ceil(std::min(dt,2.f)*120)));
    for(int i=0;i<steps;++i) {
        const float next=panelAngle_+glm::clamp(target-panelAngle_,-75*dt/steps,75*dt/steps);
        if(panelContact(eye,.29f,next)) break;
        if(moonState_==MoonState::Rolling && panelContact(moonPosition_,moonRadius_+.02f,next)) break;
        panelAngle_=next;
    }
}
inline void OfficeCorridor::drawPanel(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& renderer,school::Renderer& hud,int level) const {
    const float base=-level*loopDrop-flightDrop;
    const auto model=panelModel(base,panelAngle_);
    // Plain surfaces match the surrounding stairwell; no outlined door frame.
    hud.begin(vp,eye);
    auto wall=[&](glm::vec3 a,glm::vec3 b) {
        const auto c=b+glm::vec3(0,3.5f,0),d=a+glm::vec3(0,3.5f,0);
        const auto e=a+glm::vec3(0,.9f,0),f=b+glm::vec3(0,.9f,0);
        hud.triangle(a,b,f,{.26f,.36f,.36f});hud.triangle(a,f,e,{.26f,.36f,.36f});
        hud.triangle(e,f,c,{.64f,.67f,.63f});hud.triangle(e,c,d,{.64f,.67f,.63f});
    };
    wall({-2.4f,base,panelZ+.024f},{-panelWidth*.5f,base,panelZ+.024f});
    wall({panelWidth*.5f,base,panelZ+.024f},{2.76f,base,panelZ+.024f});
    hud.quad({0,base+(3.5f+panelHeight)*.5f,panelZ+.024f},{panelWidth*.5f,0,0},{0,(3.5f-panelHeight)*.5f,0},{.64f,.67f,.63f});
    hud.flush();
    renderer.begin(vp);
    renderer.begin(vp*model);
    // Only the cupboard-sized leaf rotates. Wall paint and the green band stay fixed.
    // Neutral painted edges hide the plywood until the player looks behind it.
    renderer.drawBox({-panelWidth*.5f,panelHeight*.5f,0},{panelWidth,panelHeight,.04f},{.64f,.67f,.63f});
    renderer.drawBox({-panelWidth*.5f,panelHeight*.5f,-.022f},{panelWidth-.04f,panelHeight-.04f,.004f},{.53f,.38f,.21f});
    for(float y:{.22f,1.98f}) renderer.drawBox({-panelWidth*.5f,y,-.048f},{panelWidth-.15f,.075f,.055f},{.61f,.46f,.28f});
    for(float x:{-.18f,-panelWidth+.18f}) renderer.drawBox({x,1.1f,-.05f},{.07f,1.85f,.06f},{.58f,.42f,.24f});
    for(float y:{.4f,1.9f}) renderer.drawBox({-.04f,y,-.045f},{.05f,.16f,.04f},{.29f,.31f,.29f});
    renderer.drawBox({-panelWidth+.025f,1.12f,-.035f},{.035f,.18f,.03f},{.77f,.62f,.32f});
    // Collapse only depth. Height, feet, handles, colour and surface outlines
    // belong to the same parts throughout the reveal.
    const auto cabinet=model*glm::translate(glm::mat4(1),{-panelWidth*.5f,0,officeCabinet::plane-panelZ})*
        glm::scale(glm::mat4(1),{1,1,officeCabinet::depth(cabinetFlatness_)})*
        glm::translate(glm::mat4(1),{0,0,officeCabinet::centerZ-officeCabinet::plane});
    GLboolean depthMask;glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);
    const bool culled=glIsEnabled(GL_CULL_FACE)==GL_TRUE;
    if(cabinetFlatness_>=1) { glDepthMask(GL_FALSE);glEnable(GL_CULL_FACE); }
    renderer.begin(vp*cabinet);
    for(const auto& p:officeCabinet::parts()) renderer.drawBox(p.center,p.size,p.color);
    glDepthMask(depthMask);if(!culled) glDisable(GL_CULL_FACE);
    hud.begin(vp,eye);
    if(std::abs(base-(levelBase(eye)-flightDrop))<.1f) {
        officeOverlook::draw(vp*glm::inverse(officeStairSpace::model()),officeStairSpace::point(eye),base,renderer,hud);
        hud.begin(vp,eye);
    }
    officeStorage::draw(vp,eye,base,renderer,hud);
}
