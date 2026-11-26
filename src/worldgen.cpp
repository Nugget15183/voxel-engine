#include "worldgen.h"

#include <random>

#include "terrain.h"
#include "glm/glm.hpp"
#include "FastNoise.h"

void terrain::carveCaves(Chunk& c, uint32_t worldSeed) {
    const int R = 6;
    for (int cx = c.coord.x - R; cx <= c.coord.x + R; cx++) {
        for (int cz = c.coord.y - R; cz <= c.coord.y + R; cz++) {
            std::mt19937 rng(worldSeed ^ (cx * 341873128u) ^ (cz * 132897987u));
            uniform_real_distribution<float> u(0.f, 1.f);

            if (u(rng) > 0.25f) continue;

            glm::vec3 pos(cx*CX + u(rng)*CX, 20 + u(rng)*40, cz*CZ + u(rng)*CZ);

            float yaw = u(rng) * 6.2831f, pitch = 0.f;
            float baseR = 1.5f + u(rng) * 2.f;
            int len = 80 + (int)(u(rng) * 60);

            for (int i = 0; i < len; i++) {
                yaw += (u(rng) - 0.5f) * 0.4f;
                pitch = pitch * 0.9f + (u(rng) - 0.5f) * 0.3f;
                pos += glm::vec3(cosf(yaw)*cosf(pitch), sinf(pitch), sinf(yaw)*cosf(pitch));

                float r = baseR * sinf(3.14159f * i / len) + 0.5f;

                if (pos.x + r < c.coord.x*CX || pos.x - r > (c.coord.x+1)*CX || pos.z + r < c.coord.y*CZ || pos.z - r > (c.coord.y+1)*CZ) continue;

                for (int x = (int)(pos.x - r); x <= (int)(pos.x + r); x++) {
                    for (int y = (int)(pos.y - r); y <= (int)(pos.y + r); y++) {
                        for (int z = (int)(pos.z - r); z <= (int)(pos.z + r); z++) {
                            int lx = x - c.coord.x*CX, lz = z - c.coord.y*CZ;

                            if (lx < 0 || lx >= CX || lz < 0 || lz >= CZ || y < 1 || y >= CY) continue;

                            glm::vec3 d = glm::vec3(x, y, z) + 0.5f - pos;

                            if (glm::dot(d, d) < r*r && c.blocks[lx + lz*CX + y*CX*CZ] != BEDROCK) {
                                c.blocks[lx + lz*CX + y*CX*CZ] = AIR;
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