//shader compute
#version 450 core
#include <sdf.glsl>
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
    ivec2 px  = ivec2(gl_GlobalInvocationID.xy);
    ivec2 res = imageSize(u_output);
    if (any(greaterThanEqual(px, res))) return;

    int c;
    ivec2 probe_coord;
    int ray;
    getProbeFromLayoutCoord(px, c, probe_coord, ray);

    if (c == -1) {
        imageStore(u_output, px, vec4(0.00, 0.00, 0.0, 1.0));
        return;
    }
//    if (c == 1) {
//        imageStore(u_output, px, vec4(0.00, 1, 0.0, 1.0));
//        return;
//    }
    ivec2 gs = getCascadeGridSize(c);
    if(probe_coord.y >gs.y){
        imageStore(u_output, px, vec4(0.05, 0.05, 1, 1.0));
        return;
    }


    int n_rays = getRaysInCascade(c);
    vec3 world_pos = vec3(w_offset + probe_coord * getProbeSpacing(c), 0);
    vec3 dir    = vec3(getRayDirection(c, ray, n_rays), 0.0);

    // Intervall
    float t_min, t_max;
    getCascadeInterval(c, t_min, t_max);

    // Trace
    HitResult hit = traceRay(world_pos, dir, t_min, t_max);
    vec4 radiance = vec4(0.0, 0.0, 0.0, 0.0);

    if (hit.hit) {
        SDFMaterial mat = materials[hit.material_id];
        float interval_len = max(t_max - t_min, 1e-5);
        float t = clamp((hit.t - t_min) / interval_len, 1e-5, 1.0);
        radiance = vec4(mat.albedo.rgb * mat.emissive, t);
    }

    imageStore(u_output, px, radiance);
}