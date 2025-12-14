#ifndef GL_SHADER_DISPLAY_H
#define GL_SHADER_DISPLAY_H

#include <cstdint>
#include "camera.h"
#include "hittable.h"



// Open a Win32 + WGL window, initialize minimal modern-like pipeline by loading
// required GL functions at runtime, and display an RGB8 image via textured quad.
// Note: the input is assumed to be gamma-corrected sRGB bytes already.
// Returns when the user closes the window or presses ESC.
bool gl_shader_show_image(const uint8_t* image_rgb, int width, int height, const char* title = "PKRTX - Shader Display");

#if 1
// Opens an interactive window and lets you move the camera with WASD/QE and
// rotate view with right-mouse drag. Renders low-spp previews per update.
// - Modifies the passed `camera` (lookfrom/lookat) live.
// - Uses `preview_width` and `cam.aspect_ratio` to determine the render size.
// - Uses `preview_spp` samples per pixel per refresh for responsiveness.
bool gl_shader_interactive_pathtrace(camera& cam,
									 const hittable& world,
									 int preview_width = 800,
									 int preview_spp = 2,
									 const char* title = "PKRTX");

// Convenience: build a simple default scene + camera and run the interactive viewer.
bool gl_shader_run_default_pathtrace(int preview_width = 960, int preview_spp = 10, const char* title = "Ray Tracer");

// Feature Demo Scene: Demonstrates all requested CPU ray tracer capabilities
bool gl_shader_run_feature_demo_scene(int preview_width = 960, int preview_spp = 10, const char* title = "Feature Demo");

#ifdef USE_VULKAN
// Vulkan-backed interactive viewer: runs compute shader each frame
bool gl_shader_interactive_vulkan(int width, int height, const char* title = "Ray Tracer (Vulkan)");
#endif
#endif

#endif // GL_SHADER_DISPLAY_H
