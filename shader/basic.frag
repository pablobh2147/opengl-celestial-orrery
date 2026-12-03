#version 330 core

in vec3 v_albedo;
in vec3 v_normal;

out vec4 frag_color;

const vec3 light_dir = vec3(0.0, -1.0, 0.0);

void main() {
   float diffuse = max(dot(v_normal, -normalize(light_dir)), 0.1);
   frag_color = vec4(v_albedo * diffuse, 1.0);
}