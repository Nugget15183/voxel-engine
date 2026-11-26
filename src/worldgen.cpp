#include "worldgen.h"

#include <random>

#include "terrain.h"
#include "glm/glm.hpp"
#include "FastNoise.h"

void terrain::carveCaves(Chunk& c, uint32_t worldSeed) {
    constexpr float PI = 3.14159265359f;
    constexpr int R = 8;

    struct Job {
        glm::vec3 pos;

        float thickness;
        float yaw;
        float pitch;
        float yscale;

        int step;
        int len;

        bool room;
    };

    const int x0 = c.coord.x * CX;
    const int z0 = c.coord.y * CZ;

    std::vector<Job> jobs;

    for (int cx=c.coord.x - R; cx<=c.coord.x + R; cx++) {
        for (int cz=c.coord.y - R; cz<=c.coord.y + R; cz++) {
            std::mt19937 gen(worldSeed ^ (cx * 341873128u) ^ (cz * 132897987u));

            auto f  = [&]() {
                return std::uniform_real_distribution<float>(0.0f, 1.0f)(gen);
            };

            auto ri = [&](int n) {
                return n <= 0 ? 0 : (int)(f() * n);
            };

            int n = ri(ri(ri(40) + 1) + 1);
            if (ri(15) != 0) n = 0;

            for (int k = 0; k < n; k++) {
                float px = cx * CX + ri(CX);
                float py = ri(ri(120) + 8);
                float pz = cz * CZ + ri(CZ);

                glm::vec3 start(px, py, pz);

                jobs.clear();
                int tunnels = 1;

                if (ri(4) == 0) {
                    float thick = 1.f + f() * 6.f;
                    float yaw   = f() * 2 * PI;
                    int len   = 112 - ri(28);
                    jobs.push_back({start, thick, yaw, 0.f, 0.5f, 0, len, true});
                    tunnels += ri(4);
                }

                for (int t = 0; t < tunnels; t++) {
                    float yaw   = f() * 2 * PI;
                    float pitch = (f() - 0.5f) * 2.f / 8.f;
                    float thick = f() * 2.f + f();
                    if (ri(10) == 0) thick *= f() * f() * 3.f + 1.f;
                    int len = 112 - ri(28);
                    jobs.push_back({start, thick, yaw, pitch, 1.f, 0, len, false});
                }

                while (!jobs.empty()) {
                    Job j = jobs.back();
                    jobs.pop_back();

                    float yawVel = 0.f, pitchVel = 0.f;
                    const bool steep = ri(6) == 0;

                    int step = j.room ? j.len / 2 : j.step;
                    const int branchAt = ri(j.len / 2) + j.len / 4;

                    for (; step < j.len; step++) {
                        float hr = 1.5f + sinf(PI * step / j.len) * j.thickness;
                        float vr = hr * j.yscale;
                        float cp = cosf(j.pitch);

                        j.pos += glm::vec3(cosf(j.yaw) * cp, sinf(j.pitch), sinf(j.yaw) * cp);

                        j.pitch *= steep ? 0.92f : 0.7f;
                        j.pitch += pitchVel * 0.1f;
                        j.yaw   += yawVel * 0.1f;
                        pitchVel *= 0.9f;
                        yawVel   *= 0.75f;
                        pitchVel += (f() - f()) * f() * 2.f;
                        yawVel   += (f() - f()) * f() * 4.f;

                        if (!j.room && step == branchAt && j.thickness > 1.f) {
                            float t1 = f() * 0.5f + 0.5f;
                            float t2 = f() * 0.5f + 0.5f;

                            jobs.push_back({j.pos, t1, j.yaw - PI / 2, j.pitch / 3, 1.f, step, j.len, false});
                            jobs.push_back({j.pos, t2, j.yaw + PI / 2, j.pitch / 3, 1.f, step, j.len, false});

                            break;
                        }

                        if (!j.room && ri(4) == 0) continue;
                        if (j.pos.x + hr < x0 || j.pos.x - hr > x0 + CX || j.pos.z + hr < z0 || j.pos.z - hr > z0 + CZ) continue;

                        int xa = std::max((int)floorf(j.pos.x - hr), x0), xb = std::min((int)floorf(j.pos.x + hr), x0 + CX - 1);
                        int za = std::max((int)floorf(j.pos.z - hr), z0), zb = std::min((int)floorf(j.pos.z + hr), z0 + CZ - 1);
                        int ya = std::max((int)floorf(j.pos.y - vr), 1),  yb = std::min((int)floorf(j.pos.y + vr), CY - 1);

                        for (int x = xa; x <= xb; x++) {
                            float dx = (x + 0.5f - j.pos.x) / hr;

                            for (int z = za; z <= zb; z++) {
                                float dz = (z + 0.5f - j.pos.z) / hr;

                                if (dx * dx + dz * dz >= 1.f) continue;

                                for (int y = yb; y >= ya; y--) {
                                    float dy = (y + 0.5f - j.pos.y) / vr;

                                    if (dy <= -0.7f) break;

                                    if (dx * dx + dy * dy + dz * dz < 1.f) {
                                        int idx = (x - x0) + (z - z0) * CX + y * CX * CZ;
                                        if (c.blocks[idx] != BEDROCK && c.blocks[idx] != WATER) c.blocks[idx] = AIR;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

static float fbm2D(float wx, float wz, const TerrainParams& p, FastNoise* noise) {
    float sum = 0.0f;
    float amp = 1.0f;
    float freq = p.frequency;
    float norm = 0.0f;

    for (int i = 0; i < p.octaves; i++) {
        float off = 57.31f * (float)i;

        sum += amp * noise->GetPerlin(wx*freq+off, wz*freq+off);
        norm += amp;
        amp *= p.gain;
        freq *= p.lacunarity;
    }

    return sum / norm;
}

int heightAt(int wx, int wz, const TerrainParams& p, FastNoise* noise) {
    float n = fbm2D((float)wx, (float)wz, p, noise);
    int h = (int)floorf(p.baseHeight + n * p.amplitude);
    return glm::clamp(h, 1, CY - 2);
}

BlockType blockFor(glm::ivec3 pos, int surfaceH, const TerrainParams& p) {
    if (pos.y == 0) return BEDROCK;
    if (pos.y > surfaceH) return (pos.y <= p.seaLevel) ? WATER : AIR;
    if (pos.y == surfaceH) return (surfaceH <= p.seaLevel + 2) ? SAND : GRASS;
    if (pos.y >= surfaceH - p.dirtDepth) return DIRT;
    return STONE;
}

void terrain::generateChunk(Chunk& c, FastNoise* n) const {
    glm::ivec2 pos = c.coord;

    for (int x = 0; x < CX; x++){
        for (int z = 0; z < CZ; z++) {
            int wx = x + pos.x * CX;
            int wz = z + pos.y * CZ;

            int h = heightAt(wx, wz, params, n);

            for (int y = 0; y < CY; y++) {
                c.blocks[x + z * CX + y * CX * CZ] = (uint8_t)blockFor({wx, y, wz}, h, params);
            }
        }
    }
}