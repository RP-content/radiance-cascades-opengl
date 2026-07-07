//shader compute
#version 450 core
#define USE_CASCADE_ATLAS
#include <RC2D_util.glsl>
layout (local_size_x = 16, local_size_y = 16) in;

layout (location = 0) uniform int cascade;
// Textures: 0–7
// Images: 8–15
#ifndef R_ATLAS
#define R_ATLAS
layout (rgba16f, binding = 0) uniform restrict readonly image2D r_cascadeAtlas;
#endif
layout (rgba16f, binding = 1) uniform restrict writeonly image2D w_cascadeAtlas;
layout (rgba16f, binding = 2) uniform writeonly image2D outRadiance;
// UBOs: 16-23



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
    ivec2 screen_px = ivec2(gl_GlobalInvocationID.xy);
    ivec2 out_size;
    if (cascade == -1) {
        out_size = imageSize(outRadiance);
    } else {
        out_size = imageSize(w_cascadeAtlas);
    }

    if (any(greaterThanEqual(screen_px, out_size))) return;

    if (cascade == -1) {
        // Integration über alle Strahlen der Kaskade 0
        vec3 total_irradiance = vec3(0.0);
        for (int r = 0; r < c0_ray_count; r++) {
            total_irradiance += imageLoad(r_cascadeAtlas,getLayoutPxFromGridCoord(0, screen_px, r)).rgb;
        }
        vec3 total_radiance = (total_irradiance / c0_ray_count);
        imageStore(outRadiance, screen_px, vec4(total_radiance, 1.0));

    } else {
        ivec4 rect = getCascadeRect(cascade);
        if (any(greaterThanEqual(screen_px, rect.zw))) return;
        bool demo = false;

        if (imageLoad(r_cascadeAtlas,rect.xy + screen_px).a > 0 && !demo) {
            //imageStore(w_cascadeAtlas, rect.xy + screen_px, vec4(1,0,0,1));
            return;
        }

        int s_probe = screen_px.y * rect.z + screen_px.x;


        ivec2 probe;
        int ray;
        deserializeProbe(cascade, s_probe, probe, ray);

        if(demo && cascade >= 7 && ray ==41){
            ivec2 dims = getCascadeGridSize(cascade);
            imageStore(w_cascadeAtlas, rect.xy + screen_px, vec4(float(probe.x)/float(dims.x),float(probe.y)/float(dims.y),0, 1));
            return;
        }


        vec3 total_radiance = vec3(0.0);
        for (int r = int(ray * ray_factor); r < (ray + 1) * ray_factor; r++) {
            #ifndef BLUR
            vec4 rad = sampleCascadeInterpolated_image(cascade+1, getProbePosFromCoord(cascade, probe), r);
            #endif
            #ifdef BLUR
            vec4 rad = sampleCascadeBlurred(cascade+1, getProbePosFromCoord(cascade, probe), r);
            #endif
            total_radiance += rad.rgb;
        }
        /*
        if(length(total_radiance)>0){
            imageStore(w_cascadeAtlas, rect.xy + screen_px, vec4(0,1,0,1));
            return;
        }else{
            imageStore(w_cascadeAtlas, rect.xy + screen_px, vec4(total_radiance,1));
            return;
        }*/

        total_radiance = total_radiance / float(ray_factor);
        imageStore(w_cascadeAtlas, rect.xy + screen_px, vec4(total_radiance, 1));
    }
}