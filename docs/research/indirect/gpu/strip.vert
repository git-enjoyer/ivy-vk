#version 450
layout(location=0) flat out uint indexOut;
const vec2 corners[6] = vec2[6](vec2(0,0), vec2(1,0), vec2(0,1),
                                vec2(0,1), vec2(1,0), vec2(1,1));
void main() {
    vec2 p = corners[gl_VertexIndex];
    gl_Position = vec4((float(gl_InstanceIndex) + p.x) / 4.0 - 1.0, 2.0*p.y - 1.0, 0, 1);
    indexOut = uint(gl_InstanceIndex);
}
