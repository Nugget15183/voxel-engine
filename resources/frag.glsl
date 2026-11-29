#version 330 core
out vec4 FragColor;


//comment
in vec2 TexCoord;
in vec4 Tint;
in vec3 FragPos;

uniform sampler2D ourTexture;
uniform vec3 camPosition;
uniform float time;

float fdensity = .006f;
bool doFog = true;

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


void main()
{
    vec4 tex = texture(ourTexture, TexCoord);
    vec4 col = tex * Tint;

    if(col.a<0.01) discard;

    if(doFog){
        vec3 toFrag = FragPos - camPosition;
        float distToCam = length(toFrag);

        vec3 fogCol = skyCol(toFrag/distToCam);

        float factor = exp(-pow((distToCam * fdensity), 5.0f));
        factor = clamp(factor, 0.0f, 1.0f);

        FragColor=vec4(mix(fogCol, col.rgb, factor), col.a);
    } else {
        FragColor=col;
    }
}