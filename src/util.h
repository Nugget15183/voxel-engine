#pragma once

#ifndef VOXEL_ENGINE_UTIL_H
#define VOXEL_ENGINE_UTIL_H

#include <string>
#include <fstream>
#include <iostream>

#include "glad/glad.h"
#include "stb_image.h"

using namespace std;

inline string diskpath(string& path) {
    return path;
}

namespace util {
    enum loglevel {
        INFO,
        WARN,
        ERRO
    };

    inline void log(loglevel l, const string& msg) {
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

        std::cout << "["+prefix+"] " + msg << std::endl;
    };

    inline string readfile(string path) {
        std::ifstream file(diskpath(path));

        if (!file) log(ERRO, "Failed to open file: " + path);
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        return content;
    }

    inline unsigned int genTexture(string path) {
        int width, height, nrChannels;
        unsigned char* data = nullptr;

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
};

#endif //VOXEL_ENGINE_UTIL_H