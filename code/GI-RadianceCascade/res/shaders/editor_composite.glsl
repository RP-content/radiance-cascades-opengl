//shader compute
#version 450 core
layout(local_size_x = 16, local_size_y = 16) in;

// Textures:
layout (binding = 0) uniform sampler2D u_Texture;
layout (binding = 1) uniform usampler2D u_ID_Texture;
layout (binding = 2) uniform sampler2D u_EditorOverlay;
layout (binding = 3) uniform sampler2D u_AxisIndicator;

// Images:
layout (rgba8, binding = 0) uniform writeonly image2D viewImage;

// UBOs:
layout (std140, binding = 3) uniform CompositeParams
{
    vec4 channelMask;

    float exposure;
    float gamma;
    bool isID;
    bool isHDR;

    vec3 sColor;
    bool isStaticColor;

    bool isOverlay;
    bool isAxisIndicator;

    vec2 axis_offset;
};

vec3 Tonemap(vec3 color)
{
    // Reinhard
    color *= exposure;
    return color / (1.0 + color);
}

vec3 GammaCorrect(vec3 color)
{
    return pow(color, vec3(1.0 / gamma));
}

vec3 HSVtoRGB(vec3 c)
{
    vec3 rgb = clamp(abs(mod(c.x * 6.0 + vec3(0,4,2), 6.0) - 3.0) - 1.0,
                     0.0, 1.0);
    return c.z * mix(vec3(1.0), rgb, c.y);
}

vec3 IDToColor(uint id)
{
    float hue = fract(float(id) * 0.754877666);
    return HSVtoRGB(vec3(hue, 0.7, 1.0));
}

void main()
{
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size  = imageSize(viewImage);

    if (pixel.x >= size.x || pixel.y >= size.y)
    return;

    vec2 uv = (vec2(pixel) + 0.5) / vec2(size);

    vec3 color = vec3(0.0);
    float alpha = 1.0;

    if(isStaticColor){
        color = sColor;
    }
    else if(isID){
        uvec4 texel = texture(u_ID_Texture, uv);
        uint id = texel.r;

        if (id == 0u)
        {
            color = vec3(0.0);
        }
        else
        {
            color = IDToColor(id);
        }

    }else{
        vec4 lookup = texture(u_Texture, uv);
        color = lookup.rgb;
        alpha = lookup.a;
    }

    color *= channelMask.rgb;
    if(channelMask.a == 0){
        alpha = 1;
    }
    if (isHDR)
    {
        color = Tonemap(color);
        color = GammaCorrect(color);
    }

    if(isOverlay){
        vec4 editor = texture(u_EditorOverlay, uv);
        // Alpha-over: Editor-Elemente über PostProcess-Base
        color = mix(color, editor.rgb, editor.a);
    }

    if(isAxisIndicator){
        // Axis Indicator: untere linke Ecke [0..axis_offset]
        if (uv.x < axis_offset.x && uv.y < axis_offset.y)
        {
            vec2 axisUV  = vec2(uv.x / axis_offset.x, uv.y / axis_offset.y);
            vec4 axisCol = texture(u_AxisIndicator, axisUV);
            color = mix(color, axisCol.rgb, axisCol.a);
        }
    }


    imageStore(viewImage, pixel, vec4(color, alpha));
}
