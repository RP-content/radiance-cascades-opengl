//shader compute
#version 450 core

layout (local_size_x = 16, local_size_y = 16) in;

// Textures:
layout (binding = 0) uniform sampler2D lit;

// Images:
layout (rgba16f, binding = 0) uniform writeonly image2D u_output;

// UBOs:

void main()
{
    ivec2 px = ivec2(gl_GlobalInvocationID.xy);
    ivec2 res = imageSize(u_output);
    if (any(greaterThanEqual(px, res))) return;

    imageStore(u_output,px,texelFetch(lit,px,0));
}
