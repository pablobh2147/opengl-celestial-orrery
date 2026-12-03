#version 330 core

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_albedo;

out vec3 v_albedo;

void main() {
   gl_Position = vec4(a_pos, 1.0);
   v_albedo = a_albedo;
}