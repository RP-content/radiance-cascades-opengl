//shader compute
#version 450 core
#include <sdf.glsl>
layout(local_size_x = 8, local_size_y = 8) in;

layout(rgba8, binding = 0) uniform writeonly image2D u_output;

uniform vec2  u_worldMin;   // z.B. (-5, -5)
uniform vec2  u_worldMax;   // z.B. ( 5,  5)
uniform float u_z;          // z-Ebene, default 0.0
uniform float u_scale;      // Kontrastskala für Distanzwerte

void main() {
    ivec2 px  = ivec2(gl_GlobalInvocationID.xy);
    ivec2 res = imageSize(u_output);
    if (any(greaterThanEqual(px, res))) return;


    // Pixelkoordinate → Weltposition
    vec2 uv = (vec2(px) + 0.5) / vec2(res);
    vec3 p  = vec3(mix(u_worldMin, u_worldMax, uv), u_z);

    int dummy;
    float d = evalSceneSDF(p, dummy);

    // Distanzfeld visualisieren
    vec3 col;
    if (d < 0.0) {
        // Innen: rot
        col = mix(vec3(1,0,0), vec3(0.5,0,0), clamp(-d * u_scale, 0.0, 1.0));
    } else {
        // Außen: blau-weiß, Isolinien alle 0.5 Welteinheiten
        float bands = abs(sin(d * 6.28318 * u_scale));
        col = mix(vec3(0.1,0.4,0.9), vec3(1.0), bands * 0.3);
        // Oberfläche hervorheben
        col = mix(vec3(1,1,0.2), col, smoothstep(0.0, 0.05, d));
    }

    //imageStore(u_output, px, vec4(fract(p.x),fract(p.y),0.0, 1.0));
    imageStore(u_output, px, vec4(col, 1.0));

}