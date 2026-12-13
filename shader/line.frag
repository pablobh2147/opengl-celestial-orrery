#version 330 core

in vec3 v_color;

out vec4 o_frag_color;

void main() {
   o_frag_color = vec4(v_color, 1.0);
}
