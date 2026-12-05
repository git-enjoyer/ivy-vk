#version 450
const vec2 corners[6] = vec2[6](vec2(0,0),vec2(1,0),vec2(0,1),vec2(0,1),vec2(1,0),vec2(1,1));
void main() {
 vec2 p=corners[gl_VertexIndex];
 gl_Position=vec4(2.0*(float(gl_InstanceIndex)+p.x)/16.0-1.0,2.0*p.y-1.0,0.0,1.0);
}
