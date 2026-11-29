#include "Collision.hpp"

#include <fstream>
#include <cfloat>

namespace gps {

    int Collision::LoadFromFile(const std::string& path) {
        std::ifstream in(path);
        std::string name;
        AABB box;
        int count = 0;
        while (in >> name >> box.min.x >> box.min.y >> box.min.z >> box.max.x >> box.max.y >> box.max.z) {
            staticBoxes.push_back(box);
            count++;
        }
        return count;
    }

    void Collision::AddStatic(const AABB& box) {
        staticBoxes.push_back(box);
    }

    void Collision::SetDynamic(const std::vector<AABB>& boxes) {
        dynamicBoxes = boxes;
    }

    AABB Collision::Transform(glm::vec3 localMin, glm::vec3 localMax, const glm::mat4& model) {
        AABB box = { glm::vec3(FLT_MAX), glm::vec3(-FLT_MAX) };
        for (int i = 0; i < 8; i++) {
            // corner i: bit 0 chooses x, bit 1 chooses y, bit 2 chooses z
            glm::vec3 corner((i & 1) ? localMax.x : localMin.x,
                             (i & 2) ? localMax.y : localMin.y,
                             (i & 4) ? localMax.z : localMin.z);
            glm::vec3 world = glm::vec3(model * glm::vec4(corner, 1.0f));
            box.min = glm::min(box.min, world);
            box.max = glm::max(box.max, world);
        }
        return box;
    }

    bool Collision::PointInBoxes(glm::vec3 p, const std::vector<AABB>& boxes) const {
        for (const AABB& b : boxes) {
            // the box enlarged by the radius: a point closer than RADIUS to the box is inside
            if (p.x > b.min.x - RADIUS && p.x < b.max.x + RADIUS &&
                p.y > b.min.y - RADIUS && p.y < b.max.y + RADIUS &&
                p.z > b.min.z - RADIUS && p.z < b.max.z + RADIUS)
                return true;
        }
        return false;
    }

    bool Collision::Collides(glm::vec3 eye) const {
        // the body: the eye and the knees (never under the ground)
        glm::vec3 knees = eye - glm::vec3(0.0f, BODY_HEIGHT, 0.0f);
        knees.y = glm::max(knees.y, 0.1f);
        return PointInBoxes(eye, staticBoxes) || PointInBoxes(eye, dynamicBoxes) ||
               PointInBoxes(knees, staticBoxes) || PointInBoxes(knees, dynamicBoxes);
    }

    glm::vec3 Collision::Resolve(glm::vec3 from, glm::vec3 to) const {
        to.y = glm::max(to.y, MIN_EYE_HEIGHT);

        // already inside a box (e.g. an object was moved onto the camera): let it move,
        // otherwise it would be stuck forever
        if (Collides(from))
            return to;
        if (!Collides(to))
            return to;

        // sliding: keep the parts of the move that are possible, one axis at a time.
        // Against a wall along X only the X part is blocked, Y and Z still work
        glm::vec3 p = from;
        for (int axis = 0; axis < 3; axis++) {
            glm::vec3 candidate = p;
            candidate[axis] = to[axis];
            if (!Collides(candidate))
                p = candidate;
        }
        return p;
    }
}
