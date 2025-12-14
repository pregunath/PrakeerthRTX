cmake_minimum_required(VERSION 3.16)
project(PrakeerthRTX VERSION 0.1.0)
#set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")

# Require C++17 for inline variables and std::clamp
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
## Vulkan SPIR-V build step will be added after target creation

include_directories(include)

file(GLOB_RECURSE SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_executable(PrakeerthRTX ${SOURCES})
find_package(OpenGL REQUIRED)
target_link_libraries(PrakeerthRTX PRIVATE ${OPENGL_gl_LIBRARY})

# Optional Vulkan SDK (compute path)
find_package(Vulkan QUIET)
if (Vulkan_FOUND)
	message(STATUS "Vulkan found: ${Vulkan_INCLUDE_DIRS}")
	target_link_libraries(PrakeerthRTX PRIVATE Vulkan::Vulkan)
	target_compile_definitions(PrakeerthRTX PRIVATE USE_VULKAN)

	find_program(GLSLC_EXECUTABLE NAMES glslc HINTS
		"$ENV{VULKAN_SDK}/Bin"
		"$ENV{VULKAN_SDK}/Bin64"
		"C:/VulkanSDK/1.4.328.1/Bin"
		"C:/VulkanSDK/1.4.328.1/Bin64"
	)
	if (GLSLC_EXECUTABLE)
		set(SPV_OUT ${CMAKE_CURRENT_BINARY_DIR}/resources/shaders/raytrace.spv)
		add_custom_command(
			OUTPUT ${SPV_OUT}
			COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/resources/shaders
			COMMAND ${GLSLC_EXECUTABLE} -x glsl --target-env=vulkan1.1 -O -fshader-stage=compute ${CMAKE_CURRENT_SOURCE_DIR}/resources/shaders/raytrace.comp -o ${SPV_OUT}
			DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/resources/shaders/raytrace.comp
			COMMENT "Compiling Vulkan compute shader to SPIR-V"
		)
		add_custom_target(vulkan_shaders DEPENDS ${SPV_OUT})
		add_dependencies(PrakeerthRTX vulkan_shaders)
		
		add_custom_command(TARGET PrakeerthRTX POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:PrakeerthRTX>/resources/shaders
			COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SPV_OUT} $<TARGET_FILE_DIR:PrakeerthRTX>/resources/shaders/raytrace.spv
			COMMENT "Copying raytrace.spv next to executable")
	endif()
endif()

# Install/Copy resources next to build output
add_custom_command(TARGET PrakeerthRTX POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory
					${CMAKE_CURRENT_SOURCE_DIR}/resources
					$<TARGET_FILE_DIR:PrakeerthRTX>/resources)
