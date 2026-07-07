//shader compute
#version 450 core
layout(local_size_x = 16, local_size_y = 16) in;
// Textures:
layout(binding = 0) uniform sampler2D gAlbedo;
layout(binding = 1) uniform sampler2D cascadeIrradiance;
// Images:
layout(rgba16f, binding = 0) uniform writeonly image2D outRadiance;

// UBOs:


void main()
{
    ivec2 screen_px = ivec2(gl_GlobalInvocationID.xy);
    ivec2 out_size  = imageSize(outRadiance);
    if (any(greaterThanEqual(screen_px, out_size))) return;

    vec2 uv = vec2(screen_px) / vec2(out_size);
    vec4 albedo = texelFetch(gAlbedo, screen_px, 0);
    vec3 light = texture(cascadeIrradiance, uv).rgb;
    vec3 color = mix(light, albedo.rgb * light, step(0.001, albedo.a));

    imageStore(outRadiance, screen_px, vec4(color, 1.0));
}