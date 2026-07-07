//shader vertex
#version 450 core

layout(location = 0) in vec3 a_Position;

layout(std140, binding = 0) uniform CameraUBO {
    mat4 u_ViewProjection;
    mat4 u_View;
    mat4 u_Projection;
};

uniform mat4 u_Model;

void main()
{
    gl_Position = u_ViewProjection * u_Model * vec4(a_Position, 1.0);
}

//shader fragment
#version 450 core

// 0.0 = vorne (Pass 1, GL_LEQUAL), 0.5 = verdeckt (Pass 2, GL_GREATER)
uniform float u_MaskValue;

out float FragColor;

void main()
{
    FragColor = u_MaskValue;
}
