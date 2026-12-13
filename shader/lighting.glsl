// Phong reflection model, shared by the vertex (Gouraud) and fragment (flat, Phong) stages.

const int MAX_LIGHTS = 4;

struct Light {
   vec4 position;  // w = 0: at infinity, xyz is the direction towards the light
   vec3 color;
};

struct Material {
   vec3 ambient;
   vec3 diffuse;
   vec3 specular;
   vec3 emission;
   float shininess;
};

uniform Light u_lights[MAX_LIGHTS];
uniform int u_light_count;
uniform Material u_material;
uniform vec3 u_view_pos;

vec3 lighting(vec3 position, vec3 normal, Material material) {
   vec3 view_dir = normalize(u_view_pos - position);

   vec3 result = material.emission + material.ambient;

   for (int i = 0; i < u_light_count; ++i) {
      vec3 light_dir = normalize(u_lights[i].position.xyz - position * u_lights[i].position.w);

      float diff = dot(normal, light_dir);
      if (diff <= 0.0) continue;  // the light is behind the surface

      vec3 reflect_dir = reflect(-light_dir, normal);
      float spec = pow(max(dot(view_dir, reflect_dir), 0.0), material.shininess);

      result += u_lights[i].color * (material.diffuse * diff + material.specular * spec);
   }

   return result;
}
