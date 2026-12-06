#include "engine.h"
#include <time.h>

void loop() {
    clock_t start_time = clock();

    while (!glfwWindowShouldClose(main_window)) {
        // 1. Poll window/input events
        glfwPollEvents();

        clock_t current_time = clock();
        double elapsed_time = double(current_time - start_time) / CLOCKS_PER_SEC;

        // 2. Clear the screen
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // 3. Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Draw text using a transparent, borderless window
        ImGui::SetNextWindowPos(ImVec2(40, 40));
        ImGui::Begin("Overlay", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground);
        ImGui::Text("Elapsed Time: %.2f seconds", elapsed_time);
        ImGui::End();

        // 4. Render ImGui draw data onto the back buffer
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // 5. Swap buffers LAST so the rendered text appears
        glfwSwapBuffers(main_window);
    }
}
