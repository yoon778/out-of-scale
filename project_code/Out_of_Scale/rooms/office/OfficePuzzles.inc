std::array<Item,5> items_{};
int held_=-1;
float heldRatio_=0, fallSpeed_=0, dropGrowth_=0;
glm::mat3 grabAxes_{1.f};
bool escaped_=false;
bool windowRequested_=false;
bool windowSideReveal_=false;
WindowView windowInteriorView_{};
std::array<glm::vec3,2> windowSubjects_{};
float windowProgress_=0.f;
float windowCameraTime_=0.f;
float windowCompareTime_=0.f;
float archiveConfirmTime_=0.f;
static constexpr float windowOpenSeconds=.39f, windowCloseSeconds=.42f;
static constexpr float windowCutTime=.14f, windowFadeEnd=.30f;
static constexpr float sideRevealEnd=1.32f, windowCenterTime=3.15f;
static constexpr float windowCompareSeconds=.22f;
static constexpr float archiveConfirmSeconds=.32f;
bool recordsNoticeSeen_=false, recordsDoorOpening_=false;
std::array<int,3> recordsEntry_{};
size_t recordsEntryLength_=0;
float recordsDoorSlide_=0.f, recordsEntryError_=0.f;
static constexpr int tray=static_cast<int>(ItemId::File);
static constexpr int archiveA=static_cast<int>(ItemId::ArchiveA);
static constexpr int archiveB=static_cast<int>(ItemId::ArchiveB);
static constexpr int lampA=static_cast<int>(ItemId::LampA);
static constexpr int lampB=static_cast<int>(ItemId::LampB);
static constexpr float dropClearance=.025f, minimumDropScale=.08f, maximumTrayScale=2.57f;
static constexpr float materializedArchiveScale=2.70f;

#include "OfficeAmes.inc"

void resetPuzzles() {
    items_[tray]={office::point(3.2f,2.29f,1.025f),{.9f,.66f,1.5f},.5f};
    for(int id:{archiveA,archiveB}) {
        const float u=receivingU+(id==archiveA?-.46f:.46f);
        items_[id]={office::point(u,receivingV,receivingTop+archiveSize.y*.5f),archiveSize,1.f};
    }
    for(int id:{lampA,lampB}) {
        const auto& bay=sortingBays[id-lampA];
        items_[id]={office::point(bay.placementU,bay.placementV,bay.top+deskLampSize.y*.5f),deskLampSize,1.f};
    }
}

static Bounds bounds(glm::vec3 center,glm::vec3 size) { return {center-size*.5f,center+size*.5f}; }
static glm::vec3 center(const Bounds& b) { return (b.min+b.max)*.5f; }
static Bounds itemBounds(const Item& item) { return bounds(item.center,item.dimensions*item.scale); }
static bool intersects(const Bounds& a,const Bounds& b) {
    constexpr float epsilon=.003f;
    return a.min.x<b.max.x-epsilon && a.max.x>b.min.x+epsilon &&
           a.min.y<b.max.y-epsilon && a.max.y>b.min.y+epsilon &&
           a.min.z<b.max.z-epsilon && a.max.z>b.min.z+epsilon;
}
static std::vector<Bounds> itemSolids(const Item& item,int id) {
    const auto b=itemBounds(item);
    if(id!=tray) return {b};
    std::vector<Bounds> treads;
    const float depth=(b.max.z-b.min.z)/3;
    for(int i=0;i<3;++i) {
        treads.push_back({{b.min.x,b.min.y,b.max.z-depth*(i+1)},
            {b.max.x,b.min.y+item.dimensions.y*item.scale*(i+1)/3,b.max.z-depth*i}});
    }
    return treads;
}
std::vector<Bounds> movementSolids(int ignore=-1) const {
    auto result=solids_;
    result.push_back(windowBarrier());
    if(recordsDoorSlide_<1.f) result.push_back(recordsDoorBarrier());
    for(int id=0;id<static_cast<int>(items_.size());++id) {
        if(id==held_ || id==ignore) continue;
        const auto parts=itemSolids(items_[id],id);
        result.insert(result.end(),parts.begin(),parts.end());
    }
    return result;
}
bool rayBlocked(glm::vec3 eye,glm::vec3 direction,float length,int ignore,bool throughShutter=false) const {
    const auto blocks=[&](const Bounds& b) {
        const auto hit=perspective::rayBoxDistance(eye,direction,center(b),(b.max-b.min)*.5f);
        return hit && *hit<length-.018f;
    };
    if((!throughShutter && windowProgress_<1.f && blocks(windowBarrier())) ||
       (recordsDoorSlide_<1.f && blocks(recordsDoorBarrier())) ||
       std::any_of(solids_.begin(),solids_.end(),blocks)) return true;
    for(int id=0;id<static_cast<int>(items_.size());++id) {
        if(id==ignore || id==held_) continue;
        for(const auto& b:itemSolids(items_[id],id)) if(blocks(b)) return true;
    }
    return false;
}
bool visible(glm::vec3 eye,glm::vec3 point,int ignore,bool throughShutter=false) const {
    const auto offset=point-eye;
    const float length=glm::length(offset);
    return length>.001f && !rayBlocked(eye,offset/length,length,ignore,throughShutter);
}
bool onItem(int id,glm::vec3 eye) const {
    for(const auto& b:itemSolids(items_[id],id))
        if(overlapXZ(eye,b) && std::abs(eye.y-eyeHeight-b.max.y)<.065f) return true;
    return false;
}
bool validPose(const Item& item,int id,glm::vec3 eye) const {
    const auto b=itemBounds(item);
    if(overlap(eye,b)) return false;
    if(id==tray) {
        if(item.scale<minimumDropScale || item.scale>maximumTrayScale+.001f ||
            b.min.y<-.004f || b.max.y>ceilingHeight-.02f || b.min.z<office::point(0,7.91f).z ||
            b.max.z>office::point(0,.04f).z || b.min.x<office::point(trayMinU,0).x ||
            b.max.x>office::point(copyRight-.04f,0).x) return false;
    } else if(!fitsRecords(b) && !fitsCopyRoom(b)) return false;
    for(const auto& solid:solids_) if(intersects(b,solid)) return false;
    for(int other=0;other<static_cast<int>(items_.size());++other)
        if(other!=id && other!=held_ && intersects(b,itemBounds(items_[other]))) return false;
    return true;
}

