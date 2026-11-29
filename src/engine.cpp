#include "engine.h"

#include "glad/glad.h"
#include "GLFW/glfw3.h"
#include "util.h"
#include "terrain.h"
#include <algorithm>

void loadTerrain(engine *e) {
    e->t = new terrain();
    e->t->renderDistance = 16;

    float start = (float) glfwGetTime();
    log(util::INFO, "Generating terrain...");

    //wait till the starting chunks are loaded
    int ccx = (int) floor(e->c->pos.x / CX);
    int ccz = (int) floor(e->c->pos.z / CZ);

    auto ringLoaded = [&](int cx, int cz) {
        for (int dx = -1; dx <= 1; dx++)
            for (int dz = -1; dz <= 1; dz++)
                if (!e->t->getChunk(cx + dx, cz + dz)) return false;
        return true;
    };

    while (!ringLoaded(ccx, ccz)) {
        e->t->updateAround(e, e->c->pos, 4);
        this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    if (!e->freeFlight) {
        int sx = ccx * CX + CX / 2, sz = ccz * CZ + CZ / 2;
        for (int y = CY - 2; y >= 0; y--) {
            if (e->t->collidable(sx, y, sz) && !e->t->collidable(sx, y + 1, sz) && !e->t->collidable(sx, y + 10, sz)) {
                e->plr.pos = {sx + 0.5f, (float)y + 1.0f, sz + 0.5f};
                break;
            }
        }
        e->plr.prevPos = e->plr.pos;
        e->c->pos = e->plr.eye();
    }

    log(util::INFO, "First chunk ready after " + std::to_string(glfwGetTime() - start) + "s");
}

void engine::setWindowCallbacks() {
    glfwSetFramebufferSizeCallback(window, [](GLFWwindow *window, int width, int height) -> void {
        int w = clamp(width, 1, 9999);
        int h = clamp(height, 1, 9999);

        glViewport(0, 0, w, h);

        auto *e = static_cast<engine *>(glfwGetWindowUserPointer(window));
        e->winSize = {w, h};
    });

    glfwSetCursorPosCallback(window, [](GLFWwindow *window, double x, double y) -> void {
        auto *e = static_cast<engine *>(glfwGetWindowUserPointer(window));

        if (!e->mCaptured) return;

        if (e->firstMouse) {
            e->firstMouse = false;
            e->mousePos = {x, y};
            return;
        }

        float dx = (float) (x - e->mousePos[0]);
        float dy = (float) (e->mousePos[1] - y);
        e->mousePos = {x, y};

        e->c->rot.x = glm::clamp(e->c->rot.x + dy * e->sensitivity, -89.0f, 89.0f);
        e->c->rot.y += dx * e->sensitivity;
    });
}

void engine::handleKeyInput() {
    static bool lesc = false;
    bool escDown = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;

    if (escDown && !lesc) {
        mCaptured = !mCaptured;
        glfwSetInputMode(window, GLFW_CURSOR, mCaptured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    }
    lesc = escDown;

    if (freeFlight) {
        float speed = c->speed * (float) dt;

        glm::vec3 front = c->front();
        glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));

        glm::vec2 movedir = {0, 0};

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) movedir.y += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) movedir.y -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) movedir.x += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) movedir.x -= 1.0f;

        movedir = util::safeNormalize(movedir);

        c->pos += front * (movedir.y * speed);
        c->pos -= right * (movedir.x * speed);
    } else {
        inpt.move = {0,0};
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) inpt.move.y += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) inpt.move.y -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) inpt.move.x += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) inpt.move.x -= 1.0f;
        inpt.jump = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        inpt.sprint = glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS;
    }
}

int engine::init() {
    log(util::INFO, "Initalizing...");

    if (!glfwInit()) {
        log(util::ERRO, "GLFW Failed to initalize.");
        return -1;
    }

    //window hints
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    //window creation
    window = glfwCreateWindow(800, 600, "Voxel engine", NULL, NULL);
    if (window == nullptr) {
        log(util::ERRO, "GLFW Failed to create a window.");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    //load glad
    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        log(util::ERRO, "GLAD Failed to load.");
        return -1;
    }

    glViewport(0, 0, winSize[0], winSize[1]); //size of the window
    setWindowCallbacks();

    shader_program = util::createShaderProgram("resources/vert.glsl", "resources/frag.glsl");
    skybox_shader = util::createShaderProgram("resources/skybox.vert", "resources/skybox.frag");

    if (!skybox_shader) log(util::ERRO, "Failed to create skybox shader");

    //get uniform locs
    viewLoc = glGetUniformLocation(shader_program, "view");
    projLoc = glGetUniformLocation(shader_program, "proj");
    camPosLoc = glGetUniformLocation(shader_program, "camPosition");
    originLoc = glGetUniformLocation(shader_program, "chunkOrigin");
    timeLoc = glGetUniformLocation(shader_program, "time");

    skyboxTex = util::loadCubemap({
        "resources/textures/blank.png",
        "resources/textures/blank.png",
        "resources/textures/sun.png",
        "resources/textures/moon.png",
        "resources/textures/blank.png",
        "resources/textures/blank.png"
    });

    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(util::skyboxVerts), util::skyboxVerts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindVertexArray(0);

    //opengl settings and misc stuff
    stbi_set_flip_vertically_on_load(true);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetWindowUserPointer(window, this);

    textureAtlas = util::genTexture("resources/textures/terrain.png");

    loadTerrain(this);

    log(util::INFO, "Initalized successfully");
    lastframe = (float) glfwGetTime();

    return 0;
}

