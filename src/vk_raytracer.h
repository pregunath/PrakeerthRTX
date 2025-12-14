#pragma once
#ifdef USE_VULKAN
#include <vector>
#include <cstdint>

// Minimal interface: run a Vulkan compute shader to fill an RGBA8 image.
// Returns RGBA8 bytes of size width*height*4.
bool vk_run_raytrace(int width, int height,
					 const float cam_origin[3],
					 const float cam_lookat[3],
					 float cam_vfov_deg,
					 int frame_count,
					 int sample_count,
                     const unsigned char* tex_data, int tex_w, int tex_h,
                     const unsigned char* monitor_tex_data, int monitor_tex_w, int monitor_tex_h,
					 std::vector<uint8_t>& rgba_out);
#endif
