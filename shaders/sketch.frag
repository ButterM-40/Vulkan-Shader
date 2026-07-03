#version 450

// Full-screen composite: a flat white/light-gray checkerboard fills the
// sphere's silhouette, ringed by a black border whose thickness pulses over
// time, sitting just inside a rippled (sine-wavy) rim. Outside the disc is a
// vertical sky gradient. Reads the offscreen data texture written by
// gbuffer.frag (R = N.V rim, G = coverage flag, BA = mesh UV).

layout(binding = 0) uniform SketchUBO {
    vec4 resolutionAndTime; // xy = resolution, z = elapsed seconds
    vec4 sphereCenterPx;    // xy = sphere's screen-space center in pixels
} ubo;

layout(binding = 1) uniform sampler2D gbufferTex;

layout(location = 0) out vec4 outColor;

#define BorderColor vec3(0.0, 0.0, 0.0)
#define CheckerWhite vec3(1.0, 1.0, 1.0)
#define CheckerGray vec3(0.85, 0.85, 0.85)
#define CheckerCount 8.0
#define SkyTop vec3(0.25, 0.55, 0.85)
#define SkyBottom vec3(0.75, 0.88, 0.97)

// N.V compresses fast near the silhouette (for a sphere, N.V ~= sqrt(1 - r^2)
// where r is normalized screen-space radius), so all thresholds below live
// in that compressed 0..~0.3 range rather than spanning 0..1.

// Rim ripple: RimBase +/- WaveAmplitude as meshUV.x sweeps around the
// sphere. Always kept > 0 so it can never be satisfied by background pixels
// (which read N.V = 0 from the clear color) - the ripple can only carve
// inward from the true rendered circle, never bulge past it.
#define RimBase 0.12
#define WaveAmplitude 0.06
#define WaveFrequency 10.0

// Border ring thickness, added on top of the rim, pulsing over time.
#define PulseMinThickness 0.10
#define PulseMaxThickness 0.35
#define PulseSpeed 1.5

#define EdgeAA 0.015

void main() {
    vec2 resolution = ubo.resolutionAndTime.xy;
    float time = ubo.resolutionAndTime.z;
    vec2 screenUV = gl_FragCoord.xy / resolution;

    vec4 g = texture(gbufferTex, screenUV);
    float ndotv = g.r;
    bool covered = g.g > 0.5;
    vec2 meshUV = g.ba;

    vec3 skyColor = mix(SkyTop, SkyBottom, screenUV.y);

    // True screen-space angle around the sphere's projected center, not mesh
    // longitude - avoids the pinch artifact mesh UV has at the sphere poles.
    float angle = atan(gl_FragCoord.y - ubo.sphereCenterPx.y, gl_FragCoord.x - ubo.sphereCenterPx.x);
    float wave = sin(angle * WaveFrequency) * WaveAmplitude;
    float rim = RimBase + wave;

    float thickness = mix(PulseMinThickness, PulseMaxThickness, 0.5 + 0.5 * sin(time * PulseSpeed));
    float borderInner = rim + thickness;

    float diskMask = covered ? smoothstep(rim - EdgeAA, rim + EdgeAA, ndotv) : 0.0;
    float fillMask = smoothstep(borderInner - EdgeAA, borderInner + EdgeAA, ndotv);

    float cx = floor(meshUV.x * CheckerCount);
    float cy = floor(meshUV.y * CheckerCount);
    bool isWhite = mod(cx + cy, 2.0) < 1.0;
    vec3 checkerColor = isWhite ? CheckerWhite : CheckerGray;

    vec3 diskColor = mix(BorderColor, checkerColor, fillMask);
    outColor = vec4(mix(skyColor, diskColor, diskMask), 1.0);
}
