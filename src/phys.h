#ifndef VOXEL_ENGINE_PHYS_H
#define VOXEL_ENGINE_PHYS_H

#include <glm/glm.hpp>

namespace phys {
    class AABB {
    public:
        AABB(glm::vec3 a, glm::vec3 b) {
            bounds = {
                {a.x, a.y, a.z},
                {b.x, a.y, a.z},
                {a.x, b.y, a.z},
                {a.x, a.y, b.z},
                {b.x, b.y, a.z},
                {a.x, b.y, b.z},
                {b.x, a.y, b.z},
                {b.x, b.y, b.z},
            };
        }

        glm::vec3 bounds[8];
    };
}

#endif