// the fractal function will define B and d

#ifdef JULIA
float iter(in vec2 z_0, in vec2 c) {
#else
float iter(in vec2 c, in vec2 z_0) {
#endif
    vec2 z = z_0;
    float i = 0;
    for (; i < max_iter; i++) {
        z = func(z, c);
        #ifdef B
        if (lsq(z) > B) break;
        #endif
    }
    if (i == max_iter) return 0;
    #ifdef REMOVE_BANDING
    # ifdef d
    return i - log(log(lsq(z)) / log(B)) / log(d); 
    # else
    return i;
    # endif
    #else
    return i;
    #endif
}

void main() {
    vec2 p = (gl_FragCoord.xy - vec2(960.0, 600.0)) / 1920.0 * zoom + offset;
    float col = iter(p, C);

    color = getColor(col / float(max_iter));
    // color = vec4(1.0, 0.0, 0.0, 1.0);
}