//
//  Collision.hpp
//  Zelda_PG
//
//  Collisions of the camera with the scene, using AABBs (axis-aligned bounding boxes):
//  every obstacle is a box given by its two corners (min, max), with the edges parallel
//  to the X, Y, Z axes. Testing if a point is inside such a box is just 6 comparisons.
//
//  The camera is a vertical "body": its eye and a point 1.2 m lower (the knees) are
//  tested, each with a radius of 0.3 m (the boxes are enlarged by the radius). When a
//  move would enter a box, the move is tried again on every axis separately, so the
//  camera slides along the wall instead of stopping dead.
//

#ifndef Collision_hpp
#define Collision_hpp

#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace gps {

    struct AABB {
        glm::vec3 min;
        glm::vec3 max;
    };

    class Collision {

    public:
        // the boxes of the village, written by scripts/generate_kakariko.py
        // (one box per line: name minX minY minZ maxX maxY maxZ); returns how many were read
        int LoadFromFile(const std::string& path);
        void AddStatic(const AABB& box);
        // boxes of the objects that can move (recomputed every frame by main.cpp)
        void SetDynamic(const std::vector<AABB>& boxes);

        // the box of a model in the world: the 8 corners of its box in object space go
        // through the model matrix and a new axis-aligned box is built around them
        static AABB Transform(glm::vec3 localMin, glm::vec3 localMax, const glm::mat4& model);

        // true if the camera (eye at `eye`) touches a box
        bool Collides(glm::vec3 eye) const;
        // where the camera may go when it wants to move from `from` to `to`
        glm::vec3 Resolve(glm::vec3 from, glm::vec3 to) const;

        const std::vector<AABB>& StaticBoxes() const { return staticBoxes; }
        const std::vector<AABB>& DynamicBoxes() const { return dynamicBoxes; }

    private:
        bool PointInBoxes(glm::vec3 p, const std::vector<AABB>& boxes) const;

        std::vector<AABB> staticBoxes;
        std::vector<AABB> dynamicBoxes;

        const float RADIUS = 0.3f;        // the "thickness" of the camera
        const float BODY_HEIGHT = 1.2f;   // from the eye down to the knees
        const float MIN_EYE_HEIGHT = 0.5f; // the camera never goes under the ground
    };
}

#endif /* Collision_hpp */
