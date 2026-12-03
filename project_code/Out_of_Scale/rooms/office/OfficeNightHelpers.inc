    void drawInteractionPrompt(const wchar_t* label,int width,int height,bool actionable,float fromBottom=0.f) const {
        auto& hud=hudRenderer_;
        const float scale=std::min(width/1280.f,height/800.f);
        const glm::vec3 background{.12f,.22f,.18f};
        hud.overlay(width,height);
        const float inset=actionable?32.f:12.f;
        const float panelWidth=(inset+12.f)*scale+hud.textWidth(label,23*scale);
        const float x=(width-panelWidth)*.5f;
        const float y=fromBottom>0.f?height-fromBottom*scale:height*.5f+11*scale;
        hud.panel(x,y,panelWidth,29*scale,background);
        if(actionable) {
            hud.panel(x+3*scale,y+3*scale,23*scale,23*scale,{.89f,.89f,.80f});
            hud.text(L"E",x+7*scale,y+4*scale,21*scale,background);
        }
        hud.text(label,x+inset*scale,y+3*scale,23*scale);
        glEnable(GL_DEPTH_TEST);
    }

    static bool overlapXZ(const glm::vec3& eye, const Bounds& b) {
        return eye.x + radius > b.min.x + .0001f && eye.x - radius < b.max.x - .0001f &&
               eye.z + radius > b.min.z + .0001f && eye.z - radius < b.max.z - .0001f;
    }
    static bool overlap(const glm::vec3& eye, const Bounds& b) {
        return overlapXZ(eye, b) && eye.y + headClearance > b.min.y + .001f &&
               eye.y - eyeHeight < b.max.y - .001f;
    }
