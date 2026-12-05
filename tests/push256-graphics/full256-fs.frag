#version 450
layout(location=0) out uvec4 color;
layout(push_constant,std430) uniform Push { layout(offset=0) uvec4 data[16]; } pc;
uvec4 get_value(int i) {
 switch(i) {
 case 0: return pc.data[0];
 case 1: return pc.data[1];
 case 2: return pc.data[2];
 case 3: return pc.data[3];
 case 4: return pc.data[4];
 case 5: return pc.data[5];
 case 6: return pc.data[6];
 case 7: return pc.data[7];
 case 8: return pc.data[8];
 case 9: return pc.data[9];
 case 10: return pc.data[10];
 case 11: return pc.data[11];
 case 12: return pc.data[12];
 case 13: return pc.data[13];
 case 14: return pc.data[14];
 case 15: return pc.data[15];
 default: return uvec4(0xdeadc0deu);
 }
}
void main(){color=get_value(int(gl_FragCoord.x));}
