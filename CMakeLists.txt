cmake_minimum_required(VERSION 3.20)
project(VulkanPBR CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Vulkan REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_path(STB_INCLUDE_DIRS "stb_truetype.h")

add_executable(VulkanPBR
    src/main.cpp
    src/VulkanApp.cpp
    src/stb_impl.cpp
)

target_link_libraries(VulkanPBR PRIVATE
    Vulkan::Vulkan
    glfw
    glm::glm
)

target_include_directories(VulkanPBR PRIVATE src ${STB_INCLUDE_DIRS})

# --- Shader compilation (GLSL -> SPIR-V) ---
find_program(GLSL_VALIDATOR
    NAMES glslangValidator
    HINTS ENV VULKAN_SDK
    PATH_SUFFIXES Bin Bin32
)

if(NOT GLSL_VALIDATOR)
    message(WARNING "glslangValidator not found (is VULKAN_SDK set?) - shaders will not be compiled automatically.")
endif()

file(GLOB SHADER_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/shaders/*.vert"
    "${CMAKE_SOURCE_DIR}/shaders/*.frag"
)

set(SPIRV_OUTPUT_DIR "${CMAKE_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY ${SPIRV_OUTPUT_DIR})

set(SPIRV_BINARY_FILES "")
foreach(SHADER ${SHADER_SOURCES})
    get_filename_component(SHADER_NAME ${SHADER} NAME)
    set(SPIRV_OUT "${SPIRV_OUTPUT_DIR}/${SHADER_NAME}.spv")
    add_custom_command(
        OUTPUT ${SPIRV_OUT}
        COMMAND ${GLSL_VALIDATOR} -V ${SHADER} -o ${SPIRV_OUT}
        DEPENDS ${SHADER}
        COMMENT "Compiling shader ${SHADER_NAME}"
    )
    list(APPEND SPIRV_BINARY_FILES ${SPIRV_OUT})
endforeach()

add_custom_target(Shaders DEPENDS ${SPIRV_BINARY_FILES})
add_dependencies(VulkanPBR Shaders)

add_custom_command(TARGET VulkanPBR POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${SPIRV_OUTPUT_DIR}
        $<TARGET_FILE_DIR:VulkanPBR>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:VulkanPBR>/assets
)
