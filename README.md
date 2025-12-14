PrakeerthRTX - The Hybrid CPU/GPU Path Tracer

Coded by: Prakeerth Regunath

A high-performance, dual-mode rendering engine capable of both Real-Time GPU Path Tracing (via Vulkan Compute) and High-Fidelity CPU Rendering.

Features & Showcase

GPU Path Tracer (Vulkan)
The primary mode, designed for interactivity and speed.
- Real-Time Performance: Renders at interactive framerates (30-60+ FPS) using GLSL Compute Shaders.
- Interactive Camera: Fly through the scene in real-time using WASD and Mouse controls.
- Procedural Geometry (SDFs): Features complex Constructive Solid Geometry (CSG) sculptures and the "PKRTX" logo, ray-marched dynamically.
- Next Event Estimation (NEE): Explicitly samples light sources (LED strips, windows, neon objects) to drastically reduce noise.
- Advanced Scene:
    - Monitor Display: A virtual computer monitor displaying a texture (NeonCity.png).
    - Metallic Spheres: Gold and Silver spheres demonstrating perfect specular reflection.
    - Neon Art: Emissive geometry acting as light sources.
- Progressive Accumulation: Blends frames over time to produce a noise-free image when the camera is still.

CPU Path Tracer (Reference)
- Reference Implementation: A pure C++ implementation useful for verifying light transport logic.
- Mesh Loading: Supports loading .obj files (e.g., simple_cube.obj) with UV mapping.
- Motion Blur: Simulates temporal effects by sampling rays across a time interval.
- BVH Acceleration: Uses a Bounding Volume Hierarchy to speed up intersection tests for mesh geometry.
- High Precision: Uses double-precision floating point math (where applicable) for maximum accuracy.

Requirements

- OS: Windows 10/11
- GPU: Vulkan 1.1+ compatible graphics card.
- Software:
    - Vulkan SDK (https://vulkan.lunarg.com/) (Must be installed and in your PATH)
    - CMake 3.16+ Application (Not Visual Studio extension)
    - Visual Studio Code

Build and Run

This project uses CMake. It is highly recommended to build in Release mode, as Debug builds will be significantly slower for ray tracing.

1. Initial Setup (Generate Project)
Open a terminal in the project root and run:

Generate build files (if this is your first time opening the folder)
cmake -B build

2. Build
Compile the project in Release mode:

cmake --build build --config Release

3. Run
Run the executable:

.\build\Release\PrakeerthRTX.exe

On startup, a dialog box will appear asking you to choose between the Vulkan GPU Path Tracer (Yes) or the CPU Feature Demo (No).

4. Clean & Rebuild
If you want to clean and build, you can run the following:

cmake --build build --target clean --config Release
cmake --build build --config Release

5. Remove build Directory and build Again (Optional if you want to fresh restart)
cmake -E remove_directory build
cmake -B build

Camera and Movement Controls

When the application is running:

Key / Action : Function
W, A, S, D : Move Camera (Forward, Left, Back, Right)
Space : Move Up
Ctrl : Move Down
Arrow Keys : Look Around (Pitch/Yaw)
Right Mouse Button (Hold) : Mouse Look
Esc : Exit Application
