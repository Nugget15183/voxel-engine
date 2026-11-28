#version 330 core
out vec4 FragColor;


//comment
in vec2 TexCoord;
in vec4 Tint;
in vec3 FragPos;

uniform sampler2D ourTexture;
uniform vec3 camPosition;

float fdensity = .006f;
bool doFog = true;

vec3 skyGrad(vec3 dir) {
    vec3 horiz = vec3(0.75, 0.88, 0.95);
    vec3 zeni  = vec3(0.25, 0.55, 0.90);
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

        vec3 fogCol = skyGrad(toFrag/distToCam);

        float factor = exp(-pow((distToCam * fdensity), 5.0f));
        factor = clamp(factor, 0.0f, 1.0f);

        FragColor=vec4(mix(fogCol, col.rgb, factor), col.a);
    } else {
        FragColor=col;
    }
}