#version 440
// A ribbon between two cubic curves: x of the mesh goes across the stream, y along it (0 at the vent).
layout(location = 0) in vec4 qt_Vertex;
layout(location = 1) in vec2 qt_MultiTexCoord0;
layout(location = 0) out vec2 uv;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix; float qt_Opacity;
    float phase; float strength; float seed;
    vec4 a01; vec4 a23; vec4 b01; vec4 b23;
    vec4 tint; vec4 glow;
};
vec2 curve(vec4 p01, vec4 p23, float t) {
    float s = 1.0 - t;
    return s*s*s*p01.xy + 3.0*s*s*t*p01.zw + 3.0*s*t*t*p23.xy + t*t*t*p23.zw;
}
void main() {
    uv = qt_MultiTexCoord0;
    gl_Position = qt_Matrix * vec4(mix(curve(a01, a23, uv.y), curve(b01, b23, uv.y), uv.x), 0.0, 1.0);
}
