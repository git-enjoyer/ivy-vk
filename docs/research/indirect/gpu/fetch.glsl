layout(push_constant, std430) uniform Push { uvec4 data[8]; } pc;
uvec4 fetchWord(uint i) {
#ifdef CONTROL
    switch (i) {
    case 0u: return pc.data[0];
    case 1u: return pc.data[1];
    case 2u: return pc.data[2];
    case 3u: return pc.data[3];
    case 4u: return pc.data[4];
    case 5u: return pc.data[5];
    case 6u: return pc.data[6];
    default: return pc.data[7];
    }
#else
    return pc.data[i];
#endif
}