static bool fitsRecords(const Bounds& b) {
    const float left=uAt(b.min.x), right=uAt(b.max.x);
    return left>=recordsLeft+.035f && right<=recordsRight-.035f &&
        vAt(b.max.z)>=recordsFront+.21f && vAt(b.min.z)<=recordsBackAt(left-.035f)-.035f;
}
static bool fitsCopyRoom(const Bounds& b) {
    return uAt(b.min.x)>=.035f && uAt(b.max.x)<=copyRight-.035f &&
        vAt(b.max.z)>=.035f && vAt(b.min.z)<=windowV-.035f;
}
static bool fitsSortingBay(const Bounds& b,const SortingBay& bay) {
    return uAt(b.min.x)>=bay.left && uAt(b.max.x)<=bay.right &&
        vAt(b.max.z)>=bay.front && vAt(b.min.z)<=bay.back;
}
static int sortingBayOf(const Item& item) {
    const auto b=itemBounds(item);
    for(int i=0;i<static_cast<int>(sortingBays.size());++i)
        if(std::abs(b.min.y-sortingBays[i].top)<.012f && fitsSortingBay(b,sortingBays[i])) return i;
    return -1;
}
static bool isDeskLamp(int id) { return id==lampA || id==lampB; }
static void setPropOnSupport(Item& item,int id) {
    auto half=item.dimensions*item.scale*.5f;
    if(isDeskLamp(id)) {
        half.x=lampFootRadii.x*lampModelScale;
        half.z=lampFootRadii.y*lampModelScale;
    }
    const auto b=bounds(item.center,half*2.f);
    const auto corners=std::array{walkingFloor(b.min),walkingFloor(b.max),
        walkingFloor({b.min.x,b.min.y,b.max.z}),walkingFloor({b.max.x,b.min.y,b.min.z})};
    item.center.y=*std::max_element(corners.begin(),corners.end())+item.dimensions.y*item.scale*.5f;
}
std::optional<Item> propPlacement(glm::vec3 eye,glm::vec3 direction,bool* lampInSlot=nullptr) const {
    if(direction.y>=-.045f) return {};
    const auto aboveFloor=[&](float distance) {
        const auto p=eye+direction*distance;
        return p.y>walkingFloor(p);
    };
    constexpr float searchStep=.10f;
    constexpr int intervals=51;
    int firstContact=1;
    while(firstContact<=intervals && aboveFloor(firstContact*searchStep)) ++firstContact;
    if(firstContact>intervals) return {};
    float low=(firstContact-1)*searchStep,high=firstContact*searchStep;
    for(int i=0;i<16;++i) {
        const float mid=(low+high)*.5f;
        if(aboveFloor(mid)) low=mid;
        else high=mid;
    }
    auto pose=items_[held_];
    pose.center=eye+direction*high;
    if(inRecords(eye)) {
        for(const auto& bay:sortingBays) {
            const float u=uAt(pose.center.x), v=vAt(pose.center.z);
            if(u<bay.left || u>bay.right || v<bay.front || v>bay.back ||
               std::abs(pose.center.y-bay.top)>.012f) continue;
            Item centered=pose;
            centered.center=office::point(bay.placementU,bay.placementV,
                                          bay.top+centered.dimensions.y*centered.scale*.5f);
            if(validPose(centered,held_,eye) && visible(eye,centered.center,held_)) return centered;
            if(lampInSlot && !isDeskLamp(held_)) {
                const auto target=itemBounds(centered);
                *lampInSlot=intersects(target,itemBounds(items_[lampA])) || intersects(target,itemBounds(items_[lampB]));
            }
            return {};
        }
    }
    const auto destination=itemBounds(pose);
    if(inRecords(eye)?!fitsRecords(destination):!fitsCopyRoom(destination)) return {};
    setPropOnSupport(pose,held_);
    if(!validPose(pose,held_,eye) || !visible(eye,pose.center,held_)) return {};
    return pose;
}

