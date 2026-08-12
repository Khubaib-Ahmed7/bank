# CMakeLists.txt
# this file tells cmake how to build our banking system project. it compiles all
# our own cpp files from the src folder plus the dear imgui library that sits in
# external/imgui, and it links with glfw and opengl so the program can open a
# real desktop window.

cmake_minimum_required(VERSION 3.16)
project(NovaBank LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# this helps the code editor understand our include paths
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# the banking rules on their own, with no window code, so that both the app and
# the test program can use exactly the same functions
set(BANK_SOURCES
    src/core/helpers.cpp
    src/core/rules.cpp
    src/storage/storage.cpp
    src/bank/admin_ops.cpp
    src/bank/atm_ops.cpp
    src/bank/loan_ops.cpp
    src/bank/support_ops.cpp
    src/bank/reports.cpp
    src/bank/receipt.cpp
)

# find the glfw window library that is installed on this computer
find_package(PkgConfig REQUIRED)
pkg_search_module(GLFW REQUIRED glfw3)
find_package(OpenGL REQUIRED)

# our own files, this is the whole banking system
set(NOVA_SOURCES
    src/main.cpp
    ${BANK_SOURCES}
    src/gui/gui_theme.cpp
    src/gui/gui_widgets.cpp
    src/gui/gui_app.cpp
    src/gui/gui_login.cpp
    src/gui/gui_admin.cpp
    src/gui/gui_atm.cpp
)

# the dear imgui library files, we build them together with our own code
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/external/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

add_executable(NovaBank ${NOVA_SOURCES} ${IMGUI_SOURCES})

target_include_directories(NovaBank PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${IMGUI_DIR}
    ${GLFW_INCLUDE_DIRS}
)

target_link_directories(NovaBank PRIVATE ${GLFW_LIBRARY_DIRS})
target_link_libraries(NovaBank PRIVATE ${GLFW_LIBRARIES} OpenGL::GL)

if(APPLE)
    # mac needs these system frameworks before a window can be opened
    target_link_libraries(NovaBank PRIVATE "-framework Cocoa" "-framework IOKit" "-framework CoreVideo")
    target_compile_definitions(NovaBank PRIVATE GL_SILENCE_DEPRECATION)
endif()

# the second program, it checks our banking rules and needs no window at all
add_executable(NovaBankTests tests/test_logic.cpp ${BANK_SOURCES})
target_include_directories(NovaBankTests PRIVATE ${CMAKE_SOURCE_DIR}/src)
