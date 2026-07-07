struct SDFPrimitive {
    int type;
    int material_id;
    int object_id;
    int _pad;
    vec4 params;    // typ-spezifische Form-Parameter (Radien, Extents)
    mat4 invModel;  // nur Pose (Translation + Rotation), keine Skalierung
};

struct SDFMaterial {
    vec4 albedo;
    float roughness;
    float metallic;
    float emissive;
    float _pad;
};

layout (std430, binding = 2) readonly buffer SDFScene {
    int primitiveCount;
    SDFPrimitive primitives[];
};

layout (std430, binding = 3) readonly buffer SDFMaterials {
    int materialcount;
    SDFMaterial materials[];
};

struct HitResult {
    bool hit;
    vec3 pos;
    vec3 normal;
    float t;
    int object_id;
    int material_id;
};

float sdSphere(vec3 p, float r)
{
    return length(p) - r;
}

float sdBox(vec3 p, vec3 b)
{
    vec3 q = abs(p) - b;
    return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0);
}

float evalPrimitive(SDFPrimitive prim, vec3 p_world) {
    vec3 p = (prim.invModel * vec4(p_world, 1.0)).xyz;
    // p ist jetzt im lokalen Raum – Primitive immer am Ursprung definiert
    if (prim.type == 0) return sdSphere(p, prim.params.x);   // Radius = 1 im lokalen Raum
    if (prim.type == 1) return sdBox(p, prim.params.xyz); // Einheits-Box
    return 1e9;
}

float evalSceneSDF(vec3 p, out int oId) {
    float d = 1e9;
    oId = -1;
    for (int i = 0; i < primitiveCount; i++) {
        float di = evalPrimitive(primitives[i], p);
        if (di < d) { d = di; oId = i; }
    }
    return d;
}


vec3 calcNormal(vec3 p) {
    const float h = 0.001;
    const vec2 k = vec2(1.0, -1.0);
    int dummy;
    return normalize(
        k.xyy * evalSceneSDF(p + k.xyy * h, dummy) +
        k.yyx * evalSceneSDF(p + k.yyx * h, dummy) +
        k.yxy * evalSceneSDF(p + k.yxy * h, dummy) +
        k.xxx * evalSceneSDF(p + k.xxx * h, dummy)
    );
}

HitResult traceRay(vec3 origin, vec3 dir, float t_min, float t_max) {
    HitResult res;
    res.hit = false;
    float t = t_min;
    const int MAX_STEPS = 128;
    const float HIT_THRESHOLD = 0.001;

    for (int i = 0; i < MAX_STEPS && t < t_max; i++) {
        vec3 p = origin + t * dir;
        int hitId;
        float d = evalSceneSDF(p, hitId);

        if (d < HIT_THRESHOLD) {
            res.hit = true;
            res.t = t;
            res.pos = p;
            res.normal = vec3(1,1,1);//calcNormal(p);
            res.object_id = primitives[hitId].object_id;
            res.material_id = primitives[hitId].material_id;
            return res;  // early exit
        }
        t += d;
    }
    return res;
}

