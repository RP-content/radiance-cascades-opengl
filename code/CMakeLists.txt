cmake_minimum_required(VERSION 3.26)
project(GI-RadianceCascade LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")
if(MSVC)
    add_compile_options(/utf-8)
endif()

# ========================
# 1. System-Abhängigkeiten
# ========================
find_package(OpenGL REQUIRED)

# ========================
# 2. Externe Bibliotheken (Subdirectories)
# ========================

# GLFW
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(lib/glfw)

# GLEW (Wichtig: Nutze das Release-Archiv mit generierten Headern!)
add_subdirectory(lib/glew/build/cmake)


# ========================
# 3. ImGui Target Definition
# ========================
# Wir erstellen ein ordentliches Target für ImGui, inklusive Backends
add_library(imgui STATIC
        lib/imgui/imgui/imgui.cpp
        lib/imgui/imgui/imgui_draw.cpp
        lib/imgui/imgui/imgui_demo.cpp
        lib/imgui/imgui/imgui_tables.cpp
        lib/imgui/imgui/imgui_widgets.cpp
        lib/imgui/imgui/backends/imgui_impl_glfw.cpp
        lib/imgui/imgui/backends/imgui_impl_opengl3.cpp
        lib/imgui/imgui/misc/cpp/imgui_stdlib.cpp
)

# ImGui braucht Zugriff auf die Header und das GLFW Target
target_include_directories(imgui PUBLIC
        lib/imgui/
        lib/imgui/imgui/backends
        lib/imgui/imgui/misc/cpp
)
target_link_libraries(imgui PRIVATE glfw OpenGL::GL)

add_library(legit_profiler INTERFACE)
target_include_directories(legit_profiler INTERFACE ${CMAKE_SOURCE_DIR}/lib/legit_profiler)

# ========================
# 4. Haupt-Executable
# ========================
file(GLOB_RECURSE SRC CONFIGURE_DEPENDS
        "GI-RadianceCascade/src/*.cpp"
        "GI-RadianceCascade/src/*.hpp"
        "GI-RadianceCascade/src/*.h"
)

add_executable(GI-RadianceCascade ${SRC})

# Include Pfade für dein Projekt
target_include_directories(GI-RadianceCascade PRIVATE
        ${CMAKE_SOURCE_DIR}/GI-RadianceCascade/src
        lib/glm
        #lib/tracy/public/tracy # Falls Tracy Header nicht automatisch gefunden werden
        lib/glew/include        # Pfad zu den generierten GLEW Headern
)

# Linken der Komponenten
# Hinweis: Das GLEW Target heißt im CMake-Skript von GLEW meist 'glew' oder 'glew_s'
target_link_libraries(GI-RadianceCascade
        PRIVATE
        glfw
        glew_s          # '_s' steht für die statische Version von GLEW
        imgui
        #Tracy::TracyClient
        OpenGL::GL
        legit_profiler
)

if (WIN32)
    target_link_options(GI-RadianceCascade PRIVATE
            -static
            -static-libgcc
            -static-libstdc++
    )
endif()

if (MSVC)
    # Schaltet in MSVC auf statische Laufzeitbibliothek (/MT oder /MTd) um
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

file(GLOB_RECURSE SHADER_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/GI-RadianceCascade/res/*")

foreach(SHADER_PATH ${SHADER_FILES})
    file(RELATIVE_PATH REL_PATH "${CMAKE_SOURCE_DIR}/GI-RadianceCascade/res" ${SHADER_PATH})

    # WICHTIG: Zielpfad relativ zur Executable setzen
    set(DEST_PATH "$<TARGET_FILE_DIR:GI-RadianceCascade>/res/${REL_PATH}")

    add_custom_command(
			TARGET GI-RadianceCascade POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/res"
            COMMAND ${CMAKE_COMMAND} -E copy ${SHADER_PATH} ${DEST_PATH}
            COMMENT "Copying shader: ${REL_PATH}"
            COMMAND_EXPAND_LISTS # Erlaubt Generator Expressions in Commands
    )
    list(APPEND SHADER_DEST_FILES ${DEST_PATH})
endforeach()

