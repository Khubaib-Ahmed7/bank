// main.cpp
//
// what this file does:
// this is where the program starts. it opens a real desktop window using the
// glfw library, hands that window to dear imgui so we can draw buttons and
// tables inside it, and then runs the drawing loop until the user closes the
// window. all of our own banking work happens inside drawApp.
//
// this file is short on purpose. it only sets the window up and cleans it up
// again, it does not know anything about accounts or money.
//
// functions in this file:
//   showGlfwProblem  prints a message when the window library reports an error
//   main             opens the window, runs the drawing loop and closes cleanly

#include <cstdio>

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "gui/gui_app.h"
#include "gui/gui_theme.h"
#include "imgui.h"
#include "storage/storage.h"

#include <GLFW/glfw3.h>

// glfw calls this by itself if something goes wrong while opening the window
static void showGlfwProblem(int code, const char* description) {
    printf("window error %d: %s\n", code, description);
}

int main() {
    glfwSetErrorCallback(showGlfwProblem);

    if (!glfwInit()) {
        printf("could not start the window library\n");
        return 1;
    }

    // we ask for opengl 3.2, which every computer in the lab supports
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

    GLFWwindow* window = glfwCreateWindow(1440, 900, "Nova Bank, banking system and atm simulation",
                                          0, 0);
    if (window == 0) {
        printf("could not open the window\n");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);  // wait for the screen refresh so the app is smooth

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = 0;  // we do not want imgui to write a layout file

    applyTheme();
    loadAppFont();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 150");

    // one app state for the whole program, this holds the bank and the screen
    static AppState app;
    startApp(app);

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        drawApp(app);

        ImGui::Render();

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);

        ImVec4 background = hexColour(COL_BG, 1.0f);
        glClearColor(background.x, background.y, background.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    // before we close we save everything one more time, just to be safe
    saveEverything(app.bank);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
