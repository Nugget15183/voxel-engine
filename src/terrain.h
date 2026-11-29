#ifndef VOXEL_ENGINE_TERRAIN_H
#define VOXEL_ENGINE_TERRAIN_H

#include <bit>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include <thread>
#include <unordered_set>
#include <glm/glm.hpp>

#include "worldgen.h"

using namespace std;

//comment

class engine;

static TerrainParams params = TerrainParams();

//const+constexprs
constexpr int ATLAS_TILES = 16;
constexpr float TILE = 1.0f/ATLAS_TILES;//size of each tile
constexpr int CX = 16, CY = 128, CZ = 16;
constexpr int LW = CX * 3, LD = CZ * 3;
static const glm::ivec3 DIR[6] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};

//+X, -X, +Y, -Y, +Z, -Z
static const float FACE[6][4][3] = {
    {{1,0,1},{1,0,0},{1,1,0},{1,1,1}},
    {{0,0,0},{0,0,1},{0,1,1},{0,1,0}},
    {{0,1,1},{1,1,1},{1,1,0},{0,1,0}},
    {{0,0,0},{1,0,0},{1,0,1},{0,0,1}},
    {{0,0,1},{1,0,1},{1,1,1},{0,1,1}},
    {{1,0,0},{0,0,0},{0,1,0},{1,1,0}},
};

enum BlockType {
    AIR,
    STONE,
    DIRT,
    GRASS,
    SAND,
    WATER,
    BEDROCK,
};

//structs
struct UVRect {
    float u0, v0, u1, v1;
};

struct BlockInfo {
    bool solid;
    bool opaque; //water, glass
    float alpha;
    int tex[6][2];//per face x,y texcoords
};

struct LightField {
    std::vector<uint8_t> blocks = std::vector<uint8_t>(LW * CY * LD);
    std::vector<uint8_t> light = std::vector<uint8_t>(LW * CY * LD);

    static int idx(int x, int y, int z) {return x + z * LW + y * LW * LD;}

    BlockType blockAt(int x, int y, int z) const {
        if (y<0||y>=CY)return AIR;
        return (BlockType) blocks[idx(x,y,z)];
    }

    int lightAt(int x, int y, int z) const {
        if (y<0) return 0;
        if (y>=CY) return 15;
        return light[idx(x,y,z)];
    }
};

struct Chunk {
    glm::ivec2 coord;
    uint8_t blocks[CX * CY * CZ]={};

    bool meshed = false;
    bool meshing = false;
    bool dirty = false;

    int renderId = -1;
    int waterRenderId = -1;
    uint32_t meshVersion=0;

    static bool inBounds(int x, int y, int z) {
        return x >= 0 && x < CX && y >= 0 && y < CY && z >= 0 && z < CZ;
    }

    uint8_t get(int x, int y, int z) const {
        if (!inBounds(x, y, z)) return AIR;
        return blocks[x + z*CX + y*CX*CZ];
    }
};

struct ChunkCoord {int x,y;};
struct Meshdata {std::vector<uint32_t> opaqueVerts, transparentVerts; std::vector<unsigned int> opaqueIdx, transparentIdx;};
struct ChunkResult {ChunkCoord coord;  std::unique_ptr<Chunk> chunk; Meshdata mesh;};
struct MeshJob {glm::ivec2 coord; uint32_t version; std::unique_ptr<LightField> lf;};
struct MeshResult {glm::ivec2 coord; uint32_t version; Meshdata mesh;};

//voids
inline UVRect tileUV(int tx, int ty) {
    float u0 = tx * TILE;
    float v1 = 1.0f - ty * TILE;
    return { u0, v1 - TILE, u0 + TILE, v1 };
}

inline BlockInfo& blockInfo(BlockType t) {
    static BlockInfo infos[] = {
        //                                                    left    right     top    bottom     back    front
        { false, false, 0.0f,  {}},//air
        { true,  true, 1.0f, {{1,0},{1,0},{1,0},{1,0},{1,0},{1,0}} },//stone
        { true,  true, 1.0f, {{2,0},{2,0},{2,0},{2,0},{2,0},{2,0}} },//dirt
        { true,  true, 1.0f, {{3,0},{3,0},{0,0},{2,0},{3,0},{3,0}} },//grass
        { true,  true, 1.0f, {{2,1},{2,1},{2,1},{2,1},{2,1},{2,1}} },//sand
        { false,  false,0.9f,{{15,13},{15,13},{15,13},{15,13},{15,13},{15,13}} },//water
        { true,  true, 1.0f, {{1,1},{1,1},{1,1},{1,1},{1,1},{1,1}} },//bedrock
    };
    return infos[t];
}

inline uint64_t chunkKey(int x, int z) {
    return ((uint64_t)(uint32_t)x << 32) | (uint32_t)z;
}

int heightAt(int wx, int wz, const TerrainParams& p, FastNoise* noise);
BlockType blockFor(int x, int y, int z, int surfaceH, const TerrainParams& p);