bool withinWindow(glm::vec3 eye,glm::vec3 point) const {
    const float wallZ=office::point(0,windowV).z;
    if(eye.z<=wallZ || point.z>=wallZ) return false;
    const auto ray=glm::mix(eye,point,(eye.z-wallZ)/(eye.z-point.z));
    return uAt(ray.x)>windowLeft+.10f && uAt(ray.x)<windowRight-.10f &&
        ray.y>windowBottom+.03f && ray.y<windowTop-.03f;
}
bool originalSeen(int id,glm::vec3 eye) const {
    const auto& item=items_[id];
    if(item.scale>1.001f || held_==id) return false;
    const auto b=itemBounds(item);
    for(float fraction:{.25f,.75f}) {
        auto sample=item.center; sample.y=glm::mix(b.min.y,b.max.y,fraction);
        if(!withinWindow(eye,sample) || !visible(eye,sample,id,true)) return false;
    }
    return true;
}
std::optional<Item> formArchive(int id,glm::vec3 eye) const {
    const int other=id==archiveA?archiveB:archiveA;
    auto result=items_[id];
    if(held_==id || held_==other || result.scale>1.001f || items_[other].scale>1.001f ||
       sortingBayOf(result)!=0 || sortingBayOf(items_[other])!=1) return {};
    const float originalScale=result.scale;
    result.scale=materializedArchiveScale;
    // Its center remains on the tabletop even when the expanded edges overhang it.
    result.center.y+=(result.scale-originalScale)*result.dimensions.y*.5f;
    if(!validPose(result,id,eye)) return {};
    return result;
}

struct DropDepthRange {
    float first, last;
    bool clipBelow(float origin,float slope,float limit) {
        if(slope>0) last=std::min(last,(limit-origin)/slope);
        else if(slope<0) first=std::max(first,(limit-origin)/slope);
        else if(origin>limit) return false;
        return first<=last;
    }
};

static float dropSupport(const Bounds& footprint,float bottom,std::span<const Bounds> solids) {
    float support=0.f;
    for(const auto& solid:solids) {
        if(solid.max.y<=bottom+.001f && solid.max.x>footprint.min.x && solid.min.x<footprint.max.x &&
           solid.max.z>footprint.min.z && solid.min.z<footprint.max.z)
            support=std::max(support,solid.max.y);
    }
    return support;
}

std::optional<Item> dropPlacement(glm::vec3 eye,glm::vec3 direction) const {
    if(heldRatio_<=0) return {};
    const auto solids=movementSolids(tray);
    Item pose=items_[tray];
    const glm::vec2 horizontalAim{direction.x,direction.z};

    const auto half=pose.dimensions*.5f;
    const auto lower=direction-half*heldRatio_;
    const auto upper=direction+half*heldRatio_;
    const glm::vec3 roomMin=office::point(trayMinU,7.91f,0);
    const glm::vec3 roomMax=office::point(copyRight-.04f,.04f,ceilingHeight-.02f);
    DropDepthRange depth{0,maximumTrayScale/heldRatio_};
    for(int axis=0;axis<3;++axis) {
        if(!depth.clipBelow(-eye[axis],-lower[axis],-roomMin[axis]) ||
           !depth.clipBelow(eye[axis],upper[axis],roomMax[axis])) return {};
    }
    // Like the barracks props, grow along the sight ray until the held
    // object's volume is just short of its first collision.
    for(const auto& solid:solids) {
        DropDepthRange hit{0,depth.last};
        bool intersectsRay=true;
        for(int axis=0;axis<3 && intersectsRay;++axis) {
            intersectsRay=hit.clipBelow(eye[axis],lower[axis],solid.max[axis]+dropClearance) &&
                hit.clipBelow(-eye[axis],-upper[axis],-solid.min[axis]+dropClearance);
        }
        if(intersectsRay) depth.last=hit.first;
    }
    pose.center=eye+direction*depth.last;
    pose.scale=heldRatio_*depth.last;
    if(depth.last>=depth.first && validPose(pose,tray,eye)) return pose;

    // A close obstruction can leave no room on the ray. Try a small release
    // near the feet, starting on the side the player is looking at.
    const float feet=eye.y-eyeHeight;
    const glm::vec2 forward=glm::length(horizontalAim)>.0001f?glm::normalize(horizontalAim):glm::vec2{1,0};
    const glm::vec2 right{-forward.y,forward.x};
    const glm::vec2 headings[]{ {}, forward, forward+right, forward-right, right, -right,
                               -forward+right, -forward-right, -forward };
    const float preferred=std::clamp(heldRatio_*eyeHeight/(1+heldRatio_*half.y),minimumDropScale,maximumTrayScale);
    for(const auto& heading:headings) {
        const bool below=heading==glm::vec2{};
        for(float scale:{preferred,minimumDropScale}) {
            pose.scale=scale;
            const auto step=glm::abs(heading);
            const float alongX=step.x>.0001f?(radius+dropClearance+half.x*scale)/step.x:1000.f;
            const float alongZ=step.y>.0001f?(radius+dropClearance+half.z*scale)/step.y:1000.f;
            const auto offset=heading*std::min(alongX,alongZ);
            pose.center={eye.x+offset.x,eye.y,eye.z+offset.y};
            const float support=dropSupport(itemBounds(pose),feet,solids);
            float gap=dropClearance;
            if(below) gap=std::min(gap,feet-support-2*half.y*scale);
            if(gap<0) continue;
            pose.center.y=support+gap+half.y*scale;
            if(validPose(pose,tray,eye)) return pose;
        }
    }
    return {};
}

