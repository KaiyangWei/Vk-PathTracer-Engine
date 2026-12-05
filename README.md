# Vulkan Ray-Query Path-Tracing Prototype

An experimental Vulkan compute-shader path-tracing prototype written in C++ and GLSL.

This repository is an early learning prototype, not a production path tracer. It builds a simple procedural Cornell-box-like scene, creates bottom- and top-level acceleration structures, and uses Vulkan ray query from a compute shader to trace paths.

## What is present in the current source

- Vulkan 1.3 instance/device setup using GLFW and VkBootstrap.
- VMA-backed buffer and image allocation.
- Vertex/index buffers with buffer-device-address usage.
- BLAS and TLAS construction for a small procedural scene.
- A compute shader using `GL_EXT_ray_query` to query triangle intersections.
- A simple multi-bounce diffuse path loop with cosine-weighted hemisphere sampling.
- Progressive per-pixel accumulation and a basic tone-mapping step.

**Important terminology:** this prototype uses ray queries from a compute shader. It does not currently implement a shader binding table (SBT) or a `vkCmdTraceRaysKHR` ray-tracing pipeline. The README intentionally describes the code that is actually present.

## Current limitations

- The source is a compact prototype in a small number of files, with much of the Vulkan setup and rendering loop in `main.cpp`.
- Shader loading currently contains a machine-specific absolute path; it must be changed before the project can be built on another machine.
- A reproducible build script and complete setup instructions are not yet provided.
- Error handling and Vulkan resource cleanup are incomplete.
- The rendering model is intentionally simple and is not a complete physically based path tracer.
- The code has not been validated across a range of GPUs and drivers.

## AI assistance

Before presenting this repository as an independently authored implementation, review and disclose any AI-generated or adapted code. The repository should be treated as an experimental learning prototype until its build, ownership and implementation details have been independently reviewed.
