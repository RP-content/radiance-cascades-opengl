#ifndef CASCADE_PARAMS_2D
#define CASCADE_PARAMS_2D
layout (std140, binding = 2) uniform CascadeParams
{
    int c0_px_spacing;
    int c0_ray_count;

    float spacing_factor;
    float ray_factor;

    int c_count;
    float t0;
    float px_size;
    float px_diag_size;

    ivec2 c0_dims;
    ivec2 c0_size;

    vec2 w_offset;
    vec2 _pad;
};
#endif


vec3 cascadeColor(int c) {
    if (c == 0) return vec3(0.37, 0.79, 0.65); // teal
    if (c == 1) return vec3(0.50, 0.47, 0.87); // purple
    if (c == 2) return vec3(0.94, 0.62, 0.15); // amber
    if (c == 3) return vec3(0.85, 0.35, 0.19); // coral
    if (c == 4) return vec3(0.83, 0.33, 0.49); // pink
    if (c == 5) return vec3(0.20, 0.60, 0.86); // blue
    if (c == 6) return vec3(0.40, 0.80, 0.30); // green
    if (c == 7) return vec3(0.95, 0.90, 0.25); // yellow
    if (c == 8) return vec3(0.70, 0.50, 0.20); // brown
    if (c == 9) return vec3(0.60, 0.60, 0.60); // mid gray
    return vec3(0.90, 0.90, 0.90); // fallback light gray
}

int getSpacingFactor(int c){
    return int(round(pow(spacing_factor, c)));
}

int getRayFactor(int c){
    return int(round(pow(ray_factor, c)));
}

/*
Worldspace spacing between Probes in Cascade c
*/
float getProbeSpacing(int c) {
    return c0_px_spacing * px_size * getSpacingFactor(c);
}

int getRaysInCascade(int c) {
    //int n_rays = c0_ray_count * (1 << c); 2er optimierung
    return c0_ray_count * getRayFactor(c);
}

ivec2 getCascadeGridSize(int c) {
    return c0_dims / getSpacingFactor(c);
}
/*
ivec4 getCascadeRect(int c) {
    if (c == 0) return ivec4(0, 0, W0, H0);

    int x_offset = W0;
    int current_w = W0 / 2;

    for (int i = 1; i < c; i++) {
        x_offset += current_w;
        current_w /= 2;
        if (current_w < 1) current_w = 1; // Untergrenze
    }

    return ivec4(x_offset, 0, current_w, H0);
}


c -> Cascade
W0 -> Width der Kaskade 0
H0 -> Height der Kaskade 0

output:
offset des ersten Pixels (x,y)
Dimensionen (z,w)
*/
//ivec4 getCascadeRect(int c)
//{
//    int W0 = c0_size.x;
//    int H0 = c0_size.y;
//    if (c == 0) return ivec4(0, 0, W0, H0);
//
//    float scale = pow(2.0, float(c - 1));
//    float x = (2.0 - (1.0 / scale)) * float(W0);
//    float w = float(W0) * pow(2.0, -float(c));
//
//    return ivec4(int(x), 0, int(w), H0);
//}
ivec4 getCascadeRect(int c)
{
    // Die tatsächliche Breite, die deine Daten brauchen:
    int data_width = getCascadeGridSize(c).x * getRaysInCascade(c);
    int H0 = c0_size.y;

    if (c == 0) return ivec4(0, 0, data_width, H0);

    float scale = pow(2.0, float(c));
    int h = int(float(H0) / scale);
    if (h < 1) h = 1;

    // Kaskaden vertikal untereinander anordnen
    int y_offset = int(float(H0) * (2.0 - (2.0 / scale)));

    return ivec4(0, y_offset, data_width, h);
}

bool isInRect(ivec2 pos, ivec4 rect){
    return pos.x >= rect.x && pos.x < rect.x + rect.z
        && pos.y >= rect.y && pos.y < rect.y + rect.w;
}

ivec2 getPosInRect(int n, int W)
{
    int x = n % W;
    int y = n / W;
    return ivec2(x, y);
}

#define NEW_LAYOUT

#ifdef NEW_LAYOUT
int serializeProbe(int c, ivec2 probe, int ray)
{
    ivec2 dims = getCascadeGridSize(c);

    // Layout:
    // Erst alle Probes für Ray0,
    // dann alle Probes für Ray1 usw.
    //
    // Horizontal wird über dims.x gewrappt.

    return probe.x
    + ray * dims.x
    + probe.y * dims.x * getRaysInCascade(c);
}

void deserializeProbe(int c, int s_probe, out ivec2 probe, out int ray)
{
    ivec2 dims = getCascadeGridSize(c);
    int raysPerCascade = getRaysInCascade(c);

    // X innerhalb der Probe-Zeile
    probe.x = s_probe % dims.x;

    // Welche Ray-Spalte?
    ray = (s_probe / dims.x) % raysPerCascade;

    // Welche Probe-Zeile?
    probe.y = s_probe / (dims.x * raysPerCascade);
}
#endif
#ifdef OLD_LAYOUT
int serializeProbe(int c, ivec2 probe, int ray) {
    return (probe.y * getCascadeGridSize(c).x + probe.x) * getRaysInCascade(c) + ray;
}

