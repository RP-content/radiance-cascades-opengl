//shader vertex
#version 450 core

layout(location = 0) in vec3 aPos;

out vec2 v_TexCoords;

void main()
{
    v_TexCoords = aPos.xy * 0.5 + 0.5;
    gl_Position = vec4(aPos, 1.0);
}

//shader fragment
#version 450 core

in vec2 v_TexCoords;

uniform sampler2D u_Albedo;
uniform sampler2D u_Normal;

out vec4 FragColor;

void main()
{
    // Passthrough – später RC Lighting hier
    FragColor = texture(u_Albedo, v_TexCoords);
}