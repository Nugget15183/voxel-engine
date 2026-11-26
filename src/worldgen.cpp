#include "worldgen.h"
#include "terrain.h"
#include "glm/glm.hpp"
#include "FastNoise.h"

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

BlockType blockFor(int y, int surfaceH, const TerrainParams& p) {
    if (y == 0) return BEDROCK;
    if (y > surfaceH) return (y <= p.seaLevel) ? WATER : AIR;
    if (y == surfaceH) return (surfaceH <= p.seaLevel + 2) ? SAND : GRASS;
    if (y >= surfaceH - p.dirtDepth) return DIRT;
    return STONE;
}

void terrain::generateChunk(Chunk& c, FastNoise* n) const {
    glm::ivec2 pos = c.coord;

    for (int x = 0; x < CX; x++){
        for (int z = 0; z < CZ; z++) {
            int h = heightAt(x + pos.x * CX, z + pos.y * CZ, params, n);

            for (int y = 0; y < CY; y++) {
                c.blocks[x + z * CX + y * CX * CZ] = (uint8_t)blockFor(y, h, params);
            }
        }
    }
}