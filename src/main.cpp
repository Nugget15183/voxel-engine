#include <iostream>
#include "engine.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

/*
QOL:

give blocks random Y rotations
swap lighting system for flood lights
blocks underwater are darker
swap tunnel drills for noise
animate water

Optimizations:
frustum culling
meshing moved to worker threads
compress vertex sizes

Content:

survival mode
    hunger
    health
    movement/collisions

main menu
biomes (+temperature system)
trees (extra generation pass after chunks are generated)
ore veins
Skybox
clouds
day/night cycle


 */

int main() {
    engine e;

    camera c = camera();
    c.pos={0.0f,130.0f,-3.0f};
    e.c=&c;

    if (e.init() != 0) {
        glfwTerminate();
        return -1;
    }

    while (!glfwWindowShouldClose(e.window)) {
        e.update();
        e.render();
    }
    glfwTerminate();
    return 0;
}
