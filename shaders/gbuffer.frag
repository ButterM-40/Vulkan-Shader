#version 450

// Renders into the offscreen data texture consumed by shaders/sketch.frag.
// R = raw N.V (0 at the silhouette rim, ~1 facing the camera) - sketch.frag
// builds the pulsing border ring from this. G = 1.0, a hard coverage flag
// (the clear color leaves it 0.0) so the sky background can never be
// mistaken for sphere content even where a wavy rim threshold dips near 0.
// BA = mesh UV, used to build the checkerboard fill.
layout(location = 0) in vec3 fragWorldPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec3 fragTangent;
layout(location = 3) in vec2 fragUV;

layout(binding = 0) uniform UniformBufferObject {
    mat4 model;
    mat4 view;
    mat4 proj;
    vec3 cameraPos;
    vec3 lightPos;
    vec3 lightColor;
} ubo;

layout(location = 0) out vec4 outColor;

void main() {
    vec3 N = normalize(fragNormal);
    vec3 V = normalize(ubo.cameraPos - fragWorldPos);
    float NdotV = max(dot(N, V), 0.0);

    outColor = vec4(NdotV, 1.0, fragUV.x, fragUV.y);
}
