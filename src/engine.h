#ifndef VOXEL_ENGINE_ENGINE_H
#define VOXEL_ENGINE_ENGINE_H

#include <utility>
#include <vector>

#include "glad/glad.h"
#include "GLFW/glfw3.h"

#include "util.h"

#include "glm/glm.hpp"
#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "terrain.h"
#include "FastNoise.h"

//comment

struct object;

struct Frustum {
    glm::vec4 planes[6];

    void update(const glm::mat4 &proj, const glm::mat4 &view) {
        glm::mat4 m = proj * view;

        auto row = [&](int i) {
            return glm::vec4(m[0][i], m[1][i], m[2][i], m[3][i]);
        };

        planes[0] = row(3) + row(0);
        planes[1] = row(3) - row(0);
        planes[2] = row(3) + row(1);
        planes[3] = row(3) - row(1);
        planes[4] = row(3) + row(2);
        planes[5] = row(3) - row(2);

        for (auto &p : planes) {
            p /= glm::length(glm::vec3(p));
        }
    }

    bool instersects(const glm::vec3& mn, const glm::vec3& mx) {
        for (const auto &p : planes) {
            glm::vec3 v(p.x >= 0 ? mx.x : mn.x, p.y >= 0 ? mx.y : mn.y, p.z >= 0 ? mx.z : mn.z);

            if (p.x * v.x + p.y * v.y + p.z * v.z + p.w < 0) {
                return false;
            }
        }
    }
};

struct camera {
    glm::vec3 pos={0,0,0};
    glm::vec2 rot={0,0.0f};//pitch, yaw

    float speed = 100.0f;

    glm::vec3 front() {
        glm::vec3 ret = glm::vec3(
            cos(glm::radians(rot.y)) * cos(glm::radians(rot.x)),
            sin(glm::radians(rot.x)),
            sin(glm::radians(rot.y)) * cos(glm::radians(rot.x))
        );

        return normalize(ret);
    }

    glm::mat4 view() {
        return glm::lookAt(pos, pos + front(), {0,1,0});
    }

    Frustum frustum;
};

class engine {
public:
    //initialize the engine
    int init();

    //draw objects
    void render();

    std::unordered_map<int, object> opaqueRenderables;
    std::unordered_map<int, object> transparentRenderables;

    int submitOpaqueRenderable(object o);
    int submitTRenderable(object o);

    void removeOpaqueRenderable(int id);
    void removeTRenderable(int id);
    void handleKeyInput();
    void setWindowCallbacks();

    unsigned int getAtlas(){return textureAtlas;};

    //update ingame elements
    void update();
    void updtPhys();

    GLFWwindow* window;
    camera *c;
    terrain* t;

    double dt=0.00;
    float fps=0.0f;
    float time=0.0f; //0 -> 23.9f

    float sensitivity = 0.1f;
    FastNoise noise;

    vector<int> winSize = {800, 600};
    vector<double> mousePos = {0,0};
private:
    float lastframe = 0.0f;
    float lastfpsUpdate = (float)glfwGetTime();
    int framecount=0;

    int nextRenderId = 0;
    int tps=20;

    double lastTick = 0.0;
    double timePerTick = 1.0/tps;

    bool initalized = false;
    bool firstMouse = true;
    bool mCaptured = true;

    unsigned int shader_program=0;
    unsigned int skybox_shader=0;

    unsigned int textureAtlas=0;
    unsigned int viewLoc=0;
    unsigned int projLoc=0;
    unsigned int camPosLoc=0;

    unsigned int skyboxVAO=0;
    unsigned int skyboxVBO=0;
    unsigned int skyboxTex=0;
};

struct object {
    object(engine* e, bool is2d, vector<float> verts, vector<unsigned int> indi) {
        this->is_2d=is2d;
        this->verts=move(verts);
        this->e=move(e);
        this->indicies=move(indi);
    }

    engine* e;

    glm::vec3 pos = {0,0,0};
    glm::vec3 rot = {0,0,0};

    glm::vec3 boundsMin = {0,0,0};
    glm::vec3 boundsMax = {0,0,0};
    bool hasBounds = false;

    vector<float> verts = {};
    vector<unsigned int> indicies = {};

    bool is_2d = false;

    unsigned int VBO=0;
    unsigned int VAO=0;
    unsigned int EBO=0;
    unsigned int texture = 0;

    glm::vec3 sortPos = {0,0,0};

    //call once before rendering
    void create() {
        //gen buffers
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        glGenVertexArrays(1, &VAO);

        //bind the generated buffers
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indicies.size() * sizeof(unsigned int), indicies.data(), GL_STATIC_DRAW);

        //set vertex attributes
        GLsizei stride = 11 * sizeof(float);

        //non-int attribs
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, (void*)(5 * sizeof(float)));
        glEnableVertexAttribArray(2);

        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride, (void*)(8 * sizeof(float)));
        glEnableVertexAttribArray(3);

        glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, stride, (void*)(9 * sizeof(float)));
        glEnableVertexAttribArray(4);

        glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, stride, (void*)(10 * sizeof(float)));
        glEnableVertexAttribArray(5);


        texture = e->getAtlas();
        glBindVertexArray(0);
    }

    void destroy() {
        if (EBO) { glDeleteBuffers(1, &EBO);      EBO = 0; }
        if (VBO) { glDeleteBuffers(1, &VBO);      VBO = 0; }
        if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
    }

    void draw(glm::mat4 proj, glm::mat4 view) {
        glBindTexture(GL_TEXTURE_2D, texture);//bind texture
        glBindVertexArray(VAO);//bind vao
        glDrawElements(GL_TRIANGLES, indicies.size(), GL_UNSIGNED_INT, 0);//draw
    }
};

#endif //VOXEL_ENGINE_ENGINE_H