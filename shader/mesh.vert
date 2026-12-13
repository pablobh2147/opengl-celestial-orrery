#version 330 core

#include "lighting.glsl"

const int SHADING_MODE_GOURAUD = 4;
const int SHADING_MODE_TEXTURED_GOURAUD = 8;

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec2 a_uv;

uniform mat4 u_camera_mat;
uniform mat4 u_model_mat;

uniform int u_shading_mode;

out vec3 v_frag_pos;
flat out vec3 v_flat_pos;
out vec3 v_normal;
out vec3 v_gouraud_color;
out vec2 v_uv;

void main() {
   vec4 frag_pos = u_model_mat * vec4(a_pos, 1.0);

   v_frag_pos = frag_pos.xyz;
   v_flat_pos = frag_pos.xyz;
   v_normal = mat3(transpose(inverse(u_model_mat))) * a_normal;
   v_uv = a_uv;
   gl_Position = u_camera_mat * frag_pos;

   v_gouraud_color = vec3(0.0);
   if (u_shading_mode == SHADING_MODE_GOURAUD || u_shading_mode == SHADING_MODE_TEXTURED_GOURAUD) {
      v_gouraud_color = lighting(v_frag_pos, normalize(v_normal), u_material);
   }
}