void deserializeProbe(int c, int s_probe, out ivec2 probe, out int ray){
    int raysPerCascade = getRaysInCascade(c);
    ivec4 rect = getCascadeRect(c);
    ivec2 dims = getCascadeGridSize(c);

    // 1. Den Strahl-Index extrahieren (der Restwert der Division)
    ray = s_probe % raysPerCascade;
    int serial = s_probe / raysPerCascade;
    probe = getPosInRect(serial,dims.x);
}
#endif

ivec2 getProbeGridCoordFromPos(int c, vec2 probe_pos) {
    return ivec2(floor((probe_pos - w_offset) / getProbeSpacing(c)));
}

vec2 getProbePosFromCoord(int c, ivec2 probe_coord){
    vec2 pos = w_offset;
    pos += probe_coord * getProbeSpacing(c);
    return pos;
}

ivec2 getLayoutPxFromGridCoord(int c, ivec2 probe_grid_coord, int ray) {
    int serialized_probe = serializeProbe(c, probe_grid_coord, ray);
    ivec4 rect = getCascadeRect(c);
    ivec2 coord_in_c = getPosInRect(serialized_probe, rect.z);
    return rect.xy + coord_in_c;
}

ivec2 getLayoutPxFromPos(int c, vec2 probe_pos, int ray) {
    ivec2 grid_coord = getProbeGridCoordFromPos(c, probe_pos);
    return getLayoutPxFromGridCoord(c, grid_coord, ray);
}

void getProbeFromLayoutCoord(ivec2 coord, out int c, out ivec2 probe_coord, out int ray){
    c = -1; // Default
    for (int cc = 0; cc < c_count; cc++) {
        ivec4 rect = getCascadeRect(cc);
        if (isInRect(coord, rect)) {
            c = cc;
            ivec2 local_coord = coord - rect.xy;
            int local_serial = local_coord.y * rect.z + local_coord.x;
            deserializeProbe(cc, local_serial, probe_coord, ray);
            return; // Gefunden
        }
    }
    // Wenn wir hier landen, hat kein Rechteck den Pixel geschluckt
    probe_coord = ivec2(-1);
    ray = -1;
}
/*
void getProbeFromLayoutCoord(ivec2 coord,out int c, out ivec2 probe_coord, out int ray){
    bool found = false;
    int cc = 0;
    do{
        ivec4 cascade_rect = getCascadeRect(cc);
        if(isInRect(coord, cascade_rect)){
            found = true;
            ivec2 local_coord = coord - cascade_rect.xy;
            int local_serial = local_coord.y * cascade_rect.z + local_coord.x;
            deserializeProbe(cc, local_serial, probe_coord, ray);
            c = cc;
        }
        cc++;
        if(cc>c_count){
            found = true;
            c = -1;
            probe_coord = ivec2(-1,-1);
            ray = -1;
        }
    }
    while (!found);
}
*/
vec2 getRayDirection(int c, int ray, int totalRays) {
    // + 0.5 zentriert den Strahl perfekt im Sektor, unabhängig von der Kaskade!
    float angle = (float(ray) + 0.5) * (2.0 * 3.14159265 / float(totalRays));
    return vec2(cos(angle), sin(angle));
}

/*
void getCascadeInterval(int c, out float t_min, out float t_max) {
    if (c==0){
        t_min = 0;
        t_max = t0;
        return;
    }
    float f = spacing_factor;
    float f_min = pow(f, float(c-1));

    t_min = t0 * f_min;
    t_max = t_min + t0 *;
}
*/


void getCascadeInterval(int c, out float t_min, out float t_max) {

    // Die Summe einer geometrischen Reihe (f^c - 1) / (f - 1)
    // Für spacing_factor = 2 vereinfacht sich das extrem.

    float f = spacing_factor;
    float f_c = pow(f, float(c));

    // t_min = t0 * (f^c - 1) / (f - 1)
    t_min = t0 * (f_c - 1.0) / (f - 1.0);

    // t_max = t_min + (Länge der aktuellen Kaskade)
    // t_max = t_min + t0 * f^c
    float overlap_multiplier = 1.0;
    t_max = t_min + t0 * f_c * overlap_multiplier;
}


