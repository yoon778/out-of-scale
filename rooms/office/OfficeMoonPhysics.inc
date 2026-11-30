// A freely moving sphere in the stairwell's horizontal wall segments.
// Route distance is measured after movement. Corner assistance turns velocity;
// the sphere is never placed on a predetermined path.
inline float OfficeCorridor::moonSupport(float s) const {
    const float flight=std::floor(s/edgeLength),t=s-flight*edgeLength;
    const float base=-flight*flightDrop;
    float support=-1e8f;
    auto patch=[&](float from,float to,float height) {
        const float distance=std::max({from-t,t-to,0.f});
        if(distance<=moonRadius_)
            support=std::max(support,height+std::sqrt(std::max(0.f,moonRadius_*moonRadius_-distance*distance)));
    };
    patch(-10,10,base);patch(30,46,base-flightDrop);
    const int near=int(std::floor((t-10)/tread));
    for(int step=std::max(0,near-2);step<=std::min(39,near+2);++step)
        patch(10+step*tread,10+(step+1)*tread,base-(step+1)*riser);
    return support;
}
inline void OfficeCorridor::collideMoon(glm::vec3& position,glm::vec3& velocity) {
    glm::vec2 p{position.x,position.z},v{velocity.x,velocity.z};
    auto segment=[&](glm::vec3 a3,glm::vec3 b3,float thickness=0.f) {
        const glm::vec2 a{a3.x,a3.z},b{b3.x,b3.z},ab=b-a;
        const auto nearest=a+ab*glm::clamp(glm::dot(p-a,ab)/glm::dot(ab,ab),0.f,1.f);
        auto delta=p-nearest;float distance=glm::length(delta);
        const float radius=moonRadius_+thickness;
        if(distance>=radius) return 0.f;
        glm::vec2 normal=distance>.00001f?delta/distance:glm::normalize(glm::vec2(-ab.y,ab.x));
        if(distance<.00001f && glm::dot(v,normal)>0) normal=-normal;
        p=nearest+normal*(radius+.0001f);
        const float impact=glm::dot(v,normal);
        if(impact<0) {
            const auto tangent=v-normal*impact;
            v=tangent*.97f-normal*impact*.82f;
        }
        return std::max(0.f,-impact);
    };
    const float miter=halfWidth*1.7320508f;
    // Repeated sweeps settle simultaneous contacts at the triangular corners.
    for(int pass=0;pass<3;++pass) {
        for(int i=0;i<3;++i) {
            auto outer=[&](float t) { return vertex(i)+forward(i)*t-right(i)*halfWidth; };
            if(i==0 && door_>=.99f) { segment(outer(-miter),outer(4.9f));segment(outer(7.1f),outer(edgeLength+miter)); }
            else if(i==1) { segment(outer(-miter),outer(-2.8867513f));segment(outer(.1154701f),outer(edgeLength+miter)); }
            else segment(outer(-miter),outer(edgeLength+miter));
            segment(vertex(i)+forward(i)*miter+right(i)*halfWidth,
                    vertex(i)+forward(i)*(edgeLength-miter)+right(i)*halfWidth);
        }
        segment({-1.38f,0,-37.2f},{-1.38f,0,-39.2f},.08f);
        for(size_t i=1;i+1<officeOverlook::outline.size();++i) {
            const auto a=officeOverlook::outline[i],b=officeOverlook::outline[i+1];
            segment({a.x,0,a.y},{b.x,0,b.y},.04f);
        }
        segment({-2.4f,0,officeCabinet::plane},{-panelWidth*.5f,0,officeCabinet::plane},.02f);
        segment({panelWidth*.5f,0,officeCabinet::plane},{2.76f,0,officeCabinet::plane},.02f);
        if(cabinetFlatness_<1) {
            const auto c=officeCabinet::center(cabinetFlatness_),h=officeCabinet::halfSize(cabinetFlatness_);
            const float floor=floorAt(position+glm::vec3(0,eyeHeight-moonRadius_,0));
            if(position.y+moonRadius_>=floor && position.y-moonRadius_<=floor+2.22f) {
                float impact=0;
                for(float z:{c.z-h.z,c.z+h.z}) impact=std::max(impact,segment({-h.x,0,z},{h.x,0,z}));
                for(float x:{-h.x,h.x}) impact=std::max(impact,segment({x,0,c.z-h.z},{x,0,c.z+h.z}));
                if(impact>=.6f && moonState_==MoonState::Rolling && !panelUnlatched_) {
                    panelUnlatched_=true;panelWobble_=.55f;officePanelAudio::impact();
                }
            }
        }
        const auto panel=panelModel(0,panelAngle_);
        const auto panelEnd=glm::vec3(panel*glm::vec4(-panelWidth,0,0,1));
        segment({panelWidth*.5f,0,panelZ},panelEnd,.02f);
        segment({-8.4f,0,-2.5f},{-8.4f,0,-9.5f},.08f);
        segment({-8.4f,0,-2.5f},{-2.4f,0,-2.5f},.08f);
        segment({-8.4f,0,-9.5f},{-2.4f,0,-9.5f},.08f);
        // Side of the low service casing; its ends remain open to rolling objects.
        segment({.64f,0,-3.7f},{.64f,0,-9.3f},.06f);
        auto rectangle=[&](float x0,float x1,float z0,float z1) {
            segment({x0,0,z0},{x1,0,z0});segment({x1,0,z0},{x1,0,z1});
            segment({x1,0,z1},{x0,0,z1});segment({x0,0,z1},{x0,0,z0});
        };
        if(officeOverlook::contains(position.x,position.z)) rectangle(-4.8f,-2.9f,-41.8f,-37.6f);
        for(const auto& b:officeStorage::props) {
            const auto h=b.size*.5f;
            const float floor=floorAt(position+glm::vec3(0,eyeHeight-moonRadius_,0));
            if(position.y+moonRadius_>=floor+b.center.y-h.y && position.y-moonRadius_<=floor+b.center.y+h.y)
                rectangle(b.center.x-h.x,b.center.x+h.x,b.center.z-h.z,b.center.z+h.z);
        }
        for(float x:{-6.6f,-7.8f}) for(float z:{-4.6f,-7.4f}) rectangle(x-.06f,x+.06f,z-.06f,z+.06f);
        rectangle(-6.5f,-4.3f,-9.15f,-8.45f);
        const auto doorEnd=glm::vec3(-2.4f,0,-4.9f)+glm::vec3(-std::sin(door_*glm::half_pi<float>()),0,-std::cos(door_*glm::half_pi<float>()))*2.2f;
        segment({-2.4f,0,-4.9f},doorEnd,.05f);
    }
    position.x=p.x;position.z=p.y;velocity.x=v.x;velocity.z=v.y;
}
inline bool OfficeCorridor::moonVisible(glm::vec3 eye) const {
    if(inMoonCover()) return false;
    const auto model=panelModel(levelBase(eye)-flightDrop,panelAngle_);
    const auto inv=glm::inverse(model);
    const auto localEye=glm::vec3(inv*glm::vec4(eye,1));
    const auto ray=moonPosition_-eye;
    if(glm::length(ray)>.001f) {
        const auto hit=perspective::rayBoxDistance(localEye,glm::vec3(inv*glm::vec4(glm::normalize(ray),0)),
            {-panelWidth*.5f,panelHeight*.5f,0},{panelWidth*.5f,panelHeight*.5f,.021f});
        if(hit && *hit<glm::length(ray)-moonRadius_) return false;
    }
    const int samples=std::max(2,int(std::ceil(glm::distance(eye,moonPosition_)/.12f)));
    for(int i=1;i<samples;++i) {
        const auto q=glm::mix(eye,moonPosition_,float(i)/samples);
        if(!inside(q.x,q.z)) return false;
        const float base=groundAt(phase(q));
        const float floor=officeOverlook::contains(q.x,q.z)?floorAt(q+glm::vec3(0,eyeHeight,0)):
            base-std::round((base-q.y)/loopDrop)*loopDrop;
        if(q.z< -37.2f && ((q.z> -40.2f && std::abs(q.x-1.38f)<.14f) ||
                           (q.z> -39.2f && std::abs(q.x+1.38f)<.14f))) return false;
        if(q.y<floor-.15f || q.y>floor+3.5f) return false;
        if(std::abs(q.z-officeCabinet::plane)<.08f && std::abs(q.x)>panelWidth*.5f) return false;
        if(cabinetFlatness_<1) {
            const auto d=glm::abs(q-glm::vec3(0,floor,0)-officeCabinet::center(cabinetFlatness_));
            const auto h=officeCabinet::halfSize(cabinetFlatness_);
            if(d.x<h.x && d.y<h.y && d.z<h.z) return false;
        }
        for(const auto& b:officeStorage::props) {
            const auto d=glm::abs(q-glm::vec3(0,floor,0)-b.center),h=b.size*.5f;
            if(d.x<h.x && d.y<h.y && d.z<h.z) return false;
        }
        if(q.x>.58f && q.x<2.2f && q.z< -3.7f && q.z> -9.3f && q.y<floor+1.04f) return false;
        if(std::abs(q.x+2.4f)<.12f && q.z< -2.5f && q.z> -9.5f &&
           (door_<.99f || q.z> -4.9f || q.z< -7.1f)) return false;
    }
    return true;
}
inline void OfficeCorridor::steerMoonCorner(glm::vec3& horizontal,float dt,bool nearGround) {
    const float speed=glm::length(horizontal);
    const float s=localStation(moonS_),t=std::fmod(s,edgeLength);
    const int flight=int(s/edgeLength);
    // Only a downhill stair approach arms the next corner. A deliberate
    // release on a landing (including the cabinet puzzle) remains freely aimed.
    if(nearGround && t>12 && t<28 && speed>.5f && glm::dot(horizontal,forward(flight))>speed*.7f) {
        moonTurnCorner_=(flight+1)%3;moonTurning_=false;moonCornerExit_=false;
        moonTurnOffset_=glm::clamp(glm::dot(moonPosition_-vertex(flight),right(flight)),-.6f,.6f);
    }
    if(moonTurnCorner_<0 || speed<.15f) return;
    const auto corner=vertex(moonTurnCorner_),outgoing=forward(moonTurnCorner_);
    auto delta=moonPosition_-corner;delta.y=0;
    const float before=-glm::dot(delta,forward(moonTurnCorner_-1));
    const float after=glm::dot(delta,outgoing);
    if(!moonTurning_) {
        if(before>6.f || before< -2.f || glm::length(delta)>7.f) return;
        moonTurning_=true;
    }
    if(after>7.f && glm::dot(horizontal,outgoing)>speed*.85f) {
        moonTurnCorner_=-1;moonTurning_=false;return;
    }
    // Turn velocity gradually toward the open next flight, retaining lateral
    // variation and speed. Position is still integrated and all collisions run.
    if(before<3.1f) moonCornerExit_=true;
    // The archive cupboard occupies the inside of the first turn. Enter that
    // corner on its open side before rounding it; never bypass its collision.
    const float entryOffset=moonTurnCorner_==1?std::min(-.4f,moonTurnOffset_):moonTurnOffset_;
    const auto target=moonCornerExit_?
        corner+outgoing*std::max(6.f,after+5.f)+right(moonTurnCorner_)*moonTurnOffset_:
        corner-forward(moonTurnCorner_-1)*2.5f+right(moonTurnCorner_-1)*entryOffset;
    const auto desired=target-moonPosition_;
    const float heading=std::atan2(horizontal.z,horizontal.x);
    const float angle=std::remainder(std::atan2(desired.z,desired.x)-heading,glm::two_pi<float>());
    const float turned=heading+glm::clamp(angle,-2.4f*dt,2.4f*dt);
    horizontal={std::cos(turned)*speed,0,std::sin(turned)*speed};
}
inline void OfficeCorridor::stepMoon(float dt,glm::vec3 eye) {
    const auto before=moonPosition_;
    const float t=std::fmod(localStation(moonS_),edgeLength);
    const float support=moonSupport(moonS_);
    const bool onStair=t>10 && t<30;
    const bool nearGround=moonPosition_.y<=support+.22f;
    glm::vec3 horizontal{moonVelocity_.x,0,moonVelocity_.z};
    if(onStair && nearGround) horizontal+=forward(int(std::floor(moonS_/edgeLength)))*2.3f*dt;
    const float speed=glm::length(horizontal);
    if(speed>0) horizontal*=std::min(6.f,std::max(0.f,speed-(onStair?.04f:.18f)*dt))/speed;
    steerMoonCorner(horizontal,dt,nearGround);
    moonVelocity_.x=horizontal.x;moonVelocity_.z=horizontal.z;
    moonVelocity_.y-=9.8f*dt;
    moonPosition_+=moonVelocity_*dt;
    collideMoon(moonPosition_,moonVelocity_);
    moonS_+=std::remainder(phase(moonPosition_)-localStation(moonS_),routeLength);
    const float ground=officeOverlook::contains(moonPosition_.x,moonPosition_.z)?
        floorAt(moonPosition_+glm::vec3(0,eyeHeight-moonRadius_,0))+moonRadius_:moonSupport(moonS_);
    if(moonPosition_.y<ground) {
        moonPosition_.y=ground;
        // Actual step/ground contact makes a small bounce; no scripted sine motion.
        moonVelocity_.y=moonVelocity_.y<-.65f?-moonVelocity_.y*.22f:0.f;
    }
    const glm::vec3 travelled{moonPosition_.x-before.x,0,moonPosition_.z-before.z};
    if(glm::length(travelled)>.00001f) {
        const auto axis=glm::normalize(glm::cross(glm::vec3(0,1,0),travelled));
        moonRotation_=glm::rotate(glm::mat4(1),glm::length(travelled)/moonRadius_,axis)*moonRotation_;
    }
    // Keep the impossible return, but preserve lateral position and momentum.
    // A player following closely never sees the moon pop to another storey.
    if(moonS_>=returnAt_ && localStation(moonS_)>102 && glm::distance(eye,moonPosition_)>4.f && !moonVisible(eye)) {
        moonPosition_.y+=loopDrop;
        if(!moonVisible(eye)) {
            moonS_-=routeLength;++moonReturns_;
            returnAt_=(std::floor(moonS_/routeLength)+1)*routeLength+102.5f;
        } else moonPosition_.y-=loopDrop;
    }
}
