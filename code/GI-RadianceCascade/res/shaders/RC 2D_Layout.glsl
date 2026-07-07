//shader compute
#version 450 core

#include <RC2D_util.glsl>
layout (local_size_x = 16, local_size_y = 16) in;

// Textures:
// Images:
layout (rgba16f, binding = 0) uniform writeonly image2D u_output;
// UBOs:
#ifndef CASCADE_PARAMS_2D
#define CASCADE_PARAMS_2D
layout (std140, binding = 2) uniform CascadeParams
{
    int c0_px_spacing;
    int c0_ray_count;

    float spacing_factor;
    float ray_factor;

    int c_count;
    float t0;
    float px_size;
    float px_diag_size;

    ivec2 c0_dims;
    ivec2 c0_size;

    vec2 w_offset;
    vec2 _pad;
};
#endif

void main() {
    ivec2 px = ivec2(gl_GlobalInvocationID.xy);
    ivec2 res = imageSize(u_output);
    if (any(greaterThanEqual(px, res))) return;
    //vec2 uv = vec2(px)/vec2(1024,2160);

    int c = -1;
    ivec2 probe_coord;
    int ray;
    getProbeFromLayoutCoord(px, c, probe_coord, ray);

    if (c < 0) {
        imageStore(u_output, px, vec4(0.05, 0.05, 0.05, 1.0));
        return;
    }
    ivec2 gs = getCascadeGridSize(c);
    if(probe_coord.x>=gs.x){
        imageStore(u_output, px, vec4(1, 0.05, 0.05, 1.0));
        return;
    }
    if(probe_coord.y >gs.y){
        imageStore(u_output, px, vec4(0.05, 0.05, 1, 1.0));
        return;
    }

    int n_rays = getRaysInCascade(c);

    int cx = probe_coord.x % 2;
    int cy = probe_coord.y % 2;
    // Checkerboard-Helligkeit über Probe-Index
    bool checker = true;
    //checker = cx == cy;
    float bright = checker ? 1.0 : 0.6;

    // Ray-Index innerhalb der Probe -> leichte Tönung
    float ray_t = (float(ray) + 0.5) / float(n_rays); // 0..1
    float ray_dim = mix(1.0, 0.4, ray_t);                 // links heller, rechts dunkler

    vec3 col = cascadeColor(c) * bright * ray_dim;
    imageStore(u_output, px, vec4(col, 1.0));
}