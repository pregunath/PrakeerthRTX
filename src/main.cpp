// Launch interactive viewer
#include "gl_shader_display.h"
#include <iostream>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

/**
 * @author Prakeerth Regunath
 */

int main() {
#ifdef USE_VULKAN
    // On Windows, ask the user which mode to use
    #ifdef _WIN32
    int msgboxID = MessageBoxW(
        NULL,
        L"Select Renderer Mode:\n\nYES: Vulkan GPU Path Tracer (Real-time)\nNO: CPU Feature Demo Scene (Reference)",
        L"PrakeerthRTX Launcher",
        MB_YESNOCANCEL | MB_ICONQUESTION | MB_DEFBUTTON1
    );

    if (msgboxID == IDYES) {
        std::cout << "Starting Vulkan Path Tracer..." << std::endl;
        gl_shader_interactive_vulkan(960, 540, "PrakeerthRTX - Vulkan Path Tracer");
    } else if (msgboxID == IDNO) {
        std::cout << "Starting CPU Feature Demo..." << std::endl;
        gl_shader_run_feature_demo_scene(960, 50, "PrakeerthRTX - CPU Feature Demo");
    }
    // If Cancel, do nothing and exit
    #else
    // Non-Windows (Linux/Mac) - Default to Vulkan if compiled in
    std::cout << "Starting Vulkan Path Tracer..." << std::endl;
    gl_shader_interactive_vulkan(960, 540, "PrakeerthRTX - Vulkan Path Tracer");
    #endif

#else
    std::cout << "Starting CPU Feature Demo..." << std::endl;
    // CPU path tracer (Showcase Scene)
    gl_shader_run_feature_demo_scene(960, 50, "PrakeerthRTX - CPU Feature Demo");
#endif
    return 0;
}