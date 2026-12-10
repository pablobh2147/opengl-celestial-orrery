#version 330 core

// Screen-space selection outline built from the object-ID texture.
// A pixel is part of the outline when it does not belong to the target object
// but some pixel within `u_thickness` (a disc, in pixels) does.

out vec4 o_frag_color;

uniform usampler2D u_ids;  // RG32UI: (object id, primitive id)
uniform int u_target_id;
uniform int u_thickness;
uniform vec3 u_color;

void main() {
   ivec2 size = textureSize(u_ids, 0);
   ivec2 coord = ivec2(gl_FragCoord.xy);
   uint target = uint(u_target_id);

   if (texelFetch(u_ids, coord, 0).r == target) discard;

   int r = u_thickness;
   for (int y = -r; y <= r; ++y) {
      for (int x = -r; x <= r; ++x) {
         if (x * x + y * y > r * r) continue;

         ivec2 p = clamp(coord + ivec2(x, y), ivec2(0), size - 1);
         if (texelFetch(u_ids, p, 0).r == target) {
            o_frag_color = vec4(u_color, 1.0);
            return;
         }
      }
   }

   discard;
}
