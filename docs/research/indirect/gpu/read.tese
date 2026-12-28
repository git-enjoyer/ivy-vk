#version 450
#extension GL_GOOGLE_include_directive : require
#include "fetch.glsl"
layout(triangles, equal_spacing, ccw) in;
layout(location=0) in uint indexIn[];
layout(location=0) flat out uvec4 dataOut;
void main() {
    gl_Position = gl_TessCoord.x * gl_in[0].gl_Position
                + gl_TessCoord.y * gl_in[1].gl_Position
                + gl_TessCoord.z * gl_in[2].gl_Position;
    dataOut = fetchWord(indexIn[0]);
}
