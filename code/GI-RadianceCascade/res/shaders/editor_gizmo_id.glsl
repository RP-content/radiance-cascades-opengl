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

// Nur die benötigten GizmoID-Attachments beschreiben.
// Attachment 0-2 (Albedo/Normal/ObjectID) werden NICHT beschrieben —
// glDrawBuffers im Renderer steuert welche Attachments aktiv sind.
layout(location = 3) out uint  o_GizmoDepthID;    // Attachment 3 — Gizmos MIT Depth
layout(location = 4) out uint  o_GizmoNoDepthID;  // Attachment 4 — Gizmos OHNE Depth

uniform uint u_GizmoID;   // Kodierte Gizmo-Part-ID (0 = kein Gizmo)
uniform int  u_RenderLayer; // 0=Scene, 1=GizmoDepth, 2=GizmoNoDepth

void main()
{
    o_GizmoDepthID = u_RenderLayer == 5 ? u_GizmoID : 0;
    o_GizmoNoDepthID = u_RenderLayer == 6 ? u_GizmoID : 0;
}
