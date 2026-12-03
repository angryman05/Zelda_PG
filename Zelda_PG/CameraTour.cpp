#include "CameraTour.hpp"

namespace gps {

    void CameraTour::Init(const std::vector<glm::vec3>& points) {
        this->points = points;
        distances.clear();

        // distance to point i = distance to point i-1 + length of the segment between them
        float dist = 0.0f;
        for (size_t i = 0; i < points.size(); i++) {
            if (i > 0)
                dist += glm::length(points[i] - points[i - 1]);
            distances.push_back(dist);
        }
    }

    glm::vec3 CameraTour::PositionAt(float distance) const {
        if (distance <= 0.0f)
            return points.front();
        if (distance >= Length())
            return points.back();

        // the segment [i-1, i] that contains the distance, then linear interpolation:
        // u = 0 at its start, u = 1 at its end
        size_t i = 1;
        while (distances[i] < distance)
            i++;
        float u = (distance - distances[i - 1]) / (distances[i] - distances[i - 1]);
        return glm::mix(points[i - 1], points[i], u);
    }

    float CameraTour::Length() const {
        return distances.empty() ? 0.0f : distances.back();
    }

    std::vector<glm::vec3> CameraTour::Samples(float step) const {
        std::vector<glm::vec3> result;
        for (float d = 0.0f; d < Length(); d += step)
            result.push_back(PositionAt(d));
        result.push_back(points.back());
        return result;
    }
}
