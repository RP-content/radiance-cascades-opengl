//shader compute

struct SDFPrimitive2D {
    int   type;
    int   material_id;
    int   object_id;
    int   _pad;
    vec4  params;    // typ-spezifische Form-Parameter (Radien, Extents)
    mat4  invModel;  // nur Pose (Translation + Rotation), keine Skalierung
};

layout(std430, binding = 2) readonly buffer SDFScene2D {
    int          primitiveCount;
    SDFPrimitive primitives[];
};


struct HitResult2D {
    bool  hit;
    vec2  pos;
    vec2  normal;
    float t;
    int   object_id;
    int   material_id;
};

float sdCircle( vec2 p, float r )
{
    return length(p) - r;
}

float evalPrimitive2D(SDFPrimitive prim, vec3 p_world){
    vec3 p = (prim.invModel * vec4(p_world, 1.0)).xyz;
    // p ist jetzt im lokalen Raum – Primitive immer am Ursprung definiert
    if (prim.type == 0) return sdCircle(p, 1.0);   // Radius = 1 im lokalen Raum
    if (prim.type == 1) return sdSquare(p, vec2(1.0)); // Einheits-Box
}

float evalSceneSDF2D(vec2 p, out int oId) {
    float d = 1e9;
    oId = -1;
    for (int i = 0; i < primitiveCount; i++) {
        float di = evalPrimitive(primitives[i], p);
        if (di < d) { d = di; oId = i; }
    }
    return d;
}

vec2 calcNormal2D(vec2 p) {
    const float h = 0.001;
    const vec2 k = vec2(1.0, -1.0);
    int dummy;
    return normalize(
        k.xy * evalSceneSDF2D(p + k.xy * h, dummy) +
        k.yy * evalSceneSDF2D(p + k.yy * h, dummy) +
        k.yx * evalSceneSDF2D(p + k.yx * h, dummy) +
        k.xx * evalSceneSDF2D(p + k.xx * h, dummy)
    );
}

HitResult2D traceRay2D(vec2 origin, vec2 dir, float t_min, float t_max) {
    HitResult2D res;
    res.hit = false;
    float t = t_min;
    const int MAX_STEPS = 128;
    const float HIT_THRESHOLD = 0.001;

    for (int i = 0; i < MAX_STEPS && t < t_max; i++) {
        vec2 p = origin + t * dir;
        int hitId;
        float d = evalSceneSDF2D(p, hitId);

        if (d < HIT_THRESHOLD) {
            res.hit       = true;
            res.t         = t;
            res.pos       = p;
            res.normal    = calcNormal(p);
            res.object_id = primitives[hitId].object_id;
            res.material_id = primitives[hitId].material_id;
            return res;  // early exit
        }
        t += d;
    }
    return res;
}