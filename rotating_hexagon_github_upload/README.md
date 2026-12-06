# LOWENDPCS — Rotating Hexagon Physics Simulation

A small C++17 and Raylib experiment: a ball moves under gravity inside a rotating regular hexagon. Because the boundary is moving, collisions are resolved in the moving wall's reference frame.

## Preview

This repository contains the runnable simulation source. The accompanying Short is a rendered presentation of the experiment.

## Requirements

- A C++17 compiler (GCC or Clang)
- [Raylib](https://www.raylib.com/) development library
- `pkg-config` (for the build command below)

## Build on Linux

From the directory containing `rotating_hexagon_raylib_v2.cpp`:

```bash
g++ -std=c++17 rotating_hexagon_raylib_v2.cpp -o rotating_hexagon \
  $(pkg-config --cflags --libs raylib)
```

Run it:

```bash
./rotating_hexagon
```

If `pkg-config` cannot find Raylib, install the Raylib development package for your distribution or configure the compiler/linker flags for your Raylib installation.

## Controls

- `SPACE` — pause or resume
- `R` — reset the ball and polygon rotation
- `ESC` — close the window

## Physics

The ball experiences constant downward acceleration. The hexagon rotates at constant angular velocity \(\omega\).

The velocity of a rotating wall at a contact point, measured relative to the hexagon's centre, is:

\[
\vec v_{wall}=\vec\omega\times\vec r
\]

In two dimensions this is:

```cpp
Vector2 wallVelocity = {-omega * r.y, omega * r.x};
```

Collision response is calculated relative to the wall:

```cpp
Vector2 relativeVelocity = ball.velocity - wallVelocity;
```

The inward normal component is reflected using the coefficient of restitution, then the wall velocity is added back. This matters because the wall itself is moving and can transfer energy to the ball.

The simulation is not an isolated energy-conserving system: gravity does work, the hexagon is externally driven at constant angular speed, and the restitution coefficient is below 1.

## Source

- `rotating_hexagon_raylib_v2.cpp` — complete Raylib implementation.

Built for the LOWENDPCS creative-coding and physics experiments series.
