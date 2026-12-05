#version 450
layout(push_constant,std430) uniform Push { layout(offset=128) uvec4 data[8]; } pc;
layout(location=0) flat in uvec2 v;
layout(location=0) out uvec4 color;
void main(){color=uvec4(v,pc.data[int(gl_FragCoord.x)].zw);}
