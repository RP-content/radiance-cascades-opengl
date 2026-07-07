//shader vertex
#version 450 core

layout(location = 0) in vec3 a_Position;

out vec2 v_UV;

void main()
{
    v_UV        = a_Position.xy * 0.5 + 0.5;
    gl_Position = vec4(a_Position.xy, 0.0, 1.0);
}

//shader fragment
#version 450 core

in  vec2 v_UV;
out vec4 FragColor;

uniform sampler2D u_Mask;        // R8: 0.0=vorne, 0.5=verdeckt, 1.0=leer
uniform vec2      u_TexelSize;
uniform float     u_PixelOffset;
uniform vec4      u_Color;

// Ist an diesem UV ein Objekt (vorne oder verdeckt)?
float isSolid(float v) { return step(v, 0.75); }

// Ist das Objekt an diesem UV verdeckt?
float isOccluded(float v) { return step(0.25, v) * step(v, 0.75); }

void main()
{
    float center = texture(u_Mask, v_UV).r;

    vec2 off = u_TexelSize * u_PixelOffset;

    // 8 Samples: 4 axial + 4 diagonal
    float s0 = texture(u_Mask, v_UV + vec2( off.x,    0.0)).r;
    float s1 = texture(u_Mask, v_UV + vec2(-off.x,    0.0)).r;
    float s2 = texture(u_Mask, v_UV + vec2(   0.0,  off.y)).r;
    float s3 = texture(u_Mask, v_UV + vec2(   0.0, -off.y)).r;
    float s4 = texture(u_Mask, v_UV + vec2( off.x,  off.y)).r;
    float s5 = texture(u_Mask, v_UV + vec2(-off.x,  off.y)).r;
    float s6 = texture(u_Mask, v_UV + vec2( off.x, -off.y)).r;
    float s7 = texture(u_Mask, v_UV + vec2(-off.x, -off.y)).r;

    // Outline-Ring: Nachbar ist Objekt, Center ist kein Objekt
    float maxSolid  = max(max(max(isSolid(s0), isSolid(s1)),
                              max(isSolid(s2), isSolid(s3))),
                          max(max(isSolid(s4), isSolid(s5)),
                              max(isSolid(s6), isSolid(s7))));
    float outlineMask = clamp(maxSolid - isSolid(center), 0.0, 1.0);

    // Occlusion: wenn der nächste sichtbare Nachbar verdeckt ist → halbes Alpha
    // Wir nehmen den Nachbar mit dem kleinsten (= nächsten) isSolid-Wert
    // der noch solid ist. Einfacher: max der isOccluded-Werte unter den Nachbarn.
    float maxOccluded = min(min(max(isOccluded(s0), isOccluded(s1)),
                                max(isOccluded(s2), isOccluded(s3))),
                            min(max(isOccluded(s4), isOccluded(s5)),
                                max(isOccluded(s6), isOccluded(s7))));

    // Wenn alle sichtbaren Nachbarn verdeckt sind → occluded
    // Wenn mindestens einer vorne ist → nicht occluded
    float anyVisible = maxSolid - maxOccluded; // >0 wenn mind. 1 Nachbar vorne
    float occlusionAlpha = (anyVisible > 0.0) ? 1.0 : 0.4;

    float alpha = u_Color.a * occlusionAlpha * outlineMask;
    FragColor = vec4(u_Color.rgb, alpha);
}

