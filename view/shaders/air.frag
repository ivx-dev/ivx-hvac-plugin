#version 440
// Air as silk: threads that sway in a thin veil. Between them runs a second, slower sheet, so it has depth.
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix; float qt_Opacity;
    float phase; float strength; float seed;
    vec4 a01; vec4 a23; vec4 b01; vec4 b23;
    vec4 tint; vec4 glow;
};
float threads(float u, float v, float shift, float sway) {
    float sum = 0.0;
    for (int i = 0; i < 5; ++i) {
        float k = float(i);
        float at = 0.14 + 0.18 * k + sway * v * sin(v * (2.6 + 0.6 * k) - phase * (1.0 + 0.21 * k) + k * 1.9 + shift);
        float d = abs(u - at);
        float pulse = 0.5 + 0.5 * sin(v * 5.0 - phase * 2.4 + k * 2.3 + shift);
        sum += (0.60 * exp(-d * d * 4200.0) + 0.20 * exp(-d * d * 130.0)) * (0.30 + 0.70 * pulse);
    }
    return sum;
}
void main() {
    float u = uv.x, v = uv.y, s = seed * 6.2832;
    float a = threads(u, v, s, 0.12) + 0.35 * threads(1.0 - u, v, s + 2.6, 0.18);
    a += 0.13 * (0.6 + 0.4 * sin(u * 7.0 + v * 4.0 - phase * 1.6 + s));
    float side = min(u, 1.0 - u);
    a *= smoothstep(0.0, 0.16, side);
    float reach = mix(0.82, 1.0, strength);  // a stronger fan blows further
    a *= smoothstep(0.0, 0.14, v) * (1.0 - smoothstep(0.42, 1.0, v / reach)) * mix(0.72, 1.15, strength);
    a = clamp(a, 0.0, 1.0);
    fragColor = vec4(mix(tint.rgb, glow.rgb, a), 1.0) * a * qt_Opacity;
}
