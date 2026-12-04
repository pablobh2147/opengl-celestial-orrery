#version 330 core

in vec3 v_albedo;
in vec3 v_frag_pos;
in vec3 v_normal;

out vec4 frag_color;

uniform vec3 light_pos;
uniform vec3 view_pos;
uniform vec3 light_color;
uniform float specular_strength;
uniform float ambient_strength;
uniform float shininess;
uniform vec3 object_color;
uniform int shading_mode;

void main() {
   // Flat shading: the face normal comes from the screen-space derivatives of the position
   // vec3 normal = normalize(cross(dFdx(v_frag_pos), dFdy(v_frag_pos)));

   vec3 result;

   if (shading_mode == 1) {
      vec3 normal = normalize(v_normal);
      vec3 light_dir = normalize(light_pos - v_frag_pos);
      vec3 view_dir = normalize(view_pos - v_frag_pos);

      // Ambient
      vec3 ambient = ambient_strength * light_color;

      // Diffuse
      float diff = max(dot(normal, light_dir), 0.0);
      vec3 diffuse = diff * light_color;

      // Specular
      vec3 reflect_dir = reflect(-light_dir, normal);
      float spec = pow(max(dot(view_dir, reflect_dir), 0.0), shininess);
      vec3 specular = specular_strength * spec * light_color;
      
      // Result
      result = (ambient + diffuse + specular) * object_color;
   } else {
      result = object_color;
   }

   frag_color = vec4(result, 1.0);
}