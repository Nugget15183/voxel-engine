#version 330 core
layout (location = 0) in uint aData0;
layout (location = 1) in uint aData1;

//comment

out vec2 TexCoord;
out vec4 Tint;
out vec3 FragPos;

uniform mat4 view;
uniform mat4 proj;
uniform vec3 chunkOrigin;

const float TILE = 1.0f/16.0f;

//                                +X,   -X,  +Y,    -Y,   +Z,   -Z
const float shades[6] = float[6](0.6f, 0.6f, 1.0f, 0.5f, 0.8f, 0.8f);

void main()
{
    //unpack 0
    vec3 local = vec3(float(aData0 & 31u), float((aData0 >> 5u) & 255u), float((aData0 >> 13u) & 31u));

    int normal = int((aData0 >> 18u) & 7u);
    uint corner = (aData0 >> 25u) & 3u;
    float light = float((aData0 >> 21u) & 15u);
    float alpha = float((aData0 >> 27u) & 31u) / 31.0f;

    //unpack 1
    float tx = float(aData1 & 15u);
    float ty = float((aData1 >> 4u) & 15u);

    vec3 tint = vec3(float((aData1 >> 8u) & 255u), float((aData1 >> 16u) & 255u), float((aData1 >> 24u) & 255u)) / 255.0f;

    vec3 world = local + chunkOrigin;

    gl_Position = proj * view  * vec4(world, 1.0f);
    FragPos = world;

    float ub = (corner == 1u || corner == 2u) ? 1.0f : 0.0f;
    float vb = (corner >= 2u) ? 1.0f : 0.0f;

    TexCoord = vec2((tx+ub)*TILE, 1.0f - (ty + 1.0f - vb) * TILE);

    float finalTint = max((light/15.0f)*shades[normal], 0.05f);
    Tint = vec4(tint*finalTint,alpha);
}