#version 330 core

// Fullscreen triangle generated from gl_VertexID, no vertex buffer needed.
// Vertices (-1,-1), (3,-1), (-1,3) cover the whole [-1,1] clip square.
void main() {
   vec2 pos = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
   gl_Position = vec4(pos * 2.0 - 1.0, 0.0, 1.0);
}
