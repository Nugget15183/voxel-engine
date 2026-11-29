#include "phys.h"

#include "terrain.h"

using namespace phys;

static const glm::vec3 LO = {-player::W / 2, 0.f, -player::W / 2};
static const glm::vec3 HI = {player::W / 2, player::H, player::W / 2};

static float approach(float cur, float target, float maxDelta) {
    if (cur<target) {
        return std::min(cur + maxDelta, target);
    }

    return std::max(cur - maxDelta, target);
}

void player::moveAxis(terrain &t, int a, float d) {
    if (d==0.0f) return;

    int steps = std::max(1, (int)std::ceil(std::abs(d) / 0.5f));
    float sd = d / steps;

    const float EPS = 1e-3f;

    for (int s=0; s < steps; s++) {
        pos[a] += sd;

        glm::vec3 mn = pos + LO;
        glm::vec3 mx = pos + HI;

        glm::ivec3 b0 = glm::ivec3(glm::floor(mn));
        glm::ivec3 b1 = glm::ivec3(glm::floor(mx - glm::vec3(EPS)));

        if (sd > 0) {
            b0[a] = b1[a];
        } else {
            b1[a] = b0[a];
        }

        bool hit = false;
        for (int x = b0.x; x <= b1.x; x++) {
            for (int y = b0.y; y <= b1.y; y++) {
                for (int z = b0.z; z <= b1.z; z++) {
                    if (!t.collidable(x,y,z)) continue;

                    int c[3] = {x,y,z};

                    if (sd>0) {
                        pos[a] = std::min(pos[a], c[a] - HI[a] - EPS);
                    } else {
                        pos[a] = std::max(pos[a], c[a] + 1 - LO[a] + EPS);
                    }

                    hit = true;
                }
            }
        }

        if (hit) {
            vel[a]=0;
            if (a==1 && sd < 0) onGround=true;
            break;
        }
    }
}

void player::update(terrain &t, const Input &in, float yawDeg, float dt) {
    prevPos = pos;
    prevWalkDist = walkDist;
    prevBob = bob;

    float yaw = glm::radians(yawDeg);
    glm::vec3 fwd(std::cos(yaw), 0, std::sin(yaw));
    glm::vec3 right(-std::sin(yaw), 0, std::cos(yaw));

    glm::vec3 wish = fwd * in.move.y + right * in.move.x;
    if (glm::dot(wish, wish) > 0) {
        wish = glm::normalize(wish);
    }

    float speed = in.sprint ? 5.612f : 4.317f;
    glm::vec2 target = glm::vec2(wish.x, wish.z) * speed;

    bool hasInput = glm::dot(in.move, in.move) > 0;
    if (onGround) {
        float a = 60.0f * dt;
        vel.x = approach(vel.x, target.x, a);
        vel.z = approach(vel.z, target.y, a);
    } else if (hasInput) {
        float a = 15.0f * dt;
        vel.x = approach(vel.x, target.x, a);
        vel.z = approach(vel.z, target.y, a);
    }

    if (in.jump && onGround) vel.y = 9.0f;

    vel.y = std::max(vel.y - 32.0f * dt, -78.0f);

    onGround = false;
    moveAxis(t, 1, vel.y * dt);
    moveAxis(t, 0, vel.x * dt);
    moveAxis(t, 2, vel.z * dt);

    float dx = pos.x - prevPos.x, dz = pos.z - prevPos.z;
    float hd = std::sqrt(dx * dx + dz * dz);

    if (onGround) walkDist += hd * 0.6f;

    float tar = (onGround && hd > 1e-4f) ? 1.0f : 0.0f;
    bob += (tar - bob) * (1.0f - std::exp(-12.0f * dt));
}