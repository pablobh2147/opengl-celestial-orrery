#version 330 core

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_color;
layout(location = 2) in float a_twinkle_speed;
layout(location = 3) in float a_twinkle_phase;
layout(location = 4) in float a_brightness;

uniform mat4 u_mvp;
uniform float u_time;

out vec3 v_color;

void main() {
   float twinkle = 0.7 + 0.3 * sin(u_time * a_twinkle_speed + a_twinkle_phase);

   v_color = a_color * a_brightness * twinkle;
   gl_Position = u_mvp * vec4(a_pos, 1.0);
}
