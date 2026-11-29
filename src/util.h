#pragma once

#ifndef VOXEL_ENGINE_UTIL_H
#define VOXEL_ENGINE_UTIL_H

#include <format>
#include <string>
#include <fstream>
#include <iostream>

#include "glad/glad.h"
#include "stb_image.h"
#include <glm\glm.hpp>

using namespace std;

inline string diskpath(string &path) {
    return path;
}

namespace util {
    enum loglevel {
        INFO,
        WARN,
        ERRO
    };

    static float skyboxVerts[] = {
        //-Z
        -1, 1, -1, -1, -1, -1, 1, -1, -1,
        1, -1, -1, 1, 1, -1, -1, 1, -1,
        //-X
        -1, -1, 1, -1, -1, -1, -1, 1, -1,
        -1, 1, -1, -1, 1, 1, -1, -1, 1,
        //+X
        1, -1, -1, 1, -1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, -1, 1, -1, -1,
        //+Z
        -1, -1, 1, -1, 1, 1, 1, 1, 1,
        1, 1, 1, 1, -1, 1, -1, -1, 1,
        //+Y
        -1, 1, -1, 1, 1, -1, 1, 1, 1,
        1, 1, 1, -1, 1, 1, -1, 1, -1,
        //-Y
        -1, -1, -1, -1, -1, 1, 1, -1, -1,
        1, -1, -1, -1, -1, 1, 1, -1, 1
    };

    inline void log(loglevel l, const string &msg) {
        string prefix = "INFO";

        switch (l) {
            case WARN: {
                prefix = "WARN";
                break;
            }
            case ERRO: {
                prefix = "ERRO";
                break;
            }
            default: prefix = "INFO";
        }

        std::cout << "[" + prefix + "] " + msg << std::endl;
    };

    inline string readfile(string path) {
        std::ifstream file(diskpath(path));

        if (!file) log(ERRO, "Failed to open file: " + path);
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        return content;
    }

    inline unsigned int genTexture(string path) {
        int width, height, nrChannels;
        unsigned char *data = nullptr;

        data = stbi_load(diskpath(path).c_str(), &width, &height, &nrChannels, 0);

        if (!data) {
            log(ERRO, "Failed to load texture: " + path);
            return 0;
        }

        GLenum format = GL_RGB;
        if (nrChannels == 1) format = GL_RED;
        else if (nrChannels == 3) format = GL_RGB;
        else if (nrChannels == 4) format = GL_RGBA;

        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        stbi_image_free(data);
        return texture;
    }

    inline unsigned int loadCubemap(std::vector<string> paths) {
        unsigned int texid = 0;
        glGenTextures(1, &texid);
        glBindTexture(GL_TEXTURE_CUBE_MAP, texid);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        int width, height, nrChannels;
        for (unsigned int i = 0; i < paths.size(); i++) {
            unsigned char *data = stbi_load(paths[i].c_str(), &width, &height, &nrChannels, 0);

            if (!data) {
                log(ERRO, "Failed to load texture: " + paths[i]);
                continue;
            }

            GLenum format = GL_RGB;
            if (nrChannels==1) {
                format = GL_RED;
            } else if (nrChannels==4) {
                format = GL_RGBA;
            }

            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        }

        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

        return texid;
    }

    inline unsigned int createShaderProgram(string vert, string frag) {
        string rv = readfile(vert);
        string rf = readfile(frag);
        const GLchar *vert_src = rv.c_str();
        const GLchar *frag_src = rf.c_str();

        unsigned int vert_shader = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vert_shader, 1, &vert_src, NULL);
        glCompileShader(vert_shader);

        unsigned int frag_shader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(frag_shader, 1, &frag_src, NULL);
        glCompileShader(frag_shader);

        //confirm vertex shader compiled successfully
        int vsucc;
        char vinfo_log[512];
        glGetShaderiv(vert_shader, GL_COMPILE_STATUS, &vsucc);
        if (!vsucc) {
            glGetShaderInfoLog(vert_shader, sizeof(vinfo_log), NULL, vinfo_log);
            log(ERRO, "Failed to compile vertex shader: " + string(vinfo_log));
            return -1;
        }

        //confirm frag shader compiled successfully
        int fsucc;
        char finfo_log[512];
        glGetShaderiv(frag_shader, GL_COMPILE_STATUS, &fsucc);
        if (!fsucc) {
            glGetShaderInfoLog(frag_shader, sizeof(finfo_log), NULL, finfo_log);
            log(ERRO, "Failed to compile fragment shader: " + string(finfo_log));
            return 0;
        }

        //create shader program and link
        unsigned int shader_program = glCreateProgram();
        glAttachShader(shader_program, vert_shader);
        glAttachShader(shader_program, frag_shader);
        glLinkProgram(shader_program);

        //link shaders and confirm success
        int lsucc;
        char linfo_log[512];
        glGetProgramiv(shader_program, GL_LINK_STATUS, &lsucc);
        if (!lsucc) {
            glGetProgramInfoLog(shader_program, sizeof(linfo_log), NULL, linfo_log);
            log(ERRO, "Failed to link shaders: " + string(linfo_log));
            return 0;
        }

        glDeleteShader(vert_shader);
        glDeleteShader(frag_shader);

        return shader_program;
    }

    //normalize func that doesnt return NaN/Inf on 0 len vectors (cmon glm)
    template<typename genType>
    inline genType safeNormalize(const genType &v, const genType &fallback = genType(0.0f)) {
        float len = glm::length(v);
        if (len <= 0.00001f) {
            return fallback;
        }
        return v / len;
    }

    inline uint32_t hashVec3(glm::vec3 v, int seed) {
        uint32_t h = (uint32_t)v.x * 73856093u ^ (uint32_t)v.y * 19349663u ^ (uint32_t)v.z * 83492791u ^ (uint32_t)seed;
        h ^= h >> 13;
        h *= 0x5bd1e995u;
        h ^= h >> 15;
        return h;
    }
};

#endif //VOXEL_ENGINE_UTIL_H