void engine::render() {
    glClearColor(0.52f, 0.81f, 0.92f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR) log(util::ERRO, "GL error: " + std::to_string(err));

    //perspective projection
    glm::mat4 proj = glm::perspective(glm::radians(70.0f), (float) winSize[0] / (float) winSize[1], 0.1f, 10000.0f);

    //view matrix
    glm::mat4 view = c->view();;

    c->frustum.update(proj, view);

    glDepthMask(GL_FALSE);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);

    glUseProgram(skybox_shader);

    float angle = (time/24.0f)*glm::two_pi<float>();
    glm::mat3 skyrot = glm::mat3(glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0, 0, 1)));

    glUniformMatrix3fv(glGetUniformLocation(skybox_shader, "rot"), 1, GL_FALSE, glm::value_ptr(skyrot));
    glUniformMatrix4fv(glGetUniformLocation(skybox_shader, "view"), 1, GL_FALSE, glm::value_ptr(glm::mat4(glm::mat3(view))));
    glUniformMatrix4fv(glGetUniformLocation(skybox_shader, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform1f(glGetUniformLocation(skybox_shader, "time"), time);

    glBindVertexArray(skyboxVAO);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxTex);

    glDrawArrays(GL_TRIANGLES, 0, 36);

    glEnable(GL_CULL_FACE);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);

    glUseProgram(shader_program);

    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(proj));
    glUniform3fv(camPosLoc, 1, glm::value_ptr(c->pos));
    glUniform1f(timeLoc, time);

    // opaque pass
    for (auto &[id, o]: opaqueRenderables) {
        if (o.hasBounds && !c->frustum.instersects(o.boundsMin, o.boundsMax)) continue;
        o.draw(proj, view);
    }

    // transparent pass
    std::vector<object *> sorted;
    sorted.reserve(transparentRenderables.size());
    for (auto &[id, o]: transparentRenderables) {
        if (o.hasBounds && !c->frustum.instersects(o.boundsMin, o.boundsMax)) continue;
        sorted.push_back(&o);
    }

    glm::vec3 camPos = c->pos;
    std::sort(sorted.begin(), sorted.end(), [&](object *a, object *b) {
        glm::vec3 da = a->sortPos - camPos, db = b->sortPos - camPos;
        return glm::dot(da, da) > glm::dot(db, db); // farthest first
    });

    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    for (object *o: sorted) o->draw(proj, view);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);

    glfwSwapBuffers(window);
    glfwPollEvents();
}

int engine::submitOpaqueRenderable(object o) {
    int id = nextRenderId++;
    auto &slot = opaqueRenderables.emplace(id, std::move(o)).first->second;
    slot.create();
    return id;
}

void engine::removeOpaqueRenderable(int id) {
    auto it = opaqueRenderables.find(id);
    if (it == opaqueRenderables.end()) return;
    it->second.destroy();
    opaqueRenderables.erase(it);
}

int engine::submitTRenderable(object o) {
    int id = nextRenderId++;
    auto &slot = transparentRenderables.emplace(id, std::move(o)).first->second;
    slot.create();
    return id;
}

void engine::removeTRenderable(int id) {
    auto it = transparentRenderables.find(id);
    if (it == transparentRenderables.end()) return;
    it->second.destroy();
    transparentRenderables.erase(it);
}

void engine::update() {
    float now = (float) glfwGetTime();
    dt = now - lastframe;

    handleKeyInput();

    if (glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED) {
        firstMouse = true;
    }

    float speed = 60.0f;
    time += (float)dt * speed / 3600.0f;
    time = fmod(time, 24.0f);

    this->t->updateAround(this, this->c->pos, 2);
    this->t->remeshDirty(this, 2);

    if (!freeFlight) {
        const float STEP = 1.0f / 60.0f;
        physAcc += std::min((float)dt, 0.1f);

        while (physAcc >= STEP) {
            plr.update(*t, inpt, c->rot.y, STEP);
            physAcc -= STEP;
        }

        float a = physAcc / STEP;

        c->pos = glm::mix(plr.prevPos, plr.pos, a) + glm::vec3(0, plr.EYE, 0);

        float walk = glm::mix(plr.prevWalkDist, plr.walkDist, a);
        float bob  = glm::mix(plr.prevBob, plr.bob, a);
        float s  = std::sin(walk * 3.14159265f);
        float c2 = std::cos(walk * 3.14159265f);

        c->bobOffset = { s * bob * 0.05f, -std::abs(c2) * bob * 0.10f };
        c->roll = s * bob * 0.5f;
    }

    if (lastfpsUpdate + 1 < now) {
        fps = framecount;
        framecount = 0;
        lastfpsUpdate = now;
        log(util::INFO, "FPS: " + std::to_string(fps));
    }

    if (now - lastTick >= timePerTick) {
        //physics tick
    }

    lastframe = now;
    framecount++;
}
