#include "terrain.h"

#include <algorithm>

#include "glm/glm.hpp"

#include "engine.h"
#include "worldgen.h"

int floor_div(int a, int b) {
    int res = a / b;
    int rem = a % b;

    if ((a ^ b) < 0 && rem != 0) {
        res--;
    }
    return res;
}

static void gatherBlocks(const Chunk* nb[3][3], LightField& lf) {
    for (int cx=0; cx < 3; cx++) {
        for (int cz=0; cz < 3; cz++) {
            const Chunk* c = nb[cx][cz];
            if (!c)continue;

            for (int y=0; y < CY; y++) {
                for (int z=0; z < CZ; z++) {
                    memcpy(&lf.blocks[LightField::idx(cx * CX, y, cz * CZ + z)], &c->blocks[z * CX + y * CX * CZ], CX);
                }
            }
        }
    }
}

static void compLight(LightField& lf) {
    int top =0;
    for (int z=0; z < LD; z++) {
        for (int x=0; x < LW; x++) {
            int l = 15;
            bool found = false;

            for (int y=CY-1; y >= 0; y--) {
                int i = LightField::idx(x, y, z);
                BlockType b = (BlockType)lf.blocks[i];

                if (blockInfo(b).opaque) {
                    if (!found) {
                        found = true;
                        top=std::max(top,y);
                    }
                    l=0;
                }

                lf.light[i] = (uint8_t)l;
                if (b==WATER) {
                    l = std::max(0, l - 3);
                }
            }
        }
    }

    static thread_local std::vector<int> q;
    q.clear();

    static const int HD[4][2] = {{1,0}, {-1,0}, {0,1}, {0,-1}};
    int yMax = std::min(top + 1, CY - 1);

    for (int y=0; y<=yMax; y++) {
        for (int z=1; z<LD-1; z++) {
            for (int x=1; x<LW-1; x++) {
                int i = LightField::idx(x, y, z);
                int l = lf.light[i];

                if (l<=1)continue;

                for (auto& d : HD) {
                    int ni = LightField::idx(x+d[0], y, z+d[1]);
                    if (!blockInfo((BlockType)lf.blocks[ni]).opaque && lf.light[ni] < l - 1) {
                        q.push_back(i);
                        break;
                    }
                }
            }
        }
    }

    for (size_t head=0; head<q.size(); head++) {
        int i = q[head];
        int l = lf.light[i];

        if (l<=1) continue;

        int x = i % LW;
        int z = (i / LW) % LD;
        int y = i / (LW * LD);

        for (int d=0; d<6; d++) {
            int nx = x + DIR[d].x;
            int ny = y + DIR[d].y;
            int nz = z + DIR[d].z;

            if (nx < 0 || nx >= LW || ny < 0 || ny >= CY || nz < 0 || nz >= LD) continue;

            int ni = LightField::idx(nx, ny, nz);
            BlockType b = (BlockType)lf.blocks[ni];

            if (blockInfo(b).opaque) continue;

            int nl = l - (b == WATER ? 3 : 1);
            if (nl > lf.light[ni]) {
                lf.light[ni] = (uint8_t)nl;
                q.push_back(ni);
            }
        }
    }
}

static void buildMeshData(glm::ivec2 pos, const LightField& lf, Meshdata& out) {
    for (int x = 0; x < CX; x++) {
        for (int y = 0; y < CY; y++) {
            for (int z = 0; z < CZ; z++) {
                BlockType t = lf.blockAt(x+CX, y, z+CZ);
                if (t == AIR) continue;
                const BlockInfo& info = blockInfo(t);

                for (int f = 0; f < 6; f++) {
                    glm::ivec3 n = glm::ivec3(x, y, z) + DIR[f];

                    BlockType nt = lf.blockAt(n.x + CX, n.y, n.z + CZ);
                    if (nt != AIR && (blockInfo(nt).opaque || nt == t)) continue;

                    glm::vec3 tint = {1, 1, 1};
                    glm::vec3 base = {(float)(x + CX*pos.x), (float)y, (float)(z + CZ*pos.y)};
                    auto& V = info.opaque ? out.opaqueVerts : out.transparentVerts;
                    auto& I = info.opaque ? out.opaqueIdx   : out.transparentIdx;

                    if (t == GRASS && f == 2) tint = {0.65f, 0.95f, 0.50f};
                    if (t == WATER && f == 2) tint = {0.0f, 0.0f, 1.0f};

                    int rot = 0;

                    if ((f==2 || f==3) && t != WATER) {
                        rot = util::hashVec3(glm::vec3(x+CX*pos.x, y, z+CZ*pos.y), params.seed) & 3;
                    }

                    int L = lf.lightAt(n.x+CX, n.y, n.z+CZ);
                    addFace(V, I, f, base, info.tex[f][0], info.tex[f][1], 15.0f - L, tint, info.alpha, rot);
                }
            }
        }
    }
}

