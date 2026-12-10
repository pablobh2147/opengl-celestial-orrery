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


uniform vec3 light_pos;
uniform vec3 view_pos;
uniform vec3 light_color;
uniform float specular_strength;
uniform float ambient_strength;
uniform float shininess;
uniform vec3 object_color;
uniform int shading_mode;
const float u_ambient = 0.1;
const vec3 SELECTED_TRIANGLE_COLOR = vec3(1.0, 1.0, 0.0);

uniform int u_selected_triangle;  // -1 = none

uniform int u_object_id;

vec3 get_face_normal() {
   return normalize(cross(dFdx(v_frag_pos), dFdy(v_frag_pos)));
}

vec3 mode_solid() {
   return object_color;
}

vec3 mode_chess() {
   return gl_PrimitiveID % 2 == 0 ? vec3(1.0, 1.0, 1.0) : vec3(0.0, 0.0, 0.0);
}

vec3 mode_flat() {
   vec3 normal = get_face_normal();
   float diff = max(dot(normal, normalize(light_pos - v_frag_pos)), u_ambient);
   return diff * light_color;
}

vec3 mode_flat_colored() {
   return mode_flat() * object_color;
}

vec3 mode_gouraud() {
   // Already lit in the vertex shader, the rasterizer interpolates the color
   return v_gouraud_color;
}

vec3 mode_phong() {
   // vec3 normal = get_face_normal();
   vec3 normal = normalize(v_normal);

   vec3 light_dir = normalize(light_pos - v_frag_pos);
   vec3 view_dir = normalize(view_pos - v_frag_pos);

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
   vec3 result;

   if (gl_PrimitiveID == u_selected_triangle) {
      result = SELECTED_TRIANGLE_COLOR;
   } else {
      switch (shading_mode) {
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