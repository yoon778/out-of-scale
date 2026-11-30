#include "../OfficeStairDecor.h"
#include <iostream>
int main() {
    int checks=0,failures=0;
    for(int flight=0;flight<3;++flight) for(const auto& p:officeStairDecor::parts(flight)) {
        const auto low=p.center-p.size*.5f,high=p.center+p.size*.5f;
        // Wall decorations are flush; overhead pieces clear even the existing
        // jump ceiling. Check both ends so a sloping flight cannot hide overlap.
        const bool wall=high.x<=-2.39f;
        bool ceiling=true;
        const auto rotation=glm::rotate(glm::mat4(1),p.rotationX,glm::vec3(1,0,0));
        for(float x:{-.5f,.5f}) for(float y:{-.5f,.5f}) for(float z:{-.5f,.5f}) {
            const auto corner=p.center+glm::vec3(rotation*glm::vec4(p.size*glm::vec3(x,y,z),0));
            ceiling=ceiling && corner.y-officeStairDecor::floor(-corner.z)>=3.28f;
        }
        ++checks;
        if(!wall && !ceiling) { ++failures;std::cerr<<"Decoration enters walking space on flight "<<flight<<'\n'; }
    }
    std::cout<<checks<<" clearance checks, "<<failures<<" failures\n";
    return failures?1:0;
}
