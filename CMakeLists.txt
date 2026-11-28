cmake_minimum_required(VERSION 3.20)

project(CourseAuxCourses)
# Plus tard, pour tinygltf v3 (code en C11) :
# project(inf707 C CXX)

add_subdirectory(./deps/glfw)
add_subdirectory(./deps/glm)
add_subdirectory(./deps/rapidjson)

# --- Jolt Physics ---
# Les options doivent venir AVANT add_subdirectory
set(USE_STATIC_MSVC_RUNTIME_LIBRARY OFF CACHE BOOL "" FORCE)
set(ENABLE_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
set(INTERPROCEDURAL_OPTIMIZATION OFF CACHE BOOL "" FORCE)
set(ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(JPH_USE_DX12 OFF CACHE BOOL "" FORCE)
set(JPH_USE_VK OFF CACHE BOOL "" FORCE)
set(JPH_USE_MTL OFF CACHE BOOL "" FORCE)
set(JPH_USE_CPU_COMPUTE OFF CACHE BOOL "" FORCE)
add_subdirectory(./deps/JoltPhysics/Build)

find_package(Vulkan REQUIRED)

list(APPEND SHADERS
	./shaders/hologram.frag
	./shaders/hologram.vert
    ./shaders/phong.frag
    ./shaders/phong.vert
    ./shaders/proj.frag
    ./shaders/proj.vert
    ./shaders/skydome.frag
    ./shaders/skydome.vert
    ./shaders/triangle.frag
    ./shaders/triangle.vert
    ./shaders/msdf.frag
    ./shaders/msdf.vert
	./shaders/container.frag
	./shaders/container.vert
)
set(SHADER_OUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shaders_out)
file(MAKE_DIRECTORY ${SHADER_OUT_DIR})

add_executable(CourseAuxCourses
	"src/graphics/Context.cpp"
	"src/graphics/Context.h"
	"./src/main.cpp"
	"src/graphics/Renderer.cpp"
	"src/graphics/Renderer.h"
	"./src/Scene.h"
	"src/graphics/StbImageImpl.cpp"
	"src/graphics/VulkanDef.h"
	"./src/scenes/HeightmapScene.h"
	"./src/scenes/HeightmapScene.cpp"
	"src/graphics/Vertex.hpp" 
	"src/inputs/InputHandler.h"
	"src/inputs/Key.h"
	"src/inputs/Key.cpp"
	"src/inputs/InputHandler.cpp"
	"src/camera/Camera.hpp"
	"src/camera/FlyCamera.hpp"
	"src/camera/OrbitCamera.hpp"
	"src/physics/Physics.h"
	"src/physics/Physics.cpp"
	"./src/graphics/tinyGLTFLoader.hpp"
	"src/graphics/tinyGLTFImpl.cpp"
	"./src/Transform.hpp"
	"src/graphics/VulkanResourceFactory.h"
	"src/graphics/RenderObjectTypes.hpp"
	"src/graphics/VulkanResourceFactory.cpp"
	"src/graphics/PipelineUtils.hpp"
	"src/graphics/RenderQueue.h" 
	"src/graphics/TextureManager.h" 
	"src/graphics/AssetManager.h"
	"src/graphics/AssetManager.cpp"
	"src/graphics/Culling.hpp"
	"src/graphics/Fustrum.hpp"
	"src/Info.h"
	"src/graphics/ui/Glyph.h"
    "src/graphics/ui/Font.h"
    "src/graphics/ui/Font.cpp"
    "src/graphics/ui/Text.h"
    "src/graphics/ui/Text.cpp"
    "src/graphics/ui/UIElement.h"
    "src/graphics/ui/UIRenderer.h"
    "src/graphics/ui/UIRenderer.cpp"	
    "src/graphics/ui/Container.cpp"	
    "src/graphics/ui/Container.h"	
    "src/graphics/ui/Color.h"
    "src/gameLogic/gameState/FSM.h"
    "src/gameLogic/gameState/FSM.cpp"
    "src/gameLogic/gameState/StateTransition.h"
    "src/gameLogic/gameState/State.h"
    "src/gameLogic/gameState/State/State.h"
    "src/gameLogic/gameState/State/PauseState.h"
	"src/gameLogic/GameTime.h"
	"src/gameLogic/gameState/State/InGameState.h"
	"src/gameLogic/gameState/State/RestartState.h"
	"src/gameLogic/gameState/State/FinishedState.h")
#    "./src/scenes/CubeScene.cpp"
#    "./src/scenes/CubeScene.h"
#    "./src/scenes/TriangleScene.cpp"
#    "./src/scenes/TriangleScene.h"

foreach(SHADER IN LISTS SHADERS)
	get_filename_component(FILENAME ${SHADER} NAME)
	add_custom_command(OUTPUT ${SHADER_OUT_DIR}/${FILENAME}.spv
		COMMAND ${Vulkan_GLSLC_EXECUTABLE} --target-env=vulkan1.3 ${CMAKE_CURRENT_SOURCE_DIR}/${SHADER} -o ${SHADER_OUT_DIR}/${FILENAME}.spv
		DEPENDS ${SHADER}
		COMMENT "Compiling ${FILENAME}")
	list(APPEND SPV_SHADERS ${SHADER_OUT_DIR}/${FILENAME}.spv)
endforeach()

add_custom_target(shaders ALL DEPENDS ${SPV_SHADERS})

set_property(TARGET CourseAuxCourses PROPERTY CXX_STANDARD 20)
set_property(TARGET CourseAuxCourses PROPERTY DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# Vulkan.h inclut windows.h, dont les macros min/max cassent les en-têtes de Jolt
target_compile_definitions(CourseAuxCourses PRIVATE $<$<PLATFORM_ID:Windows>:NOMINMAX>)

set(LINK_LIBRARIES ${Vulkan_LIBRARIES} glfw glm Jolt)

target_link_libraries(CourseAuxCourses PRIVATE ${LINK_LIBRARIES})
target_include_directories(CourseAuxCourses PRIVATE
	${Vulkan_INCLUDE_DIRS}
	${CMAKE_CURRENT_SOURCE_DIR}/src
	./deps/stb
	./deps/tinygltf
)
target_include_directories(CourseAuxCourses PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/deps/rapidjson/include"
)

add_dependencies(CourseAuxCourses shaders)