void updateDrop(float dt,glm::vec3 eye) {
    auto& item=items_[tray];
    if(dt<=0 || held_==tray) return;
    auto solids=movementSolids(tray);
    solids.push_back({eye-glm::vec3(radius,eyeHeight,radius),eye+glm::vec3(radius,headClearance,radius)});
    const auto body=itemBounds(item);
    const float support=dropSupport(body,body.min.y,solids);
    const float fall=std::max(0.f,-(fallSpeed_-4.9f*dt)*dt);
    const float bottom=std::max(support,body.min.y-fall);
    const float distance=std::max(0.f,body.min.y-bottom);
    fallSpeed_=bottom<=support+.001f?0.f:fallSpeed_-9.8f*dt;

    const float halfHeight=item.dimensions.y*.5f;
    if(distance>0) {
        item.center.y=bottom+halfHeight*item.scale;
        float maximum=std::min(item.scale+distance*dropGrowth_,maximumTrayScale);
        if(maximum>item.scale) {
            Item grown=item;
            const auto fits=[&](float scale) {
                grown.scale=scale;
                grown.center.y=bottom+halfHeight*scale;
                const auto grownBounds=itemBounds(grown);
                return validPose(grown,tray,eye) &&
                    std::none_of(solids.begin(),solids.end(),[&](const Bounds& solid) {
                        return intersects(grownBounds,solid);
                    });
            };
            if(fits(maximum)) item=grown;
            else {
                float minimum=item.scale;
                for(int iteration=0;iteration<10;++iteration) {
                    const float scale=(minimum+maximum)*.5f;
                    if(fits(scale)) {
                        minimum=scale;
                        item=grown;
                    } else maximum=scale;
                }
            }
        }
    }
}

std::vector<MeshVertex> fileOrganizerMesh() const {
    constexpr glm::vec3 frame{.23f,.34f,.37f};
    constexpr glm::vec3 lip{.31f,.44f,.47f};
    constexpr glm::vec3 pages{.92f,.90f,.81f};
    constexpr glm::vec3 folders[]{{.81f,.62f,.32f},{.48f,.66f,.62f},{.71f,.45f,.40f}};
    std::vector<MeshVertex> mesh;
    const auto tiers = itemSolids(Item{}, tray);
    for (size_t i = 0; i < tiers.size(); ++i) {
        const auto& tier = tiers[i];
        const auto size = tier.max - tier.min;
        // Each subpart uses normalized tray coordinates. The top of the
        // thick folder packet coincides with the existing collision tread.
        const auto part = [&](glm::vec3 a, glm::vec3 b, glm::vec3 color) {
            appendMesh(mesh, {{tier.min + a * size, tier.min + b * size}, color});
        };
        const float base = .14f / static_cast<float>(i + 1);
        part({0,0,0}, {1,base,1}, frame);
        part({0,base,0}, {1,.77f,.10f}, frame);
        part({0,base,.10f}, {.065f,.74f,.31f}, frame);
        part({.935f,base,.10f}, {1,.74f,.31f}, frame);
        part({0,.70f,.10f}, {1,.78f,1}, frame);
        part({0,.78f,.10f}, {.065f,.98f,1}, lip);
        part({.935f,.78f,.10f}, {1,.98f,1}, lip);
        // The paper edges sit behind the front lip, with a folder cover and
        // a tab visible from the normal downward view at pickup size.
        part({.10f,.78f,.13f}, {.90f,.945f,.84f}, pages);
        part({.085f,.945f,.11f}, {.915f,.985f,.87f}, folders[i]);
        const float tab = .16f + .21f * static_cast<float>(i);
        part({tab,.985f,.68f}, {tab+.17f,.998f,.91f}, folders[i]);
        part({tab+.02f,.996f,.72f}, {tab+.15f,1,.79f}, pages);
        for (float seam : {.815f,.865f,.91f})
            part({.115f,seam,.840f}, {.885f,seam+.009f,.844f}, pages*.72f);
        // A recessed pull lip and a paper label on the side identify the tray
        // when the player approaches it from either wall of the copy room.
        for (float x : {-.002f,.993f})
            part({x,.81f,.40f}, {x+.009f,.91f,.72f}, pages);
        for (float x : {.065f,.66f})
            part({x,.78f,.94f}, {x+.275f,.86f,1}, lip);
    }
    return mesh;
}

static std::vector<MeshVertex> deskLampMesh() {
    struct Ring { float y, xRadius, zRadius; };
    constexpr int segments=20;
    std::vector<MeshVertex> mesh;
    const auto part=[&](std::span<const Ring> rings,float shiftX,glm::vec3 tint) {
        const auto vertex=[&](Ring ring,int segment) {
            constexpr float turn=6.283185307f;
            const float angle=turn*segment/segments;
            return glm::vec3((shiftX+std::cos(angle)*ring.xRadius)*lampModelScale,
                             ring.y*lampModelScale-deskLampSize.y*.5f,
                             std::sin(angle)*ring.zRadius*lampModelScale);
        };
        for(int segment=0;segment<segments;++segment) {
            const int next=(segment+1)%segments;
            const float shade=.80f+.17f*std::sin(6.283185307f*(segment+.5f)/segments);
            for(size_t level=1;level<rings.size();++level) {
                const auto a=vertex(rings[level-1],segment), b=vertex(rings[level-1],next);
                const auto c=vertex(rings[level],next), d=vertex(rings[level],segment);
                for(auto p:{a,d,c,a,c,b}) mesh.push_back({p,tint*shade});
            }
            const auto bottom=rings.front(), top=rings.back();
            for(auto p:{vertex({bottom.y,0,0},0),vertex(bottom,segment),vertex(bottom,next)})
                mesh.push_back({p,tint*.72f});
            for(auto p:{vertex({top.y,0,0},0),vertex(top,next),vertex(top,segment)})
                mesh.push_back({p,tint});
        }
    };
    constexpr glm::vec3 dark{.25f,.34f,.31f}, brass{.71f,.57f,.28f}, shade{.98f,.70f,.27f};
    constexpr std::array base{Ring{0,lampFootRadii.x,lampFootRadii.y},Ring{.014f,.202f,.144f},
                              Ring{.049f,.200f,.142f},Ring{.066f,.172f,.119f}};
    constexpr std::array column{Ring{.064f,.053f,.046f},Ring{.090f,.049f,.043f},
                                Ring{.120f,.034f,.029f},Ring{.425f,.031f,.027f},
                                Ring{.452f,.044f,.036f},Ring{.486f,.047f,.040f}};
    constexpr std::array rim{Ring{.443f,.242f,.151f},Ring{.452f,.258f,.164f},Ring{.472f,.260f,.166f}};
    constexpr std::array shell{rim.back(),Ring{.498f,.251f,.159f},Ring{.567f,.209f,.139f},
                               Ring{.621f,.141f,.102f},Ring{.647f,.068f,.055f}};
    constexpr std::array bulb{Ring{.440f,.220f,.137f},Ring{.450f,.226f,.142f}};
    part(base,0,dark);
    part(column,-.011f,brass);
    part(rim,0,{.72f,.48f,.18f});
    part(shell,0,shade);
    part(bulb,0,{.99f,.94f,.76f});
    return mesh;
}

