#version 330 core
layout(location=0) in vec3 aPos;

out vec3 texCoords;
out vec3 skydir;

uniform mat4 projection;
uniform mat4 view;
uniform mat3 rot;

void main() {
    texCoords = aPos;
    skydir = rot * aPos;
    vec4 pos = projection * view * vec4(aPos, 1.0f);
    gl_Position = pos.xyww;
}