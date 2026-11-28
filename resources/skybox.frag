#version 330 core

in vec3 texCoords;
in vec3 skydir;

out vec4 FragColor;

uniform float time;
uniform samplerCube skybox;
float scale = 3.0f;

//time values
//24 and 0 = noon, 6 = sunset, 12 = midnight, 18 = sunrise

const int KEYS = 8;
const float T[KEYS] = float[KEYS](
    0.0f,
    4.0f,
    6.0f,
    8.0f,
    16.0f,
    18.0f,
    20.0f,
    24.0f
);

const vec3 HORIZ[KEYS] = vec3[KEYS](
    vec3(0.75f, 0.88f, 0.95f),
    vec3(0.75f, 0.88f, 0.95f),
    vec3(1.00f, 0.50f, 0.22f),
    vec3(0.03f, 0.04f, 0.09f),
    vec3(0.03f, 0.04f, 0.09f),
    vec3(1.00f, 0.62f, 0.50f),
    vec3(0.75f, 0.88f, 0.95f),
    vec3(0.75f, 0.88f, 0.95f)
);

const vec3 ZENI[KEYS] = vec3[KEYS](
    vec3(0.25f, 0.55f, 0.90f),
    vec3(0.25f, 0.55f, 0.90f),
    vec3(0.30f, 0.25f, 0.50f),
    vec3(0.005f, 0.01f, 0.04f),
    vec3(0.005f, 0.01f, 0.04f),
    vec3(0.35f, 0.42f, 0.70f),
    vec3(0.25f, 0.55f, 0.90f),
    vec3(0.25f, 0.55f, 0.90f)
);

vec3 skyCol(vec3 dir) {
    float t = mod(time, 24.0f);

    int i = 0;
    for (int k = 0; k < KEYS - 2; k++) {
        if (t >= T[k + 1]) i = k + 1;
    }

    float f = (t - T[i]) / (T[i + 1] - T[i]);
    f = smoothstep(0.0, 1.0, f);

    vec3 horI = vec3(HORIZ[i].x, HORIZ[i].y, HORIZ[i].z);
    vec3 zenI = vec3(ZENI[i].x, ZENI[i].y, ZENI[i].z);

    vec3 horiz = mix(horI, HORIZ[i + 1], f);
    vec3 zeni = mix(zenI,  ZENI[i + 1],  f);

    return mix(horiz, zeni, clamp(dir.y, 0.0f, 1.0f));
}

void main() {
    vec3 d = skydir;
    vec3 a = abs(d);
    float m = max(a.x, max(a.y, a.z));
    vec3 dir = normalize(texCoords);

    vec3 s = d;
    float other;

    if(a.x == m){
        s.x /= scale;
        other = max(a.y, a.z);
    } else if(a.y == m) {
        s.y /= scale;
        other = max(a.x, a.z);
    } else {
        s.z /= scale;
        other = max(a.x, a.y);
    }

    vec4 col = texture(skybox, s);

    if(other > m / scale) {
        col = vec4(0);
    };

    vec3 skycol = skyCol(dir);

    float lum = clamp(dot(col.rgb, vec3(0.299f, 0.587f, 0.114f)), 0.0f, 1.0f);
    FragColor = vec4(mix(skycol, col.rgb, lum), 1.0f);
}