enum class Action { None, Grab, Place, OpenWindow, CloseWindow, MaterializeArchive, ReadAccessNotice, EnterAccessDigit,
                    MoveLamp, NeedBoth, NeedPlacement, NeedSpace };
struct Interaction {
    Action action=Action::None;
    int id=-1;
};

bool canOpenWindow(glm::vec3 eye,glm::vec3 direction) const {
    if(direction.z>=0.f || vAt(eye.z)>=windowV || !onObservationTread(eye)) return false;
    const auto aperture=windowBarrier();
    const auto hit=perspective::rayBoxDistance(eye,direction,center(aperture),
        (aperture.max-aperture.min)*.5f+glm::vec3(.08f,.07f,0));
    return hit && *hit<=2.25f && !rayBlocked(eye,direction,*hit,-1);
}

struct ArchiveInspection {
    Action status=Action::None;
    int id=-1;
    Item pose{};
};

ArchiveInspection inspectArchives() const {
    if(!inspectingWindow()) return {};
    const auto& a=items_[archiveA];
    const auto& b=items_[archiveB];
    if(a.scale>1.001f || b.scale>1.001f || (!inRecords(a.center) && !inRecords(b.center))) return {};
    const auto eye=inspectionEye();
    if(!originalSeen(archiveA,eye) || !originalSeen(archiveB,eye)) return {Action::NeedBoth};
    const int firstBay=sortingBayOf(a), secondBay=sortingBayOf(b);
    if(firstBay<0 || secondBay<0 || firstBay==secondBay) return {Action::NeedPlacement};
    const int id=firstBay==0?archiveA:archiveB;
    if(const auto pose=formArchive(id,eye)) return {Action::MaterializeArchive,id,*pose};
    return {Action::NeedSpace};
}

bool onObservationTread(glm::vec3 eye) const {
    if(held_>=0) return false;
    const auto b=itemBounds(items_[tray]);
    const auto viewEye=office::point(viewU,viewV,viewY);
    const float topTreadFront=glm::mix(b.min.z,b.max.z,1.f/3.f);
    // Allow the high tread to reach the window approach at an offset.
    if(b.max.y+eyeHeight<2.89f || !overlapXZ(eye,b) ||
       b.min.x>viewEye.x+.60f || b.max.x<viewEye.x-.60f ||
       b.min.z>viewEye.z+.60f || topTreadFront<viewEye.z-.60f) return false;
    return eye.z<topTreadFront+radius && std::abs(eye.y-eyeHeight-b.max.y)<.006f;
}

void updateRecordsAccess(float dt) {
    recordsEntryError_=std::max(0.f,recordsEntryError_-dt);
    if(recordsDoorOpening_) recordsDoorSlide_=std::min(1.f,recordsDoorSlide_+dt/.56f);
    if(recordsNoticeSeen_ || !windowCentered()) return;
    const auto lensEye=inspectionEye();
    const auto notice=recordsNoticePoint();
    recordsNoticeSeen_=withinWindow(lensEye,notice) && visible(lensEye,notice,-1);
}

Interaction recordsAccessInteraction(glm::vec3 eye,glm::vec3 direction) const {
    if(recordsDoorOpening_ || vAt(eye.z)>=recordsPanelV || direction.z>=0.f) return {};
    const auto hit=perspective::rayBoxDistance(eye,direction,
        office::point(recordsPanelU,recordsPanelV,recordsPanelY),{.218f,.245f,.039f});
    if(!hit || *hit>2.25f || rayBlocked(eye,direction,*hit,-1)) return {};
    if(!recordsNoticeSeen_) return {Action::ReadAccessNotice};
    for(int button=0;button<4;++button) {
        if(perspective::rayBoxDistance(eye,direction,recordsButtonCenter(button),{.079f,.068f,.022f}))
            return {Action::EnterAccessDigit,button+1};
    }
    return {};
}

void enterRecordsDigit(int digit) {
    recordsEntryError_=0.f;
    recordsEntry_[recordsEntryLength_++]=digit;
    if(recordsEntryLength_!=recordsEntry_.size()) return;
    recordsDoorOpening_=recordsEntry_==recordsAccessCode;
    if(!recordsDoorOpening_) {
        recordsEntryLength_=0;
        recordsEntryError_=.7f;
    }
}

