#version 330 core

in vec3 texCoords;

out vec4 FragColor;

uniform samplerCube skybox;
float scale = 3.0f;

void main() {
    vec3 d = texCoords;
    vec3 a = abs(d);
    vec3 dir = normalize(texCoords);
    float m = max(a.x, max(a.y, a.z));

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
        col = vec4(0,0,0,1);
        return;
    };

    FragColor = col;
}