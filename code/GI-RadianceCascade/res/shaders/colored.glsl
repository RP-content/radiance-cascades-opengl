//shader vertex
#version 450 core

layout(location = 0) in vec4 position;
layout(location = 1) in vec3 normal;
layout(location = 2) uniform vec3 color;

layout(location = 0) uniform mat4 u_Model;

layout(std140, binding = 0) uniform CameraData {
    mat4 u_ViewProjection;
    mat4 u_View;
    mat4 u_Projection;
};

out vec3 v_Normal;
out vec3 v_Color;

void main()
{
    gl_Position = u_ViewProjection * u_Model * position;

    mat3 normalMatrix = transpose(inverse(mat3(u_View * u_Model)));
    v_Normal = normalize(normalMatrix * normal);
    v_Color = color;
}

//shader fragment
#version 450 core

in vec3 v_Normal;
in vec3 v_Color;

// GBuffer Attachments
layout(location = 0) out vec4  o_Albedo;         // Attachment 0
layout(location = 1) out vec3  o_Normal;          // Attachment 1
layout(location = 2) out uint  o_ObjectID;        // Attachment 2 — Scene-Objekte
layout(location = 3) out uint  o_GizmoDepthID;    // Attachment 3 — Gizmos MIT Depth
layout(location = 4) out uint  o_GizmoNoDepthID;  // Attachment 4 — Gizmos OHNE Depth

uniform uint u_NodeID;    // SceneNode-ID (für Scene-Objekte)
uniform uint u_GizmoID;   // Kodierte Gizmo-Part-ID (0 = kein Gizmo)
uniform int  u_RenderLayer; // 0=Scene, 1=GizmoDepth, 2=GizmoNoDepth

void main()
{

    o_Albedo          = vec4(v_Color, 1.0);
    o_Normal          = normalize(v_Normal);
    o_ObjectID        = 0u;
    o_GizmoDepthID    = 0u;
    o_GizmoNoDepthID  = 0u;

    switch(u_RenderLayer){
        case 5:     // Editor-Gizmos MIT Depth (Kamera-Anzeige etc.)
            o_GizmoDepthID = u_GizmoID;
            break;
        case 6:     // Editor-Gizmos OHNE Depth (Transform-Gizmos)
            o_GizmoNoDepthID = u_GizmoID;
            break;
        default:
            o_ObjectID = u_NodeID;
            break;
    }

}
