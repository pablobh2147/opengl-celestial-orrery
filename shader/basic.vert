#version 330 core

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_albedo;
layout(location = 2) in vec3 a_normal;

uniform mat4 u_camera_mat;
uniform mat4 u_model_mat;

out vec3 v_albedo;
out vec3 v_frag_pos;
out vec3 v_normal;

void main() {
   vec4 frag_pos = u_model_mat * vec4(a_pos, 1.0);

   v_albedo = a_albedo;
   v_frag_pos = frag_pos.xyz;
   v_normal = mat3(transpose(inverse(u_model_mat))) * a_normal;
   gl_Position = u_camera_mat * frag_pos;

}