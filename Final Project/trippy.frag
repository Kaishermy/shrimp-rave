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

uniform vec3 uObjectColor;
uniform float uShininess;
uniform sampler2D uTex;
uniform int useTexture;
uniform float uTime;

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
    {
        // Base panning speeds for the two layers
        vec2 speed1 = vec2(0.1, 0.08) * uTime;
        vec2 speed2 = vec2(-0.07, 0.12) * uTime;
        // Layer 1: Distort coordinates with sine waves based on time and space
        vec2 distort1 = vec2(
            sin(texCoord.y * 10.0 + uTime * 0.5),
            cos(texCoord.x * 10.0 + uTime * 0.4)
        ) * 0.015;
        vec2 coord1 = texCoord + speed1 + distort1;
        // Layer 2: Counter-distort for contrasting motion
        vec2 distort2 = vec2(
            cos(texCoord.y * 14.0 - uTime * 0.3),
            sin(texCoord.x * 12.0 + uTime * 0.6)
        ) * 0.012;
        vec2 coord2 = texCoord + speed2 + distort2;
        // Sample the same texture at both evolving coordinates
        vec3 texLayer1 = texture(uTex, coord1).rgb;
        vec3 texLayer2 = texture(uTex, coord2).rgb;
        // Blend layers (multiply blends create high-contrast solar "hot spots")
        vec3 blendedTex = texLayer1 * texLayer2 * 2.0;
        lightingColor *= blendedTex;
    }
    FragColor = vec4(lightingColor, 1.0);
}