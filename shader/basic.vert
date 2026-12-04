#version 330 core

const int SHADING_MODE_GOURAUD = 4;

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_albedo;
layout(location = 2) in vec3 a_normal;

uniform mat4 u_camera_mat;
uniform mat4 u_model_mat;

uniform vec3 light_pos;
uniform vec3 view_pos;
uniform vec3 light_color;
uniform float specular_strength;
uniform float ambient_strength;
uniform float shininess;
uniform vec3 object_color;
uniform int shading_mode;
const float u_ambient = 0.1;

out vec3 v_albedo;
out vec3 v_frag_pos;
out vec3 v_normal;
out vec3 v_gouraud_color;

// Same lighting as mode_phong in basic.frag, but evaluated once per vertex
vec3 gouraud_lighting(vec3 position, vec3 normal) {
   vec3 light_dir = normalize(light_pos - position);
   vec3 view_dir = normalize(view_pos - position);

   // Ambient
   vec3 ambient = ambient_strength * light_color;

   // Diffuse
   float diff = max(dot(normal, light_dir), u_ambient);
   vec3 diffuse = diff * light_color;

   // Specular
   vec3 reflect_dir = reflect(-light_dir, normal);
   float spec = pow(max(dot(view_dir, reflect_dir), 0.0), shininess);
   vec3 specular = specular_strength * spec * light_color;

   // Result
   return (ambient + diffuse + specular) * object_color;
}

void main() {
   vec4 frag_pos = u_model_mat * vec4(a_pos, 1.0);

   v_albedo = a_albedo;
   v_frag_pos = frag_pos.xyz;
   v_normal = mat3(transpose(inverse(u_model_mat))) * a_normal;
   gl_Position = u_camera_mat * frag_pos;

   v_gouraud_color = vec3(0.0);
   if (shading_mode == SHADING_MODE_GOURAUD) {
      v_gouraud_color = gouraud_lighting(v_frag_pos, normalize(v_normal));
   }
}