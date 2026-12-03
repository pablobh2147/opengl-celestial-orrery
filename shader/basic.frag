#version 330 core

in vec3 v_albedo;

out vec4 frag_color;

void main() {
   frag_color = vec4(v_albedo, 1.0);
}