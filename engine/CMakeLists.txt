cmake_minimum_required(VERSION 3.20)

# ==============================================================================
# Find Vulkan SDK
# ==============================================================================

find_package(Vulkan REQUIRED)

if(NOT Vulkan_FOUND)
	message(FATAL_ERROR "Vulkan SDK not found. Please install the Vulkan SDK and set VULKAN_SDK environment variable.")
endif()

message(STATUS "Vulkan SDK found: ${Vulkan_INCLUDE_DIR}")

# ==============================================================================
# NeutrinoEngine Shared Library
# ==============================================================================

add_library(NeutrinoEngine SHARED
	core/engine.cpp
	core/logger.cpp
	platform/window.cpp
	renderer/renderer_core.cpp
	renderer/renderer_utils.cpp
	renderer/renderer_pipelines.cpp
	renderer/renderer.cpp
	resources/memory_pool.cpp
)

# Header files
target_include_directories(NeutrinoEngine
	PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}/include
		${Vulkan_INCLUDE_DIR}
		${GLM_INCLUDE_DIR}
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}
)

# C++ Standard
target_compile_features(NeutrinoEngine PRIVATE cxx_std_20)

# Compiler-specific options (only for our library, not third-party)
if(MSVC)
	target_compile_options(NeutrinoEngine PRIVATE /W4 /permissive-)
else()
	target_compile_options(NeutrinoEngine PRIVATE -Wall -Wextra -Wpedantic)
	if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
		target_compile_options(NeutrinoEngine PRIVATE -Wthread-safety)
	endif()
endif()

# Link Vulkan library
target_link_libraries(NeutrinoEngine
	PRIVATE Vulkan::Vulkan
	PRIVATE glfw
)

# Vulkan RAII (C++) specific compiler definitions
target_compile_definitions(NeutrinoEngine
	PRIVATE
		VULKAN_HPP_NO_CONSTRUCTORS
		VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
)

# Platform-specific properties
if(WIN32)
	# Windows-specific DLL settings
	set_target_properties(NeutrinoEngine PROPERTIES
		WINDOWS_EXPORT_ALL_SYMBOLS ON
		SUFFIX ".dll"
	)
elseif(LINUX)
	# Linux-specific shared object settings
	set_target_properties(NeutrinoEngine PROPERTIES
		SUFFIX ".so"
		VERSION 1.0.0
		SOVERSION 1
	)
elseif(APPLE)
	# macOS-specific dylib settings
	set_target_properties(NeutrinoEngine PROPERTIES
		SUFFIX ".dylib"
		VERSION 1.0.0
	)
endif()

# ==============================================================================
# Slang shader compilation
# ===============================================================================

find_program(SLANGC_EXECUTABLE
	NAMES slangc slangc.exe
	HINTS
		"$ENV{VULKAN_SDK}/Bin"
		"$ENV{VULKAN_SDK}/bin"
)

if(NOT SLANGC_EXECUTABLE)
	message(FATAL_ERROR "slangc was not found. Install the Slang SDK or add slangc to PATH.")
endif()

set(SLANG_SHADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
file(GLOB SLANG_SHADER_SOURCES CONFIGURE_DEPENDS "${SLANG_SHADER_DIR}/*.slang")
set(SLANG_SHADER_ENTRYPOINT_SOURCES
	composite.slang
	forward_plus_cull.slang
	hrtf.slang
	imgui.slang
	lighting.slang
	pbr.slang
	pbr_android.slang
	pbr_full.slang
	physics.slang
	ray_query.slang
	texturedMesh.slang
)
set(SLANG_SHADER_OUTPUTS)
set(SLANG_SHADER_BUILD_DIR "${CMAKE_BINARY_DIR}/engine/shaders")
set(SLANG_SHADER_RUNTIME_DIR "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/engine/shaders")

foreach(shader_file IN LISTS SLANG_SHADER_ENTRYPOINT_SOURCES)
	get_filename_component(shader_name "${shader_file}" NAME_WE)
	set(shader_source "${SLANG_SHADER_DIR}/${shader_file}")
	set(shader_output "${SLANG_SHADER_DIR}/${shader_name}.spv")
	set(build_shader_output "${SLANG_SHADER_BUILD_DIR}/${shader_name}.spv")
	set(runtime_shader_output "${SLANG_SHADER_RUNTIME_DIR}/${shader_name}.spv")

	add_custom_command(
		OUTPUT "${shader_output}"
		COMMAND "${SLANGC_EXECUTABLE}"
			"${shader_source}"
			-target spirv
			"-I${SLANG_SHADER_DIR}"
			-o "${shader_output}"
		DEPENDS ${SLANG_SHADER_SOURCES}
		COMMENT "Compiling ${shader_file} to SPIR-V"
		VERBATIM
	)

	add_custom_command(
		OUTPUT "${build_shader_output}" "${runtime_shader_output}"
		COMMAND "${CMAKE_COMMAND}" -E make_directory "${SLANG_SHADER_BUILD_DIR}" "${SLANG_SHADER_RUNTIME_DIR}"
		COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${shader_output}" "${build_shader_output}"
		COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${shader_output}" "${runtime_shader_output}"
		DEPENDS "${shader_output}"
		COMMENT "Staging ${shader_name}.spv for runtime"
		VERBATIM
	)

	list(APPEND SLANG_SHADER_OUTPUTS "${build_shader_output}" "${runtime_shader_output}")
endforeach()

add_custom_target(NeutrinoShaders ALL DEPENDS ${SLANG_SHADER_OUTPUTS})
add_dependencies(NeutrinoEngine NeutrinoShaders)

message(STATUS "NeutrinoEngine library configured")