static MeshResult runMeshJob(MeshJob job) {
    compLight(*job.lf);
    MeshResult r;
    r.coord = job.coord;
    r.version = job.version;
    buildMeshData(job.coord, *job.lf, r.mesh);
    return r;
}

void terrain::dispatchMesh(Chunk &c) {
    if (!meshStarted) {
        int hc = (int)std::thread::hardware_concurrency();

        meshWorker.start(std::max(2, hc/2), runMeshJob);
        meshStarted = true;
    }

    MeshJob job;
    job.coord = c.coord;
    job.version = c.meshVersion = nextMeshVersion++;
    job.lf = std::make_unique<LightField>();

    const Chunk* nb[3][3];

    for (int dx = -1; dx <= 1; dx++) {
        for (int dz = -1; dz <= 1; dz++) {
            nb[dx+1][dz+1] = getChunk(c.coord.x+dx, c.coord.y+dz);
        }
    }

    gatherBlocks(nb, *job.lf);

    c.dirty = false;
    c.meshing = true;
    meshInFlight++;

    meshWorker.requests.push(std::move(job));
}

void terrain::applyMeshResults(engine *e, int maxUploads) {
    int n=0;
    while (n < maxUploads) {
        auto r = meshWorker.results.tryPop();
        if (!r) break;

        meshInFlight--;

        Chunk* c = getChunk(r->coord.x, r->coord.y);
        if (!c || c->meshVersion != r->version) continue;

        c->meshing = false;
        uploadMesh(e, *c, r->mesh);

        n++;
    }
}

//uploads the mesh to be rendered
void terrain::uploadMesh(engine* e, Chunk& c, Meshdata& m) {
    if (c.renderId != -1)      { e->removeOpaqueRenderable(c.renderId);  c.renderId = -1; }
    if (c.waterRenderId != -1) { e->removeTRenderable(c.waterRenderId);  c.waterRenderId = -1; }

    glm::ivec2 pos = c.coord;

    glm::vec3 bmin = {(float)(pos.x * CX), 0.0f, (float)(pos.y * CZ)};
    glm::vec3 bmax = {(float)(pos.x * CX + CX), (float)CY, (float)(pos.y * CZ + CZ)};

    if (!m.opaqueVerts.empty()) {
        object o(e, false, std::move(m.opaqueVerts), std::move(m.opaqueIdx));
        o.boundsMin = bmin;
        o.boundsMax = bmax;
        o.hasBounds = true;
        c.renderId = e->submitOpaqueRenderable(std::move(o));
    }
    if (!m.transparentVerts.empty()) {
        object o(e, false, std::move(m.transparentVerts), std::move(m.transparentIdx));
        o.sortPos = { pos.x*CX + CX*0.5f, (float)params.seaLevel, pos.y*CZ + CZ*0.5f };
        o.boundsMin = bmin;
        o.boundsMax = bmax;
        o.hasBounds = true;
        c.waterRenderId = e->submitTRenderable(std::move(o));
    }
    c.meshed=true;
}

//gets the block at world coords
BlockType terrain::getBlock(int wx, int y, int wz) {
    if (y < 0 || y >= CY) return AIR;
    int cx = floor_div(wx, CX), cz = floor_div(wz, CZ);
    Chunk* c = getChunk(cx, cz);
    if (!c) return AIR;
    return (BlockType)c->get(wx - cx*CX, y, wz - cz*CZ);
}

//creates opaque and transparent vertices and indicies
void terrain::meshChunk(engine* e, Chunk& c) {
    const Chunk* nb[3][3];
    for (int dx = -1; dx <= 1; dx++) {
        for (int dz = -1; dz <= 1; dz++) {
            nb[dx+1][dz+1] = getChunk(c.coord.x + dx, c.coord.y + dz);
        }
    }

    static thread_local LightField lf;
    compLight(lf);

    Meshdata m;
    buildMeshData({c.coord.x, c.coord.y}, lf, m);
    uploadMesh(e, c, m);
}

//builds chunk data
ChunkResult terrain::buildChunkData(glm::ivec2 pos) {
    ChunkResult r;
    r.coord = {pos.x, pos.y};
    r.chunk = std::make_unique<Chunk>(pos);
    generateChunk(*r.chunk, &noise);
    carveCaves(*r.chunk, params.seed);
    return r;
}

//updates chunks waiting to be updated
void terrain::remeshDirty(engine* e, size_t maxPerCall) {
    applyMeshResults(e, 16);

    auto dist = [&](Chunk* c) {
        glm::ivec2 d = c->coord - lastCamChunk;
        return d.x*d.x + d.y*d.y;
    };
    std::sort(dirty_chunks.begin(), dirty_chunks.end(), [&](Chunk* c1, Chunk* c2) {return dist(c1) > dist(c2);});

    std::vector<Chunk*> deferred;
    const int maxInFlight = 32;

    size_t sent = 0;
    while (!dirty_chunks.empty() && sent < maxPerCall && meshInFlight < maxInFlight) {
        Chunk* c = dirty_chunks.back();
        dirty_chunks.pop_back();

        if (!c->dirty) continue;

        if (c->meshing) {
            deferred.push_back(c);
            continue;
        }

        bool ready = true;
        for (int dx = -1; dx <= 1 && ready; dx++) {
            for (int dz = -1; dz <= 1; dz++) {
                if (!getChunk(c->coord.x + dx, c->coord.y + dz)) {
                    ready = false;
                    break;
                }
            }
        }

        if (!ready) {
            c->dirty = false;
            continue;
        }

        dispatchMesh(*c);
        sent++;
    }

    dirty_chunks.insert(dirty_chunks.end(), deferred.begin(), deferred.end());
}

