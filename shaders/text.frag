#version 450

// Standard two-threshold SDF text rendering: the atlas stores a signed
// distance field (0.5 = the glyph's true outline). Anything closer to the
// glyph than OutlineWidth gets the black outline; inside the true outline
// gets the light-blue fill; further away is fully transparent so the sky
// and disc underneath show through.

layout(binding = 0) uniform sampler2D atlasTex;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

#define FillColor vec3(0.55, 0.85, 1.0)
#define OutlineColor vec3(0.0, 0.0, 0.0)
#define OutlineWidth 0.18

void main() {
    float dist = texture(atlasTex, fragUV).r;
    float aa = max(fwidth(dist), 0.0001) * 1.5;

    float fillAlpha = smoothstep(0.5 - aa, 0.5 + aa, dist);
    float outlineAlpha = smoothstep(0.5 - OutlineWidth - aa, 0.5 - OutlineWidth + aa, dist);

    vec3 color = mix(OutlineColor, FillColor, fillAlpha);
    outColor = vec4(color, outlineAlpha);
}
