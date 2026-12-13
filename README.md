# Celestial Orrery

A mechanical model of the solar system made with C++20 and OpenGL 3.3 core. It is the final project of the Computer Graphics course, and the contents of the practices are covered in other scenes.

## Build and run

You need CMake 3.16 or newer, a C++20 compiler and OpenGL. The other libraries (GLFW, GLAD, GLM and stb_image) are included in `lib/`.

```bash
cmake -S . -B build
cmake --build build
./build/celestial_orrery
```

Run it from the root of the project, because the shaders, models and textures are loaded relative to the working directory.

## Controls

### Scenes

| Key | Shows |
|---|---|
| `1` | Tetrahedron |
| `2` | Cube |
| `3` | Cone |
| `4` | Cylinder |
| `5` | Sphere |
| `6` | PLY object (Beethoven) |
| `7` | Orrery, the hierarchical model (shown at the start) |
| `8` | Chess board with a texture |
| `9` | 4×4 grid of PLY objects |

Each scene keeps its own camera, lights and materials. Pressing the key of a scene, even the current one, clears its selection.

### Camera

| Input | Action |
|---|---|
| Drag with the left button | Rotate |
| `A` `D` or `←` `→` | Rotate horizontally |
| `W` `S` or `↑` `↓` | Rotate vertically |
| Mouse wheel | Zoom |
| `Q` / `E` | Zoom in / out |
| `C` | Perspective projection |
| `V` | Parallel projection |

### Selection

| Input | Action |
|---|---|
| Left click on an object | Select the object and the triangle under the cursor |

The selected object gets an outline and the camera rotates around it. The selected triangle is shown in yellow in fill mode. Clicking on the background clears the selection.

### Drawing modes

| Key | Action |
|---|---|
| `P` | Points |
| `L` | Lines |
| `F` | Fill |
| `Space` | Next shading mode |

The shading modes are only visible in fill mode, in this order:

1. Solid, without lighting (active at the start)
2. Chess
3. Flat, with the same white material for every object
4. Flat, with the material of each object
5. Gouraud
6. Phong
7. Texture, without lighting
8. Texture with flat shading
9. Texture with Gouraud shading

For now only the chess board has a texture. In the last three modes, the other objects look the same as in modes 1, 4 and 5.

### Lights and materials

| Key | Action |
|---|---|
| `J` | Turn the white light at infinity on or off |
| `K` | Turn the moving magenta light on or off |
| `M` | Next material: gold, ruby, emerald and back to the original |

`J` and `K` change the lights of the current scene. `M` changes the selected object, or all of them if nothing is selected. The sun always keeps its own material.

### Application

| Key | Action |
|---|---|
| `Enter` | Pause or resume the animation |
| `R` | Reload the shaders |
| `Esc` | Exit |
