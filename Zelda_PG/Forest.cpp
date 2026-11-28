#include "Forest.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <random>
#include <cmath>

namespace gps {

    // the village clearing (models/kakariko/kakariko_info.json -> forest_clearing):
    // no forest trees closer than this to its center
    static const glm::vec2 CLEARING_CENTER(0.0f, -6.0f);
    static const float CLEARING_RADIUS = 57.0f;
    // the mountains start at 66 m from the origin (scripts/gen_mountains.py); until ~74 m
    // the slope is still almost flat (< 1 m), so the trees can stand on y = 0
    static const float FOREST_OUTER_RADIUS = 74.0f;
    static const float CELL = 4.0f;          // one tree per 4 x 4 m cell

    // trees inside the village (x, z), picked at free spots: at least 3 m (one crown)
    // from every house / collider of kakariko_info.json, off the roads, outside the
    // square around the fountain and at least 7 m from each other
    static const glm::vec2 VILLAGE_TREES[] = {
        { 12.3f, 35.0f }, { 40.1f, -6.5f }, { -48.7f, 0.3f }, { 29.7f, -4.8f },
        { -29.1f, 0.2f }, { -35.4f, -9.7f }, { 47.5f, -12.5f }, { -13.4f, 24.2f },
        { -49.1f, -10.9f }, { -40.9f, 8.5f }, { 27.5f, 31.8f }, { -13.7f, 32.5f },
        { 19.1f, 33.5f }, { -28.1f, 31.3f },
    };

    // small trees on the terrace (3 m high), picked at free spots: away from the paths,
    // the windmill, the houses, the lanterns, Sanae and Utsuho, the fantasy tree, the big
    // tree, the terrace edges and Navi's route in the presentation tour
    static const glm::vec2 TERRACE_TREES[] = {
        { -23.9f, -20.9f }, { -32.6f, -29.3f }, { 26.3f, -39.1f }, { 14.9f, -37.4f },
        { -17.3f, -38.4f }, { -26.3f, -34.2f }, { -5.2f, -39.0f }, { 6.4f, -38.2f },
        { -27.5f, -28.5f }, { -31.8f, -39.0f }, { -15.3f, -17.9f }, { 32.9f, -38.2f },
    };
    static const float TERRACE_HEIGHT = 3.0f;

    // the big tree stands on the terrace (3 m high), west-behind the fantasy tree, 12 m
    // from it, so the two big crowns do not touch:
    // type 3 (the broad tree_d), 1.9 times bigger than normal (~13 m)
    static const glm::vec3 BIG_TREE_POSITION(-9.0f, 3.0f, -35.0f);
    static const int BIG_TREE_TYPE = 3;
    static const float BIG_TREE_SCALE = 1.9f;

    // model matrix of one tree: scale, turn around Y, then place
    static glm::mat4 treeMatrix(glm::vec3 position, float yaw, float scale) {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
        m = glm::rotate(m, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
        // uniform scale only: the vertex shader uses mat3(view * model) for the normals
        return glm::scale(m, glm::vec3(scale));
    }

    // true if (x, z) is closer than radius to one of the points (only X and Z count)
    static bool nearPath(float x, float z, const std::vector<glm::vec3>& path, float radius) {
        for (const glm::vec3& p : path) {
            float dx = p.x - x, dz = p.z - z;
            if (dx * dx + dz * dz < radius * radius)
                return true;
        }
        return false;
    }

    void Forest::Generate(unsigned int seed, int treeTypes,
                          const std::vector<glm::vec3>& keepClear, float clearRadius) {
        matrices.assign(treeTypes, std::vector<glm::mat4>());

        std::mt19937 rng(seed);
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        std::uniform_int_distribution<int> anyType(0, treeTypes - 1);
        const float TWO_PI = 6.2831853f;

        // ---- forest ring: jittered grid
        for (float cx = -FOREST_OUTER_RADIUS; cx < FOREST_OUTER_RADIUS; cx += CELL) {
            for (float cz = -FOREST_OUTER_RADIUS; cz < FOREST_OUTER_RADIUS; cz += CELL) {
                // random point inside the cell (a margin keeps neighbours apart)
                float x = cx + CELL * (0.15f + 0.7f * unit(rng));
                float z = cz + CELL * (0.15f + 0.7f * unit(rng));
                float yaw = TWO_PI * unit(rng);
                int type = anyType(rng);
                float scale = 0.8f + 0.6f * unit(rng);     // 5.6 - 9.8 m tall

                if (glm::length(glm::vec2(x, z) - CLEARING_CENTER) < CLEARING_RADIUS)
                    continue;                                   // inside the clearing
                if (glm::length(glm::vec2(x, z)) > FOREST_OUTER_RADIUS)
                    continue;                                   // already on the mountain
                if (std::fabs(x) < 5.0f && z > 36.0f)
                    continue;                                   // the road out of the gate
                if (nearPath(x, z, keepClear, clearRadius))
                    continue;                                   // Navi's corridor

                // slightly sunk, so the trunk never floats above a small bump
                matrices[type].push_back(treeMatrix(glm::vec3(x, -0.1f, z), yaw, scale));
            }
        }

        // ---- trees inside the village, a bit smaller than in the forest
        for (const glm::vec2& p : VILLAGE_TREES) {
            float yaw = TWO_PI * unit(rng);
            float scale = 0.8f + 0.25f * unit(rng);
            matrices[anyType(rng)].push_back(treeMatrix(glm::vec3(p.x, 0.0f, p.y), yaw, scale));
        }

        // ---- small trees on the terrace (3.5 - 4.5 m)
        for (const glm::vec2& p : TERRACE_TREES) {
            float yaw = TWO_PI * unit(rng);
            float scale = 0.5f + 0.15f * unit(rng);
            matrices[anyType(rng)].push_back(treeMatrix(glm::vec3(p.x, TERRACE_HEIGHT, p.y), yaw, scale));
        }

        // ---- the big tree
        matrices[BIG_TREE_TYPE].push_back(treeMatrix(BIG_TREE_POSITION, 0.4f, BIG_TREE_SCALE));
    }

    int Forest::Count() const {
        int n = 0;
        for (const auto& m : matrices)
            n += (int)m.size();
        return n;
    }
}
