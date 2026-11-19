#version 410 core

in vec3 fragPos;
in vec3 normal;
in vec2 texCoord;

const int NUM_LIGHTS = 2;

struct Light {
    vec3  position;    float pad0;
    vec3  ambient;     float pad1;
    vec3  diffuse;     float pad2;
    vec3  specular;    float pad3;
    vec3  attenuation; float pad4;
    vec3  color;       float pad5;
};

layout(std140) uniform LightBlock {
    Light lights[NUM_LIGHTS];
};

uniform vec3  uObjectColor;
uniform float uShininess;
uniform sampler2D uTex;
uniform int useTexture;

out vec4 FragColor;

void main()
{
    vec3 N = normalize(normal);
    vec3 V = normalize(-fragPos);
    vec3 total = vec3(0.0);

    // Calculate everything for each light instead of just one
    for (int i = 0; i < NUM_LIGHTS; i++) {
        vec3 L = normalize(lights[i].position - fragPos);
        vec3 H = normalize(L + V);

        float dist = length(lights[i].position - fragPos);
        float att = 1.0 / (lights[i].attenuation.x
                         + lights[i].attenuation.y * dist
                         + lights[i].attenuation.z * dist * dist);

        vec3 ambient  = lights[i].ambient * lights[i].color;
        vec3 diffuse  = max(dot(N, L), 0.0) * lights[i].diffuse * att * lights[i].color;
        vec3 specular = pow(max(dot(N, H), 0.0), uShininess) * lights[i].specular * att * lights[i].color;

        total += ambient + diffuse + specular;
    }

    vec3 lightingColor = total * uObjectColor;

    if (useTexture == 1)
        lightingColor *= texture(uTex, texCoord).rgb;

    FragColor = vec4(lightingColor, 1.0);
}