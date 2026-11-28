#include "CameraTour.hpp"

#include <algorithm>

namespace gps {

    void CameraTour::Init(const std::vector<glm::vec3>& controlPoints, int samplesPerSegment) {
        points = controlPoints;
        this->samplesPerSegment = samplesPerSegment;
        tablePos.clear();
        tableDist.clear();

        // sample every segment and accumulate the length of the small straight pieces
        int segments = (int)points.size() - 1;
        float dist = 0.0f;
        for (int s = 0; s < segments; s++) {
            for (int k = 0; k < samplesPerSegment; k++) {
                glm::vec3 p = CatmullRom(s, (float)k / samplesPerSegment);
                if (!tablePos.empty())
                    dist += glm::length(p - tablePos.back());
                tablePos.push_back(p);
                tableDist.push_back(dist);
            }
        }
        glm::vec3 last = points.back();
        dist += glm::length(last - tablePos.back());
        tablePos.push_back(last);
        tableDist.push_back(dist);
    }

    glm::vec3 CameraTour::CatmullRom(int segment, float t) const {
        // the first and the last point have no outer neighbour: use the point itself
        int n = (int)points.size();
        glm::vec3 p0 = points[std::max(segment - 1, 0)];
        glm::vec3 p1 = points[segment];
        glm::vec3 p2 = points[std::min(segment + 1, n - 1)];
        glm::vec3 p3 = points[std::min(segment + 2, n - 1)];

        float t2 = t * t, t3 = t2 * t;
        return 0.5f * (2.0f * p1
            + (p2 - p0) * t
            + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2
            + (3.0f * p1 - p0 - 3.0f * p2 + p3) * t3);
    }

    glm::vec3 CameraTour::PositionAt(float distance) const {
        if (distance <= 0.0f)
            return tablePos.front();
        if (distance >= tableDist.back())
            return tablePos.back();

        // first sample whose distance is >= the asked distance (binary search),
        // then linear interpolation between it and the previous sample
        size_t i = std::lower_bound(tableDist.begin(), tableDist.end(), distance) - tableDist.begin();
        float d0 = tableDist[i - 1], d1 = tableDist[i];
        float u = (d1 > d0) ? (distance - d0) / (d1 - d0) : 0.0f;
        return glm::mix(tablePos[i - 1], tablePos[i], u);
    }

    float CameraTour::Length() const {
        return tableDist.empty() ? 0.0f : tableDist.back();
    }

    float CameraTour::DistanceAtPoint(int i) const {
        // control point i is the first sample of segment i
        size_t idx = std::min((size_t)i * samplesPerSegment, tableDist.size() - 1);
        return tableDist[idx];
    }

    std::vector<glm::vec3> CameraTour::Samples(float step) const {
        std::vector<glm::vec3> result;
        for (float d = 0.0f; d < Length(); d += step)
            result.push_back(PositionAt(d));
        result.push_back(tablePos.back());
        return result;
    }
}
