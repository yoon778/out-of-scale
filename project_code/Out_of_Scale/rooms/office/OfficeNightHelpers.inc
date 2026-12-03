    static bool overlapXZ(const glm::vec3& eye, const Bounds& b) {
        return eye.x + radius > b.min.x + .0001f && eye.x - radius < b.max.x - .0001f &&
               eye.z + radius > b.min.z + .0001f && eye.z - radius < b.max.z - .0001f;
    }
    static bool overlap(const glm::vec3& eye, const Bounds& b) {
        return overlapXZ(eye, b) && eye.y + headClearance > b.min.y + .001f &&
               eye.y - eyeHeight < b.max.y - .001f;
    }
