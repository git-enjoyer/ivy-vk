#version 450
layout(push_constant,std430) uniform Push { layout(offset=128) uvec4 data[8]; } pc;
layout(location=0) flat out uvec2 v;
const vec2 corners[6]=vec2[6](vec2(0,0),vec2(1,0),vec2(0,1),vec2(0,1),vec2(1,0),vec2(1,1));
void main() {
    vec2 p=corners[gl_VertexIndex];
    gl_Position=vec4(2.0*(float(gl_InstanceIndex)+p.x)/8.0-1.0,2.0*p.y-1.0,0.0,1.0);
    v=pc.data[gl_InstanceIndex].xy;
}
