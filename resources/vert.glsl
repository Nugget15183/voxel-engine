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
uniform float time;

const float TILE = 1.0f/16.0f;
const int KEYS = 8;

const float T[KEYS]   = float[KEYS](0.0f, 4.0f, 6.0f, 8.0f, 16.0f, 18.0f, 20.0f, 24.0f);
const float DAY[KEYS] = float[KEYS](1.0f, 1.0f, 0.65f, 0.12f, 0.12f, 0.65f, 1.0f, 1.0f);


//                                +X,   -X,  +Y,    -Y,   +Z,   -Z
const float shades[6] = float[6](0.6f, 0.6f, 1.0f, 0.5f, 0.8f, 0.8f);

float daylight() {
    float t = mod(time, 24.0f);

    int i=0;
    for(int k=0; k < KEYS - 2; k++){
        if(t >= T[k + 1]){
            i = k + 1;
        }
    }

    float f = smoothstep(0.0f, 1.0f, (t - T[i]) / (T[i + 1] - T[i]));
    return mix(DAY[i], DAY[i + 1], f);
}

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

    float finalTint = max((light / 15.0f) * shades[normal] * daylight(), 0.03f);
    Tint = vec4(tint * finalTint, alpha);
}