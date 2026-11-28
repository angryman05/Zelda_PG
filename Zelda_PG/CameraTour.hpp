//
//  CameraTour.hpp
//  Zelda_PG
//
//  A smooth path through a list of control points (Catmull-Rom spline), used for
//  the presentation tour: Navi flies along it and the camera follows her.
//
//  Catmull-Rom: between the control points P1 and P2 (with their neighbours P0, P3)
//    C(t) = 0.5 * ( 2*P1 + (P2 - P0)*t + (2*P0 - 5*P1 + 4*P2 - P3)*t^2
//                   + (3*P1 - P0 - 3*P2 + P3)*t^3 ),   t in [0, 1]
//  The curve passes through every control point and its tangent in P1 is
//  (P2 - P0) / 2, so neighbouring segments join without corners.
//
//  The parameter t does not move at constant speed (long segments would be faster),
//  so the curve is sampled once into a table of (distance from start, position);
//  PositionAt(distance) looks the distance up in this table (arc-length
//  parametrization) -> Navi flies at the same speed everywhere.
//

#ifndef CameraTour_hpp
#define CameraTour_hpp

#include <glm/glm.hpp>
#include <vector>

namespace gps {

    class CameraTour {

    public:
        void Init(const std::vector<glm::vec3>& controlPoints, int samplesPerSegment = 40);

        // position on the curve after travelling `distance` meters from the start
        glm::vec3 PositionAt(float distance) const;
        // total length of the curve, in meters
        float Length() const;
        // distance from the start at which the curve passes through control point i
        float DistanceAtPoint(int i) const;
        // points along the curve every `step` meters (used to keep the forest away from the path)
        std::vector<glm::vec3> Samples(float step) const;

    private:
        glm::vec3 CatmullRom(int segment, float t) const;

        std::vector<glm::vec3> points;
        int samplesPerSegment = 40;
        std::vector<glm::vec3> tablePos;     // sampled positions
        std::vector<float> tableDist;        // distance from the start of each sample
    };
}

#endif /* CameraTour_hpp */