//checks if the block at the position inputted is solid
bool terrain::isBlockSolid(int x, int y, int z) {
    int cx = floor_div(x, CX);
    int cz = floor_div(z, CZ);

    Chunk* c = getChunk(cx, cz);

    if (!c) return false;

    return c->get(x - cx*CX, y, z - cz*CZ) != AIR;
}

//returns chunk at the given coords
Chunk* terrain::getChunk(int cx, int cz) {
    auto it = chunks.find(chunkKey(cx, cz));
    return it == chunks.end() ? nullptr : it->second.get();
}

void terrain::rebuildOffsets() {
    loadOffsets.clear();
    int r = renderDistance;
    for (int dx = -r; dx <= r; dx++)
        for (int dz = -r; dz <= r; dz++)
            if (dx*dx + dz*dz <= r*r) loadOffsets.push_back({dx, dz});

    std::sort(loadOffsets.begin(), loadOffsets.end(), [](glm::ivec2 a, glm::ivec2 b) {
        return a.x*a.x + a.y*a.y < b.x*b.x + b.y*b.y;   // nearest first
    });
    cachedRadius = r;
}

void terrain::unloadChunk(engine* e, glm::ivec2 pos) {
    auto it = chunks.find(chunkKey(pos.x, pos.y));
    if (it == chunks.end()) return;

    Chunk* c = it->second.get();
    if (c->renderId != -1)      e->removeOpaqueRenderable(c->renderId);
    if (c->waterRenderId != -1) e->removeTRenderable(c->waterRenderId);
    std::erase(dirty_chunks, c);
    chunks.erase(it);
}

void terrain::updateAround(engine* e, const glm::vec3& camPos, int maxLoads) {
    if (!workersStarted) {
        //max thread count
        int hc = (int)thread::hardware_concurrency();

        worker.start(
            max(1, hc/2 - 1),
            [this](ChunkCoord c) {return buildChunkData({c.x, c.y});}//give the worker the function that builds chunk data
        );

        workersStarted = true;
    }

    if (cachedRadius != renderDistance) rebuildOffsets();

    glm::ivec2 cc = { (int)std::floor(camPos.x / CX), (int)std::floor(camPos.z / CZ) };
    int unloadR = renderDistance + 2;

    if (cc != lastCamChunk) {
        lastCamChunk = cc;

        std::vector<glm::ivec2> far;
        for (auto& [key, c] : chunks) {
            glm::ivec2 d = c->coord - cc;
            if (d.x*d.x + d.y*d.y > unloadR*unloadR) far.push_back(c->coord);
        }
        for (auto& p : far) unloadChunk(e, p);
    }

    int requested = 0;
    for (glm::ivec2& off : loadOffsets ) {
        //target chunk coord is camera chunk + offset
        glm::ivec2 p = cc+off;

        //grab the chunk key
        uint64_t key = chunkKey(p.x, p.y);

        //if the chunk is already loaded then ignore it
        if (chunks.count(key) || pending.count(key)) continue;

        //mark the chunk as in pending
        pending.insert(key);

        worker.requests.push({p.x, p.y});
        if (++requested >= 8) break; //requests per frame
    }

    // load missing chunks, nearest first
    int uploaded = 0;
    while (uploaded < maxLoads) {
        //grab the top chunk
        auto r = worker.results.tryPop();

        //no chunks to upload? then stop
        if (!r) break;

        //grab the key and remove it from pending, as its finished
        uint64_t key = chunkKey(r->coord.x, r->coord.y);
        pending.erase(key);

        //distance from the player to the chunk
        glm::ivec2 d = glm::ivec2(r->coord.x, r->coord.y) - cc;
        if (d.x*d.x + d.y*d.y > unloadR*unloadR) continue; //should the chunk be discarded?

        //upload and register the chunk
        Chunk* raw = r->chunk.get();
        chunks[key] = std::move(r->chunk);

        auto mark = [&](int cx, int cz) {
            Chunk* n = getChunk(cx, cz);
            if (n && !n->meshed && !n->dirty) { n->dirty = true; dirty_chunks.push_back(n); }
        };

        for (int dx = -1; dx <= 1; dx++) {
            for (int dz = -1; dz <= 1; dz++) {
                mark(raw->coord.x + dx, raw->coord.y + dz);
            }
        }

        uploaded++;
    }
}