vec4 sampleCascadeInterpolated(int c, vec2 world_pos, int ray, sampler2D atlas) {

    ivec2 p00 = getProbeGridCoordFromPos(c, world_pos);
    vec2 f = (world_pos - getProbePosFromCoord(c,p00)) / getProbeSpacing(c);

    // 4 Nachbarn (Grid-Koordinaten)
    ivec2 g00 = p00;
    ivec2 g10 = p00 + ivec2(1, 0);
    ivec2 g01 = p00 + ivec2(0, 1);
    ivec2 g11 = p00 + ivec2(1, 1);

    // Pixel-Positionen im Atlas berechnen
    // texelFetch nutzt ivec2, genau wie imageLoad
    vec4 v00 = texelFetch(atlas, getLayoutPxFromGridCoord(c, g00, ray), 0);
    vec4 v10 = texelFetch(atlas, getLayoutPxFromGridCoord(c, g10, ray), 0);
    vec4 v01 = texelFetch(atlas, getLayoutPxFromGridCoord(c, g01, ray), 0);
    vec4 v11 = texelFetch(atlas, getLayoutPxFromGridCoord(c, g11, ray), 0);

    return mix(mix(v00, v10, f.x), mix(v01, v11, f.x), f.y);
}


#ifdef USE_CASCADE_ATLAS

layout (rgba16f, binding = 0) uniform readonly image2D r_cascadeAtlas;
#define R_ATLAS

vec4 sampleCascadeInterpolated_image(int c, vec2 world_pos, int ray) {
    ivec2 gridSize = getCascadeGridSize(c);

    ivec2 p00 = getProbeGridCoordFromPos(c, world_pos);
    vec2 f = (world_pos - getProbePosFromCoord(c, p00)) / getProbeSpacing(c);

    ivec2 g00 = p00;
    ivec2 g10 = p00 + ivec2(1, 0);
    ivec2 g01 = p00 + ivec2(0, 1);
    ivec2 g11 = p00 + ivec2(1, 1);

    // f VOR dem clamp auf [0,1] clampen — nicht die Grid-Koordinaten blind clampen
    f = clamp(f, vec2(0.0), vec2(1.0));

    // Grid-Koordinaten clampen
    g00 = clamp(g00, ivec2(0), gridSize - 1);
    g10 = clamp(g10, ivec2(0), gridSize - 1);
    g01 = clamp(g01, ivec2(0), gridSize - 1);
    g11 = clamp(g11, ivec2(0), gridSize - 1);

    vec4 v00 = imageLoad(r_cascadeAtlas, getLayoutPxFromGridCoord(c, g00, ray));
    vec4 v10 = imageLoad(r_cascadeAtlas, getLayoutPxFromGridCoord(c, g10, ray));
    vec4 v01 = imageLoad(r_cascadeAtlas, getLayoutPxFromGridCoord(c, g01, ray));
    vec4 v11 = imageLoad(r_cascadeAtlas, getLayoutPxFromGridCoord(c, g11, ray));

    return mix(mix(v00, v10, f.x), mix(v01, v11, f.x), f.y);
}

vec4 sampleCascadeBlurred(int c, vec2 world_pos, int ray) {
    ivec2 gridSize = getCascadeGridSize(c);
    float spacing = getProbeSpacing(c);

    // Basis-Koordinate (Zentrum)
    ivec2 pBase = getProbeGridCoordFromPos(c, world_pos);
    // Lokaler Anteil für die bilineare Interpolation innerhalb der 4 Haupt-Probes
    vec2 f = clamp((world_pos - getProbePosFromCoord(c, pBase)) / spacing, 0.0, 1.0);

    vec4 accumulatedColor = vec4(0.0);
    float totalWeight = 0.0;

    // Radius definieren: 1 = 3x3 Probes, 2 = 5x5 Probes
    // Ein Radius von 1 glättet bereits stark über die Nachbar-Probes hinweg.
    const int RADIUS = 1;

    for (int y = -RADIUS; y <= RADIUS; y++) {
        for (int x = -RADIUS; x <= RADIUS; x++) {
            // Aktuelle Grid-Koordinate berechnen
            ivec2 gCoord = pBase + ivec2(x, y);

            // Clamp gegen die Grid-Grenzen
            ivec2 clampedCoord = clamp(gCoord, ivec2(0), gridSize - 1);

            // Sample aus dem Atlas
            vec4 val = imageLoad(r_cascadeAtlas, getLayoutPxFromGridCoord(c, clampedCoord, ray));

            // Gewichtung basierend auf der bilinearen Interpolation f
            // Wir berechnen das Gewicht für diesen spezifischen Tap im 4x4 oder 3x3 Feld
            float weightX = (x == 0) ? (1.0 - f.x) : ((x == 1) ? f.x : 0.0);
            float weightY = (y == 0) ? (1.0 - f.y) : ((y == 1) ? f.y : 0.0);

            // Falls RADIUS > 0, fügen wir eine einfache Box- oder Gauß-Komponente hinzu
            // Hier nutzen wir eine simple Distanz-Wichtung für den Blur
            float distWeight = 1.0 / (1.0 + length(vec2(x, y) - f));

            float finalWeight = distWeight;
            accumulatedColor += val * finalWeight;
            totalWeight += finalWeight;
        }
    }

    return accumulatedColor / max(totalWeight, 0.0001);
}
#endif