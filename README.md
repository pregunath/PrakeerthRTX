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



Project Structure

PrakeerthRTX/
├── build/
│   ├── CMakeFiles/
│   │   ├── 4.1.1/
│   │   │   ├── CompilerIdC/
│   │   │   │   ├── Debug/
│   │   │   │   │   ├── CMakeCCompilerId.obj
│   │   │   │   │   └── CompilerIdC.exe.recipe
│   │   │   │   ├── CMakeCCompilerId.c
│   │   │   │   ├── CompilerIdC.exe
│   │   │   │   └── CompilerIdC.vcxproj
│   │   │   ├── CompilerIdCXX/
│   │   │   │   ├── Debug/
│   │   │   │   │   ├── CMakeCXXCompilerId.obj
│   │   │   │   │   └── CompilerIdCXX.exe.recipe
│   │   │   │   ├── CMakeCXXCompilerId.cpp
│   │   │   │   ├── CompilerIdCXX.exe
│   │   │   │   └── CompilerIdCXX.vcxproj
│   │   │   ├── CMakeCCompiler.cmake
│   │   │   ├── CMakeCXXCompiler.cmake
│   │   │   ├── CMakeDetermineCompilerABI_C.bin
│   │   │   ├── CMakeDetermineCompilerABI_CXX.bin
│   │   │   ├── CMakeRCCompiler.cmake
│   │   │   ├── CMakeSystem.cmake
│   │   │   ├── VCTargetsPath.txt
│   │   │   └── VCTargetsPath.vcxproj
│   │   ├── 6f15e0acd8f52b10f1d245c29ac53261/
│   │   │   ├── generate.stamp.rule
│   │   │   └── vulkan_shaders.rule
│   │   ├── 754239cbd89f50b37340e1f2c480b49e/
│   │   │   └── raytrace.spv.rule
│   │   ├── cmake.check_cache
│   │   ├── CMakeConfigureLog.yaml
│   │   ├── generate.stamp.depend
│   │   ├── generate.stamp.list
│   │   ├── InstallScripts.json
│   │   └── TargetDirectories.txt
│   ├── PrakeerthRTX.dir/
│   │   ├── Debug/
│   │   │   ├── PrakeerthRTX.Build.CppClean.log
│   │   │   ├── PrakeerthRTX.exe.recipe
│   │   │   └── PrakeerthRTX.vcxproj.FileListAbsolute.txt
│   │   └── Release/
│   │       ├── PrakeerthRTX.Build.CppClean.log
│   │       ├── PrakeerthRTX.exe.recipe
│   │       └── PrakeerthRTX.vcxproj.FileListAbsolute.txt
│   ├── Release/
│   │   └── resources/
│   │       ├── models/
│   │       │   └── simple_cube.obj
│   │       ├── shaders/
│   │       │   ├── raytrace.comp
│   │       │   ├── raytrace.spv
│   │       │   ├── testing.fs
│   │       │   └── testing.vs
│   │       ├── cube.obj
│   │       ├── earthmap.jpg
│   │       ├── field-with-purple-clouds.jpg
│   │       └── NeonCity.png
│   ├── x64/
│   │   ├── Debug/
│   │   │   ├── ALL_BUILD/
│   │   │   │   ├── ALL_BUILD.tlog/
│   │   │   │   │   ├── ALL_BUILD.lastbuildstate
│   │   │   │   │   ├── CustomBuild.command.1.tlog
│   │   │   │   │   ├── CustomBuild.read.1.tlog
│   │   │   │   │   └── CustomBuild.write.1.tlog
│   │   │   │   └── ALL_BUILD.recipe
│   │   │   ├── vulkan_shaders/
│   │   │   │   ├── vulkan_shaders.Build.CppClean.log
│   │   │   │   ├── vulkan_shaders.recipe
│   │   │   │   └── vulkan_shaders.vcxproj.FileListAbsolute.txt
│   │   │   └── ZERO_CHECK/
│   │   │       ├── ZERO_CHECK.Build.CppClean.log
│   │   │       ├── ZERO_CHECK.recipe
│   │   │       └── ZERO_CHECK.vcxproj.FileListAbsolute.txt
│   │   └── Release/
│   │       ├── ALL_BUILD/
│   │       │   ├── ALL_BUILD.tlog/
│   │       │   │   ├── ALL_BUILD.lastbuildstate
│   │       │   │   ├── CustomBuild.command.1.tlog
│   │       │   │   ├── CustomBuild.read.1.tlog
│   │       │   │   └── CustomBuild.write.1.tlog
│   │       │   └── ALL_BUILD.recipe
│   │       ├── vulkan_shaders/
│   │       │   ├── vulkan_shaders.Build.CppClean.log
│   │       │   ├── vulkan_shaders.recipe
│   │       │   └── vulkan_shaders.vcxproj.FileListAbsolute.txt
│   │       └── ZERO_CHECK/
│   │           ├── ZERO_CHECK.Build.CppClean.log
│   │           ├── ZERO_CHECK.recipe
│   │           └── ZERO_CHECK.vcxproj.FileListAbsolute.txt
│   ├── ALL_BUILD.vcxproj
│   ├── ALL_BUILD.vcxproj.filters
│   ├── cmake_install.cmake
│   ├── CMakeCache.txt
│   ├── PrakeerthRTX.sln
│   ├── PrakeerthRTX.vcxproj
│   ├── PrakeerthRTX.vcxproj.filters
│   ├── vulkan_shaders.vcxproj
│   ├── vulkan_shaders.vcxproj.filters
│   ├── ZERO_CHECK.vcxproj
│   └── ZERO_CHECK.vcxproj.filters
├── resources/
│   ├── models/
│   │   └── simple_cube.obj
│   ├── shaders/
│   │   ├── raytrace.comp
│   │   ├── testing.fs
│   │   └── testing.vs
│   ├── cube.obj
│   ├── earthmap.jpg
│   ├── field-with-purple-clouds.jpg
│   └── NeonCity.png
├── src/
│   ├── aabb.h
│   ├── bvh.h
│   ├── camera.h
│   ├── checker_texture.h
│   ├── color.h
│   ├── constant_medium.h
│   ├── cube_map.h
│   ├── cylinder.h
│   ├── gl_shader_display_win32.cpp
│   ├── gl_shader_display.h
│   ├── hittable_list.h
│   ├── hittable.h
│   ├── image_texture.h
│   ├── interval.h
│   ├── main.cpp
│   ├── material.h
│   ├── moving_sphere.h
│   ├── obj_loader.h
│   ├── path_tracing.h
│   ├── perlin.h
│   ├── quad.h
│   ├── quadric.h
│   ├── ray.h
│   ├── spectrum.h
│   ├── sphere.h
│   ├── stb_image.h
│   ├── stb_implementation.cpp
│   ├── supportheader.h
│   ├── texture.h
│   ├── triangle.h
│   ├── vec3.h
│   ├── vk_raytracer.cpp
│   └── vk_raytracer.h
├── CMakeLists.txt
└── README.md

