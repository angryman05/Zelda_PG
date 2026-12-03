//
//  CameraTour.hpp
//  Zelda_PG
//
//  The path of the presentation tour: a list of points joined by straight segments
//  (a polyline). Navi flies along it and the camera follows her.
//
//  To fly at the same speed everywhere, the path is measured once: for every point
//  we keep the distance travelled from the start until that point. PositionAt(d)
//  finds the segment that contains the distance d and interpolates linearly
//  (glm::mix) between its two ends. The corners of the polyline are not visible
//  because the camera follows Navi with a smoothing (see updateTour in main.cpp).
//

#ifndef CameraTour_hpp
#define CameraTour_hpp

#include <glm/glm.hpp>
#include <vector>

namespace gps {

    class CameraTour {

    public:
        void Init(const std::vector<glm::vec3>& points);

        // position on the path after travelling `distance` meters from the start
        glm::vec3 PositionAt(float distance) const;
        // total length of the path, in meters
        float Length() const;
        // points along the path every `step` meters (used to keep the forest away from the path)
        std::vector<glm::vec3> Samples(float step) const;

    private:
        std::vector<glm::vec3> points;
        std::vector<float> distances;    // distance from the start to every point
    };
}

#endif /* CameraTour_hpp */