inline void addFace(std::vector<uint32_t>& verts, std::vector<unsigned int>& idx, int face, glm::vec3 local, int tx, int ty, int light, glm::vec3 tint = {1,1,1}, float alpha = 1.0f, int rot = 0) {
    auto q8 = [](float v) {
        return (uint32_t)(glm::clamp(v, 0.0f, 1.0f) * 255.f + 0.5f);
    };

    uint32_t a5 = (uint32_t)(glm::clamp(alpha, 0.0f, 1.0f) * 31.f + 0.5f);
    uint32_t w1 = (uint32_t)tx | ((uint32_t)ty << 4) | (q8(tint.r)<<8) | (q8(tint.g) << 16) | (q8(tint.b) << 24);

    unsigned int start = verts.size()/2;
    for (int i=0; i < 4; i++) {
        uint32_t px = local.x + (int)FACE[face][i][0];
        uint32_t py = local.y + (int)FACE[face][i][1];
        uint32_t pz = local.z + (int)FACE[face][i][2];
        uint32_t corner = (i + rot) & 3;

        uint32_t w0 = px | (py << 5) | (pz << 13) | ((uint32_t)face << 18) | ((uint32_t)(light & 15) << 21) | (corner << 25) | (a5 << 27);

        verts.push_back(w0);
        verts.push_back(w1);
    }

    idx.insert(idx.end(), {start, start+1, start+2, start+2, start+3, start});
}

//classes
template <typename T>
class SafeQueue {
public:
    //add an item to the queue
    void push(T item) {
        {
            lock_guard<mutex> lock(m);
            q.push(move(item));
        }
        cv.notify_one(); //wake a worker
    }

    optional<T> waitPop() {
        unique_lock<mutex> lock(m);

        //wait for the thread to either finish or close
        cv.wait(lock, [&]{return !q.empty() || closed;});

        //closed queue and its drained
        if (closed || q.empty()) return nullopt;

        //grab the item at the front of the queue
        T item = move(q.front());

        //take the last item off the queue and return the item
        q.pop();
        return item;
    }

    optional<T> tryPop() {
        lock_guard<mutex> lock(m);

        //if empty queue return, theres nothing to pop
        if (q.empty()) return nullopt;

        //grab the item at the front of the queue
        T item = move(q.front());

        //pop last item off the queue and return
        q.pop();
        return item;
    }

    void close() {
        {
            //close the queue
            lock_guard<mutex> lock(m);
            closed = true;
        }

        //notify all of the now closed queue
        cv.notify_all();
    }
private:
    queue<T> q;
    mutex m;
    condition_variable cv;
    bool closed = false;
};

template <class Job, class Result>
class WorkerPool {
public:
    using WorkFn = std::function<Result(Job)>;

    void start(int tcount, WorkFn fn) {
        work = std::move(fn);
        for (int i = 0; i < tcount; i++)
            threads.emplace_back([this] { run(); });
    }

    void stop() {
        requests.close();
        for (auto& t : threads) if (t.joinable()) t.join();
        threads.clear();
    }

    ~WorkerPool() { stop(); }

    SafeQueue<Job>    requests;
    SafeQueue<Result> results;
private:
    void run() {
        while (auto job = requests.waitPop()) {
            results.push(work(std::move(*job)));
        }
    }

    WorkFn work;
    std::vector<std::thread> threads;
};

using CWorker = WorkerPool<ChunkCoord, ChunkResult>;

class terrain {
public:
    terrain() {
        noise = FastNoise(params.seed);
        noise.SetFrequency(1.0f);
    }

    int renderDistance=8; //gets set to the camera's render distance later

    BlockType getBlock(int wx, int y, int wz);

    ChunkResult buildChunkData(glm::ivec2 pos); //runs on worker threads
    Chunk* getChunk(int cx, int cy);

    void updateAround(engine* e, const glm::vec3& camPos, int maxLoads);
    void unloadChunk(engine* e, glm::ivec2 pos);
    void buildChunk(engine* e, glm::ivec2 pos);
    void remeshDirty(engine* e, size_t maxPerCall = 4);
    void generateChunk(Chunk &c, FastNoise *n) const;
    void uploadMesh(engine* e, Chunk& c, Meshdata& m); //main thread only
    bool isBlockSolid(int x, int y, int z);
    void carveCaves(Chunk& c, uint32_t worldSeed);
    void dispatchMesh(Chunk& c);
    void applyMeshResults(engine* e, int maxUploads);

    bool collidable(int x, int y, int z);

    TerrainParams params;
    std::vector<Chunk*> dirty_chunks;
private:
    std::unordered_map<uint64_t, std::unique_ptr<Chunk>> chunks;
    std::vector<glm::ivec2> loadOffsets;//stored nearest -> closeset

    FastNoise noise;

    int cachedRadius = -1;
    int meshInFlight=0;

    glm::ivec2 lastCamChunk = { INT_MIN, INT_MIN };

    void rebuildOffsets();

    unordered_set<uint64_t> pending;
    uint32_t nextMeshVersion = 1;

    bool workersStarted = false;
    bool meshStarted = false;

    WorkerPool<MeshJob, MeshResult> meshWorker;
    CWorker worker;
};

#endif