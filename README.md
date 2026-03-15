# Software Renderer

A CPU-based 3D rendering engine written in C++ for Windows. Implements a custom graphics pipeline with software rasterization — no GPU APIs (OpenGL/Vulkan/DirectX).

## Features

- **Shading models** — Phong (ambient + diffuse + specular) and Lambert (ambient + diffuse), switchable at runtime
- **Texture mapping** — perspective-correct UV interpolation with bilinear sampling (STB image)
- **Shadow mapping** — 1024×1024 shadow map with 9-tap PCF soft shadows and bias to prevent acne
- **Z-buffering** — per-pixel depth testing for correct occlusion
- **Tile-based rendering** — screen divided into tiles rendered in parallel via a multi-threaded task system
- **OBJ model loading** — supports vertices, normals, texture coordinates
- **Scene configuration** — scenes defined in JSON (models, textures, positions)
- **Camera control** — yaw/pitch rotation, free movement
- **Custom math library** — vectors, matrices, transformations (no external dependencies)

## Screenshots


 ![](assets/img.png)
 ![](assets/img_1.png)
 ![](assets/img_2.png) 

## Tech Stack

- C++23
- Win32 GDI (pixel buffer display)
- STB image (texture loading)
- Google Test (unit tests)
- CMake

## Scene Setup

Scenes are configured via `configs/scene.json`. Each object specifies a model path, texture, and world position.
