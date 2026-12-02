#pragma once

#include <utility>

#include <glm/glm.hpp>

class BoundingRegion
{
public:
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};

    BoundingRegion() = default;

    BoundingRegion(glm::vec3 min, glm::vec3 max)
        : min(min), max(max)
    {
    }

    glm::vec3 calculateCenter() const
    {
        return (min + max) * 0.5f;
    }

    glm::vec3 calculateDimensions() const
    {
        return max - min;
    }

    bool intersectsWith(const BoundingRegion &other) const
    {
        const glm::vec3 halfSize =
            calculateDimensions() * 0.5f;

        const glm::vec3 otherHalfSize =
            other.calculateDimensions() * 0.5f;

        const glm::vec3 distance = glm::abs(
            calculateCenter() - other.calculateCenter());

        for (int axis = 0; axis < 3; ++axis)
        {
            if (distance[axis] > halfSize[axis] + otherHalfSize[axis])
                return false;
        }

        return true;
    }

    // Ray vs box (slab test). `direction` need not be normalized; `t` is the distance along it to the
    // first hit (0 if the origin is inside). Returns false if the ray misses or the box is behind it.
    bool intersectRay(const glm::vec3 &origin, const glm::vec3 &direction, float &t) const
    {
        float tNear = 0.0f;
        float tFar = 1e30f;

        for (int axis = 0; axis < 3; ++axis)
        {
            if (direction[axis] == 0.0f)
            {
                if (origin[axis] < min[axis] || origin[axis] > max[axis])
                    return false;
                continue;
            }

            float t0 = (min[axis] - origin[axis]) / direction[axis];
            float t1 = (max[axis] - origin[axis]) / direction[axis];
            if (t0 > t1)
                std::swap(t0, t1);

            tNear = glm::max(tNear, t0);
            tFar = glm::min(tFar, t1);
            if (tNear > tFar)
                return false;
        }

        t = tNear;
        return true;
    }
};