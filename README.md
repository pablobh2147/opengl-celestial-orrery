# Celestial Orrery

A mechanical model of the solar system made with C++20 and OpenGL 3.3 core. It is the final project of the Computer Graphics course, and the contents of the practices are covered in other scenes.

<p align="center">
   <img src="docs/screenshot.png" alt="Screenshot of the celestial orrery scene.">
</p>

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
| `0` | Surface of revolution with its profile loaded from a PLY file (chess pawn) |

Each scene keeps its own camera, lights, materials and animation, which only advances while the scene is shown. Pressing the key of a scene, even the current one, clears its selection.

### Camera

| Input | Action |
|---|---|
| Drag with the left button | Rotate |
| `RIGHT` `LEFT` | Rotate horizontally |
| `UP` `DOWN` | Rotate vertically |
| Mouse wheel | Zoom |
| `C` | Perspective projection |
| `V` | Parallel projection |

### Orrery

The orrery has three degrees of freedom. The animation moves the three of them, and they can also be moved by holding these keys, even if it is stopped:

| Degree of freedom | Increase / decrease | Faster / slower |
|---|---|---|
| Turn of the planets around the column | `Q` / `W` | `E` / `R` |
| Height of the arms of the planets on the column (translation) | `S` / `D` | `T` / `Y` |
| Turn of the moons around their planets | `Z` / `X` | `U` / `I` |

The speed is the same for the animation and the keys, and it can go down to 0. The arms go back and forth between the two ends of the column.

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
| `F1` to `F7` | Show a shading mode, in fill mode |
| `Space` | Next shading mode |

The shading modes are only visible in fill mode. `Space` goes through all of them in this order:

1. Solid, without lighting (active at the start), `F1`
2. Chess, `F2`
3. Flat, with the same white material for every object
4. Flat, with the material of each object, `F3`
5. Gouraud, `F4`
6. Phong
7. Texture, without lighting, `F5`
8. Texture with flat shading, `F6`
9. Texture with Gouraud shading, `F7`

The chess board, the cylinder, the sphere, the sun, the planets and the Moon have a texture. In the last three modes, the other objects look the same as in modes 1, 4 and 5.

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
| `A` | Stop or resume the animation |
| `F9` | Reload the shaders |
| `Esc` | Exit |

## Documentation

[docs/scene_graph.pdf](docs/scene_graph.pdf) has the scene graph of the orrery. It is generated from `docs/scene_graph.md` with `docs/build.sh`.

## Credits

The textures of the sun, the planets and the Moon are from [Solar System Scope](https://www.solarsystemscope.com/textures/), under the [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) license.