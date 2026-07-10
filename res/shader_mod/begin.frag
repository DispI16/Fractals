#version 460 core

in vec4 gl_FragCoord;

uniform vec2 offset;
uniform vec2 C;
uniform float zoom;
uniform int max_iter;

uniform sampler2D palette;

out vec4 color;

vec4 getColor(in float iter) {
    return texture(palette, vec2(iter, 0));
}

float lsq(in vec2 a) {
    return a.x * a.x + a.y * a.y;
}