void drawObservationShutter() const {
    if(archiveConfirmTime_>0.f) {
        const float age=archiveConfirmSeconds-archiveConfirmTime_;
        const float glow=glm::smoothstep(0.f,.075f,age)*(1.f-glm::smoothstep(.09f,archiveConfirmSeconds,age));
        if(glow>0.f)
            renderer_.drawBox(office::point(viewU,7.931f,windowBottom-.023f),
                              {.38f,.042f,.004f},glm::mix(glm::vec3(.21f,.48f,.40f),glm::vec3(.37f,.68f,.49f),glow));
    }
    if(windowProgress_>=1.f) return;
    const auto aperture=windowBarrier();
    const auto middle=center(aperture);
    const float leafWidth=(aperture.max.x-aperture.min.x)*.5f;
    const float height=aperture.max.y-aperture.min.y;
    // Start revealing the room after the camera has begun moving toward the window.
    const float offset=glm::smoothstep(.14f,1.f,windowProgress_)*leafWidth;
    for(float side:{-1.f,1.f}) {
        const float x=middle.x+side*(leafWidth*.5f+offset);
        const float z=middle.z+side*.003f;
        renderer_.drawBox({x,middle.y,z},{leafWidth+.018f,height+.028f,.075f},{.45f,.52f,.49f});
        renderer_.drawBox({x,middle.y,z+.039f},{leafWidth-.095f,height-.125f,.014f},{.50f,.57f,.53f});
        renderer_.drawBox({x-side*(leafWidth*.5f-.127f),middle.y,z+.049f},
                          {.041f,.226f,.047f},{.23f,.31f,.28f});
    }
}

void drawRecordsAccess() const {
    if(recordsDoorSlide_<1.f) {
        const auto door=recordsDoorBarrier();
        const auto middle=center(door);
        const float width=(door.max.x-door.min.x)*.5f;
        const float height=door.max.y-.025f;
        const float slide=glm::smoothstep(0.f,1.f,recordsDoorSlide_)*width;
        for(float side:{-1.f,1.f}) {
            const float x=middle.x+side*(width*.5f+slide);
            renderer_.drawBox({x,.025f+height*.5f,middle.z},{width-.014f,height,.12f},{.45f,.51f,.47f});
            renderer_.drawBox({x,.19f,middle.z+.063f},{width-.035f,.17f,.013f},{.60f,.63f,.56f});
            renderer_.drawBox({x-side*(width*.5f-.19f),1.19f,middle.z+.074f},
                              {.044f,.32f,.047f},{.25f,.32f,.29f});
        }
    }
    for(size_t i=0;i<recordsEntry_.size();++i) {
        auto light=glm::vec3(.26f,.29f,.25f);
        if(recordsDoorOpening_) light={.33f,.78f,.53f};
        else if(recordsEntryError_>0.f) light={.81f,.34f,.24f};
        else if(i<recordsEntryLength_) light={.90f,.74f,.39f};
        renderer_.drawBox(office::point(recordsPanelU+(static_cast<float>(i)-1.f)*.085f,
                                       recordsPanelV-.012f,recordsPanelY+.164f),{.050f,.023f,.014f},light);
    }
}

Interaction resolveAction(glm::vec3 eye,glm::vec3 direction,const std::optional<Item>& placement,
                          Action archiveStatus) const {
    if(inspectingWindow()) {
        if(!windowCentered()) return {};
        if(archiveStatus==Action::MaterializeArchive)
            return {windowCompareTime_>=windowCompareSeconds?Action::MaterializeArchive:Action::None};
        return {Action::CloseWindow};
    }
    if(held_>=0) {
        if(placement) return {Action::Place};
        bool lampInSlot=false;
        if(held_==archiveA || held_==archiveB) propPlacement(eye,direction,&lampInSlot);
        return {lampInSlot?Action::MoveLamp:Action::None};
    }
    if(canOpenWindow(eye,direction)) return {Action::OpenWindow};
    if(const auto access=recordsAccessInteraction(eye,direction);access.action!=Action::None) return access;
    float nearest=3.2f;
    int found=-1;
    for(int id=0;id<static_cast<int>(items_.size());++id) {
        if(onItem(id,eye) || inRecords(eye)!=inRecords(items_[id].center)) continue;
        for(const auto& part:itemSolids(items_[id],id)) {
            const auto hit=perspective::rayBoxDistance(eye,direction,center(part),(part.max-part.min)*.5f);
            if(hit && *hit<nearest && !rayBlocked(eye,direction,*hit,id)) {
                nearest=*hit;
                found=id;
            }
        }
    }
    return {found>=0?Action::Grab:Action::None,found};
}
static const wchar_t* actionLabel(Action action) {
    switch(action) {
    case Action::Grab: return L"집기";
    case Action::Place: return L"놓기";
    case Action::OpenWindow: return L"창문 열기";
    case Action::CloseWindow: return L"창문 닫기";
    case Action::MaterializeArchive: return L"상자 실물화";
    case Action::ReadAccessNotice: return L"창문에서 출입 번호 확인";
    case Action::EnterAccessDigit: return L"번호 누르기";
    case Action::MoveLamp: return L"스탠드를 먼저 옮기세요";
    case Action::NeedBoth: return L"두 상자가 창문에서 보여야 합니다";
    case Action::NeedPlacement: return L"분류대마다 상자를 하나씩 놓으세요";
    case Action::NeedSpace: return L"상자를 분류대 안쪽으로 옮기세요";
    default: return nullptr;
    }
}

