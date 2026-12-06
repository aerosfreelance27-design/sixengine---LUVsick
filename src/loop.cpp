#include <time.h>
#include <GLFW/glfw3.h>
#include "main.cpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

void loop() {
    // Get the current time
    clock_t start_time = clock();

    // Main loop
    while (true) {
        // Calculate elapsed time
        clock_t current_time = clock();
        double elapsed_time = double(current_time - start_time) / CLOCKS_PER_SEC;

        // Update game logic here using elapsed_time

        // Render the scene here
        glfwSwapBuffers(main_window);
        // Inside your GLFW render loop:
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Draw text using a transparent, borderless window
        ImGui::SetNextWindowPos(ImVec2(40, 40));
        ImGui::Begin("Overlay", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground);
        ImGui::Text("Elapsed Time: %.2f seconds", elapsed_time);
        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Check for exit condition (e.g., user input or window close)
        if (glfwWindowShouldClose(main_window)) {
            break;
        }
    }
}