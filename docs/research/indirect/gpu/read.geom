#version 450
#extension GL_GOOGLE_include_directive : require
#include "fetch.glsl"
layout(triangles) in;
layout(triangle_strip, max_vertices=3) out;
layout(location=0) flat in uint indexIn[];
layout(location=0) flat out uvec4 dataOut;
void main() {
    uvec4 v = fetchWord(indexIn[0]);
    for (int i = 0; i < 3; ++i) {
        gl_Position = gl_in[i].gl_Position;
        dataOut = v;
        EmitVertex();
    }
    EndPrimitive();
}
