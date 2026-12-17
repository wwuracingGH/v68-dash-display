#version 300 es

precision mediump float;

layout(location = 0) in vec3 i_pos;
layout(location = 1) in vec2 i_tex_cords;
layout(location = 2) in vec3 i_norm;
layout(location = 3) in vec3 i_tang;

uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 lightspace;
uniform vec2 tex_offset;

out vec2 tex_cords;
out mat3 TBN;
out vec3 frag_pos;
out vec4 frag_pos_ls;

void main(void) {
    gl_Position = mvp * vec4(i_pos, 1.0);

    vec3 T = mat3(transpose(inverse(matModel))) * i_tang;
    vec3 N = mat3(transpose(inverse(matModel))) * i_norm;
    
    T = normalize(T - dot(T, N) * N);
    vec3 B = cross(N, T);
    
    TBN = mat3(T, B, N);

    frag_pos = vec3(matModel * vec4(i_pos, 1.0));
    frag_pos_ls = lightspace * vec4(frag_pos, 1.0);
    
    tex_cords = i_tex_cords + tex_offset;
}