//
// Created by conte on 11/29/2026.
//

#ifndef VOXEL_ENGINE_PHYS_H
#define VOXEL_ENGINE_PHYS_H
#include "glm/glm.hpp"

class terrain;

namespace phys {
    struct Input {
        glm::vec2 move = {0,0};
        bool jump = false;
        bool sprint = false;
    };

    class player {
    public:
        static constexpr float W = 0.6f, H = 1.8f, EYE = 1.62f;

        glm::vec3 pos = {0,0,0};
        glm::vec3 vel = {0,0,0};
        glm::vec3 prevPos = {0,0,0};

        float walkDist = 0.0f;
        float prevWalkDist = 0.0f;
        float bob = 0.0f;
        float prevBob = 0.0f;

        bool onGround = false;

        glm::vec3 eye() const {
            return pos + glm::vec3(0,EYE,0);
        }

        void update(terrain &t, const Input &in, float yawDeg, float dt);
    private:
        void moveAxis(terrain &t, int axis, float delta);
    };
};


#endif //VOXEL_ENGINE_PHYS_H