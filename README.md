# Vulkan PBR

A minimal Vulkan renderer implementing a metallic-roughness (Cook-Torrance) PBR
pipeline: a procedurally generated UV sphere, shaded with GGX/Smith/Fresnel-Schlick
against albedo, tangent-space normal, and packed occlusion/roughness/metallic (ORM)
textures, lit by a single point light. Drag with the left mouse button to orbit,
scroll to zoom.

## Prerequisites

- [Vulkan SDK](https://vulkan.lunarg.com/sdk/home#windows) (provides headers, the
  loader, validation layers, and `glslangValidator` for shader compilation)
- Visual Studio 2022 (Build Tools or full IDE) with the Desktop C++ workload
- vcpkg is vendored in `./vcpkg` and already bootstrapped

## Build

```powershell
cmake --preset default
cmake --build --preset default
```

The executable and compiled shaders (`.spv`) land in `build/Debug/`.

## Run

```powershell
./build/Debug/VulkanPBR.exe
```

## Layout

- `src/VulkanApp.*` — instance/device/swapchain/pipeline/sync, the render loop
- `src/Mesh.h` — procedural UV sphere + vertex layout
- `src/Camera.h` — orbit camera
- `shaders/pbr.vert` / `shaders/pbr.frag` — PBR shading, compiled to SPIR-V at build time