const wchar_t* archiveHintLabel(Action status) const {
    if(!windowCentered() || status==Action::MaterializeArchive) return nullptr;
    return actionLabel(status);
}

std::optional<perspective::Pose> visibleCarryPose(glm::vec3 eye,glm::vec3 direction,
                                                const std::optional<Item>& target) const {
    const auto& item=items_[held_];
    const auto axes=perspective::viewAxes(direction);
    const auto rotation=axes*glm::transpose(grabAxes_);
    const auto half=item.dimensions*.5f;
    const auto worldHalf=perspective::rotatedHalfSize(rotation,half);
    const float forwardHalf=glm::dot(glm::abs(grabAxes_[2]),half);
    const auto solids=movementSolids(held_);
    if((held_==archiveA || held_==archiveB) && item.scale>1.001f) {
        // Reserve the center of the screen even if the box was picked up at an angle.
        constexpr float forwardDistance=1.95f;
        const float halfHeight=perspective::rotatedHalfSize(glm::transpose(grabAxes_),half).y;
        const auto offset=direction*forwardDistance+axes[0]*.65f-axes[1]*(halfHeight*item.scale+.30f);
        const float distance=glm::length(offset);
        const auto carryDirection=offset/distance;
        const float carryHalf=glm::dot(glm::abs(glm::transpose(rotation)*carryDirection),half);
        return perspective::heldView(eye,carryDirection,item.scale/distance,distance,worldHalf,carryHalf,solids);
    }
    if(held_!=tray) {
        constexpr float distance=1.17f;
        return perspective::heldView(eye,direction,item.scale/distance,distance,worldHalf,forwardHalf,solids);
    }
    const float limit=target?perspective::displayDepth({target->center,target->scale},eye,direction,heldRatio_):1.15f;
    return perspective::heldView(eye,direction,heldRatio_,limit,worldHalf,forwardHalf,solids);
}

void drawItem(const Item& item,int id,const glm::mat4& viewProjection) const {
    const auto size=item.dimensions*item.scale;
    if(id==tray || isDeskLamp(id)) {
        glm::mat4 model{1.f};
        const auto scale=id==tray?size:glm::vec3(item.scale);
        model[0][0]=scale.x;
        model[1][1]=scale.y;
        model[2][2]=scale.z;
        model[3]=glm::vec4(item.center,1.f);
        renderer_.begin(viewProjection);
        renderer_.drawMovableMesh(id==tray?0:fileVertexCount_,id==tray?fileVertexCount_:lampVertexCount_,
                                  model,glm::vec3(1.f));
        return;
    }
    renderer_.begin(viewProjection);
    renderer_.drawBox(item.center,size,{.73f,.59f,.40f});
    renderer_.drawBox(item.center+glm::vec3(0,size.y*.43f,0),
        size*glm::vec3(1.018f,.15f,1.018f),{.30f,.40f,.35f});
    // The same filing label remains visible as the camera moves around the box.
    for(float side:{-1.f,1.f})
        renderer_.drawBox(item.center+glm::vec3(side*size.x*.502f,size.y*.06f,0),
                          {.006f*item.scale,size.y*.27f,size.z*.48f},paper);
    const auto face=item.center+glm::vec3(0,size.y*.06f,size.z*.503f);
    renderer_.drawBox(face,{size.x*.51f,size.y*.27f,.008f},paper);
    renderer_.drawBox(face+glm::vec3(0,-size.y*.19f,.006f),{size.x*.30f,size.y*.09f,.016f},trim);
}

static constexpr float inspectionLampScale=.72f, inspectionNearLampDepth=inspectionLampScale/1.36f;

float observationNearDepth(const ArchiveInspection& archive) const {
    if(!inspectingWindow()) return 1.f;
    // Keep the same projection while committing the physical box with E.
    if(archive.id>=0 || (items_[archiveA].scale>1.f && sortingBayOf(items_[archiveA])==0) ||
       (items_[archiveB].scale>1.f && sortingBayOf(items_[archiveB])==0))
        return 1.f/materializedArchiveScale;
    return sortingBayOf(items_[lampA])==0 || sortingBayOf(items_[lampB])==0 ? inspectionNearLampDepth : 1.f;
}

std::array<float,2> observationBayDepths(const ArchiveInspection& archive) const {
    const float nearDepth=observationNearDepth(archive);
    if(nearDepth>=1.f) return {1.f,1.f};
    return {nearDepth*framingDepth/(sortingBays[0].placementV-viewV),
            framingDepth/(sortingBays[1].placementV-viewV)};
}

std::array<glm::vec3,2> observationSubjects(const ArchiveInspection& archive) const {
    const auto depths=observationBayDepths(archive);
    const float itemHeight=archive.id>=0?archiveSize.y:deskLampSize.y*inspectionLampScale;
    const auto lens=inspectionEye();
    const auto& left=sortingBays[0];
    const auto& right=sortingBays[1];
    const auto nearBase=glm::mix(lens,office::point(left.placementU,left.placementV,left.top),depths[0]);
    const auto farBase=glm::mix(lens,office::point(right.placementU,right.placementV,right.top),depths[1]);
    const glm::vec3 halfHeight(0,itemHeight*.5f,0);
    return {nearBase+halfHeight,farBase+halfHeight};
}

