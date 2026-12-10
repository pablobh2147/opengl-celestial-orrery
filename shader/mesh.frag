#version 330 core

const int SHADING_MODE_SOLID = 0;
const int SHADING_MODE_CHESS = 1;
const int SHADING_MODE_FLAT = 2;
const int SHADING_MODE_FLAT_COLORED = 3;
const int SHADING_MODE_GOURAUD = 4;
const int SHADING_MODE_PHONG = 5;

layout(location = 0) out vec4 o_frag_color;
layout(location = 1) out uvec2 o_element_id;

in vec3 v_frag_pos;
in vec3 v_normal;
in vec3 v_gouraud_color;


uniform vec3 u_light_pos;
uniform vec3 u_view_pos;
uniform vec3 u_light_color;
uniform float u_specular_strength;
uniform float u_ambient_strength;
uniform float u_shininess;
uniform vec3 u_object_color;
uniform int u_shading_mode;
const float MIN_DIFFUSE = 0.1;
const vec3 SELECTED_TRIANGLE_COLOR = vec3(1.0, 1.0, 0.0);

uniform int u_selected_triangle;  // -1 = none

uniform int u_object_id;

vec3 get_face_normal() {
   return normalize(cross(dFdx(v_frag_pos), dFdy(v_frag_pos)));
}

vec3 mode_solid() {
   return u_object_color;
}

vec3 mode_chess() {
   return gl_PrimitiveID % 2 == 0 ? vec3(1.0, 1.0, 1.0) : vec3(0.0, 0.0, 0.0);
}

vec3 mode_flat() {
   vec3 normal = get_face_normal();
   float diff = max(dot(normal, normalize(u_light_pos - v_frag_pos)), MIN_DIFFUSE);
   return diff * u_light_color;
}

vec3 mode_flat_colored() {
   return mode_flat() * u_object_color;
}

vec3 mode_gouraud() {
   // Already lit in the vertex shader, the rasterizer interpolates the color
   return v_gouraud_color;
}

vec3 mode_phong() {
   // vec3 normal = get_face_normal();
   vec3 normal = normalize(v_normal);

   vec3 light_dir = normalize(u_light_pos - v_frag_pos);
   vec3 view_dir = normalize(u_view_pos - v_frag_pos);

   // Ambient
   vec3 ambient = u_ambient_strength * u_light_color;

   // Diffuse
   float diff = max(dot(normal, light_dir), MIN_DIFFUSE);
   vec3 diffuse = diff * u_light_color;

   // Specular
   vec3 reflect_dir = reflect(-light_dir, normal);
   float spec = pow(max(dot(view_dir, reflect_dir), 0.0), u_shininess);
   vec3 specular = u_specular_strength * spec * u_light_color;

   // Result
   return (ambient + diffuse + specular) * u_object_color;
}

void main() {
   vec3 result;

   if (gl_PrimitiveID == u_selected_triangle) {
      result = SELECTED_TRIANGLE_COLOR;
   } else {
      switch (u_shading_mode) {
      case SHADING_MODE_CHESS:
         result = mode_chess();
         break;
      case SHADING_MODE_FLAT:
         result = mode_flat();
         break;
      case SHADING_MODE_FLAT_COLORED:
         result = mode_flat_colored();
         break;
      case SHADING_MODE_GOURAUD:
         result = mode_gouraud();
         break;
      case SHADING_MODE_PHONG:
         result = mode_phong();
         break;
      case SHADING_MODE_SOLID:
      default:
         result = mode_solid();
         break;
      }
   }

   o_frag_color = vec4(result, 1.0);
   o_element_id = uvec2(uint(u_object_id), uint(gl_PrimitiveID));
}