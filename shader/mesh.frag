#version 330 core

#include "lighting.glsl"

const int SHADING_MODE_SOLID = 0;
const int SHADING_MODE_CHESS = 1;
const int SHADING_MODE_FLAT = 2;
const int SHADING_MODE_FLAT_COLORED = 3;
const int SHADING_MODE_GOURAUD = 4;
const int SHADING_MODE_PHONG = 5;
const int SHADING_MODE_TEXTURED = 6;
const int SHADING_MODE_TEXTURED_FLAT = 7;
const int SHADING_MODE_TEXTURED_GOURAUD = 8;

layout(location = 0) out vec4 o_frag_color;
layout(location = 1) out uvec2 o_element_id;

in vec3 v_frag_pos;
flat in vec3 v_flat_pos;  // not interpolated: same value for the whole triangle
in vec3 v_normal;
in vec3 v_gouraud_color;
in vec2 v_uv;

uniform vec3 u_object_color;
uniform int u_shading_mode;

uniform sampler2D u_texture;
uniform bool u_has_texture;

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

// Lit at one vertex with the face normal, so the whole triangle gets a single color
vec3 mode_flat_colored() {
   return lighting(v_flat_pos, get_face_normal(), u_material);
}

// Same as mode_flat_colored, but every object is made of the same white material
vec3 mode_flat() {
   vec3 emission = u_material.emission == vec3(0.0) ? vec3(0.0) : vec3(1.0);
   Material white = Material(vec3(0.2), vec3(0.8), vec3(0.2), emission, 32.0);
   return lighting(v_flat_pos, get_face_normal(), white);
}

vec3 mode_gouraud() {
   // Already lit in the vertex shader, the rasterizer interpolates the color
   return v_gouraud_color;
}

vec3 mode_phong() {
   return lighting(v_frag_pos, normalize(v_normal), u_material);
}

vec3 get_texture_color() {
   return u_has_texture ? texture(u_texture, v_uv).rgb : vec3(1.0);
}

vec3 mode_textured() {
   return u_has_texture ? get_texture_color() : mode_solid();
}

vec3 mode_textured_flat() {
   return mode_flat_colored() * get_texture_color();
}

vec3 mode_textured_gouraud() {
   return mode_gouraud() * get_texture_color();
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
      case SHADING_MODE_TEXTURED:
         result = mode_textured();
         break;
      case SHADING_MODE_TEXTURED_FLAT:
         result = mode_textured_flat();
         break;
      case SHADING_MODE_TEXTURED_GOURAUD:
         result = mode_textured_gouraud();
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