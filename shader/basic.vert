#version 330 core

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_albedo;
layout(location = 2) in vec3 a_normal;

uniform mat4 u_camera_mat;
uniform mat4 u_model_mat;

out vec3 v_albedo;
out vec3 v_normal;

void main() {
   gl_Position = u_camera_mat * u_model_mat * vec4(a_pos, 1.0);
   v_albedo = a_albedo;
   v_normal = vec3(u_model_mat * vec4(a_normal, 0.0));
}