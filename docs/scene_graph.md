---
author: Pablo Bermejo Hernández
title: "Celestial Orrery: scene graph"
subtitle: "Hierarchical model of the final project of Computer Graphics"
geometry: "a4paper, margin=2cm"
fontsize: 11pt
mainfont: "DejaVu Sans"
mainfontoptions: "Scale=0.9"
colorlinks: true
header-includes:
  - \usepackage{float}
  - \floatplacement{figure}{H}
  - \usepackage{titling}
  - \setlength{\droptitle}{-2cm}
---

# The model

The orrery is a mechanical model of the solar system. The sun sits on a central column and each planet hangs from the column
by an arm. The moons hang from their planets in the same way, so the same group of parts is repeated at two levels.

Only two meshes are used, a sphere and a cylinder, instanced with different transformations. The model has 100 nodes below the
root: 67 of them draw a mesh and 33 only group and move others.

# Graph of one branch

![The sun, one planet and one moon. Blue: nodes without a mesh. Orange: nodes moved by the degrees of freedom. Green: nodes that draw a mesh.](scene_graph_module.pdf){height=10.5cm}

The longest path has 7 levels: root, sun hub, planet shaft, planet hub, moon shaft, moon hub and moon.

- **Shaft:** turns around the vertical axis of its parent. It holds everything that has to turn with it.
- **Hub:** the center of a body, at the end of its arm. It is a separate node from the body so that the scale of the sphere does not affect the moons.
- **Collar, arm and post:** the visible rods, which join the parent to the hub.

\newpage

# Transformations

Each node stores a translation $T$, a rotation $R$ and a scale $S$. Its matrix and the one that places it in the world are:

$$M_{local} = T \cdot R \cdot S \qquad\qquad M_{world} = M_{world}^{parent} \cdot M_{local}$$

The second product does the job of the matrix stack: each node receives the matrix of its parent, and passes its own to its children.

In the graph, $r$ is the radius of the orbit and $d$ is how far the arm is below the parent. With $R_p$ as the radius of the parent and
$k = 0, 1, 2\ldots$ as the position of the body among its siblings, so that their arms do not cross:

$$d = R_p \, (1.2 + 0.15 \, k)$$

The shaft goes down $d$ and the hub goes up $d$ again, so the moons stay in the plane of their planet, and the planets in the one of the sun when $h = 0$.

# Degrees of freedom

| Degree of freedom | Type | Node | Range | Keys | Speed |
|:-------------------------|:------------|:-------------|:---------------|:-------|:-------|
| $a$: turn of the planets | Rotation    | Planet shaft | No limit       | Q / W  | E / R  |
| $h$: height of the arms  | Translation | Planet shaft | $[-1.5,\, 0]$  | S / D  | T / Y  |
| $b$: turn of the moons   | Rotation    | Moon shaft   | No limit       | Z / X  | U / I  |

All the planets share $a$ and $h$, and all the moons share $b$. The angles of body $i$ are its initial angle plus the shared turn multiplied by its own speed $s_i$:

$$\theta_i = i + a \, s_i \qquad\qquad \varphi_i = i + b \, s_i$$

The planet shaft combines two animated transformations, as it turns around the column and slides along it at the same time.
The key A starts and stops the animation, which changes the three degrees of freedom. The height goes back and forth between its limits.

\newpage

# All the bodies

![Each arrow is a shaft with its collar, arm, hub and post.](scene_graph_bodies.pdf){height=8.5cm}