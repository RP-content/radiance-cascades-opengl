//shader vertex
#version 450 core

layout(location = 0) in vec3 a_Position;

layout(std140, binding = 0) uniform CameraUBO {
    mat4 u_ViewProjection;
    mat4 u_View;
    mat4 u_Projection;
};
layout(std140, binding = 1) uniform HoverState{
    uint u_hoveredId;
    uint u_hoveredGizmoId;
};

uniform mat4 u_Model;
uniform uint u_GizmoID;
uniform vec3  u_GizmoColor;
uniform float u_GizmoAlpha;

out vec4 col;
void main()
{
    gl_Position = u_ViewProjection * u_Model * vec4(a_Position, 1.0);
    col = vec4((u_hoveredGizmoId == u_GizmoID)
    ? mix(u_GizmoColor, vec3(1.0, 0.85, 0.1), 0.75)
    : u_GizmoColor, u_GizmoAlpha);
}

//shader fragment
#version 450 core

out vec4 FragColor;
in vec4 col;

void main()
{
    FragColor = col;
}
