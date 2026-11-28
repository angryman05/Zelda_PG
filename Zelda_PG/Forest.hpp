//
//  Forest.hpp
//  Zelda_PG
//
//  Procedural placement of the trees (low-poly trees from Sketchfab, exported one
//  tree per model by scripts/export_model.py):
//   - the forest ring: between the village clearing and the foot of the mountains,
//     placed on a jittered grid (one tree per grid cell, at a random point inside
//     the cell) -> trees never overlap, but the forest does not look like a grid;
//     every tree gets a random type, size and rotation
//   - a few trees inside the village, at free spots (checked against the houses,
//     roads and lanterns, see the comment in Forest.cpp)
//   - small trees on the terrace and the big tree (a bigger copy of one of the types)
//  The result is one list of model matrices per tree type; main.cpp sends them to the
//  GPU once and draws every tree type with a single instanced draw call.
//

#ifndef Forest_hpp
#define Forest_hpp

#include <glm/glm.hpp>
#include <vector>

namespace gps {

    class Forest {

    public:
        // the same seed always gives the same forest. No tree is placed closer than
        // clearRadius (horizontally) to the points of keepClear: a corridor through the
        // forest for Navi's flight in the presentation tour
        void Generate(unsigned int seed, int treeTypes,
                      const std::vector<glm::vec3>& keepClear, float clearRadius);

        // matrices[t] = the model matrices of all the trees of type t
        std::vector<std::vector<glm::mat4>> matrices;
        int Count() const;
    };
}

#endif /* Forest_hpp */