WindowView interiorObservationView() const {
    const auto across=glm::normalize(windowSubjects_[1]-windowSubjects_[0]);
    auto forward=glm::normalize(glm::vec3(across.z,0.f,-across.x));
    forward.y=-.12f;
    // Face across both objects, with their centers equally deep in the opening shot.
    forward=glm::normalize(forward-across*glm::dot(forward,across));
    const auto target=(windowSubjects_[0]+windowSubjects_[1])*.5f;
    return {target-forward*6.15f,forward};
}

void drawObservationCabinetBase(const SortingBay& bay,glm::vec3 lens,float depth) const {
    if(depth>=1.f) return;
    const auto original=office::point(bay.placementU,bay.placementV);
    const auto base=lens+(glm::vec3(original.x,0.f,original.z)-lens)*depth;
    const float width=(bay.right-bay.left)*depth;
    const float length=(bay.back-bay.front)*depth;
    renderer_.drawBox({base.x,base.y*.5f,base.z},{width,base.y,length},{.39f,.47f,.46f});
    for(float side:{-1.f,1.f}) {
        const float x=base.x+side*width*.25f;
        const float z=base.z+length*.5f;
        renderer_.drawBox({x,base.y*.5f,z+.006f},{width*.5f-.028f,base.y-.11f,.014f},{.48f,.54f,.51f});
        renderer_.drawBox({base.x+side*.050f,base.y*.55f,z+.025f},{.023f,.17f,.032f},trim);
    }
}

glm::mat4 observationBayProjection(const glm::mat4& projection,glm::vec3 foot) const {
    if(!windowRequested_ || !windowSideReveal_ || windowCameraTime_<windowCutTime ||
       windowCameraTime_>=windowCenterTime) return projection;
    const float travel=glm::smoothstep(sideRevealEnd,windowCenterTime,windowCameraTime_);
    const auto anchor=projection*glm::vec4(foot,1.f);
    const float startDepth=glm::dot(foot-windowInteriorView_.eye,windowInteriorView_.direction);
    const float endDepth=glm::dot(foot-inspectionEye(),inspectionDirection());
    const float scale=anchor.w*glm::mix(1.f/startDepth,1.f/endDepth,travel);
    const glm::vec2 screenAnchor=glm::vec2(anchor)/anchor.w;
    // Begin with matching local vanishing points. Restore the window perspective as
    // the camera moves, leaving the tabletop contact and depth buffer untouched.
    auto result=projection;
    for(int col=0;col<4;++col) {
        const auto axis=projection[col];
        const auto xy=scale*glm::vec2(axis)+(1.f-scale*travel)*axis.w*screenAnchor;
        result[col].x=xy.x;
        result[col].y=xy.y;
    }
    const auto translation=scale*(1.f-travel)*glm::vec2(anchor);
    result[3].x-=translation.x;
    result[3].y-=translation.y;
    return result;
}

void drawPuzzles(const glm::mat4& viewProjection,glm::vec3 eye,glm::vec3 direction,
                 const std::optional<Item>& placement,const ArchiveInspection& archive) const {
    const auto lens=inspectionEye();
    const auto depths=observationBayDepths(archive);
    std::array<glm::mat4,2> bayProjections;
    for(size_t i=0;i<depths.size();++i) {
        const float depth=depths[i];
        const auto& bay=sortingBays[i];
        const auto foot=glm::mix(lens,office::point(bay.placementU,bay.placementV,bay.top),depth);
        bayProjections[i]=observationBayProjection(viewProjection,foot);
        renderer_.begin(bayProjections[i]);
        drawObservationCabinetBase(bay,lens,depth);
        const auto& range=sortingCabinetMeshes_[i];
        glm::mat4 model(1.f);
        model[0][0]=model[1][1]=model[2][2]=depth;
        model[3]=glm::vec4((1.f-depth)*lens,1.f);
        renderer_.drawMovableMesh(range.first,range.count,model,glm::vec3(1.f));
    }
    for(int id=0;id<static_cast<int>(items_.size());++id) {
        if(id==held_) continue;
        auto shown=id==archive.id?archive.pose:items_[id];
        if(inspectingWindow()) {
            const int bay=sortingBayOf(shown);
            if(bay>=0) {
                const float depth=depths[bay];
                const glm::vec3 halfHeight(0,shown.dimensions.y*.5f,0);
                const auto foot=shown.center-halfHeight*shown.scale;
                if(isDeskLamp(id)) shown.scale=inspectionLampScale;
                else if(bay==0) shown.scale*=observationNearDepth(archive);
                shown.center=glm::mix(lens,foot,depth)+halfHeight*shown.scale;
                drawItem(shown,id,bayProjections[bay]);
                continue;
            }
        }
        drawItem(shown,id,viewProjection);
    }
    if(held_<0) return;
    if(placement) {
        const auto b=itemBounds(*placement);
        renderer_.begin(viewProjection);
        renderer_.drawBox({placement->center.x,b.min.y-.011f,placement->center.z},
                          {b.max.x-b.min.x,.021f,b.max.z-b.min.z},{.29f,.66f,.53f});
    }
    if(const auto pose=visibleCarryPose(eye,direction,placement)) {
        Item shown=items_[held_];
        shown.center=pose->center;
        shown.scale=pose->scale;
        const auto rotation=perspective::viewAxes(direction)*glm::transpose(grabAxes_);
        glm::mat4 model{rotation};
        model[3]=glm::vec4(shown.center-rotation*shown.center,1.f);
        drawItem(shown,held_,viewProjection*model);
    }
}
