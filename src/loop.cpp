#include "engine.h"

void loop() {
    double start_time = glfwGetTime();
    double last_time = start_time;

    while (!glfwWindowShouldClose(main_window)) {
        glfwPollEvents();

        // Calculate total elapsed time and frame delta_time
        double current_time = glfwGetTime();
        double elapsed_time = current_time - start_time;
        double delta_time = current_time - last_time;
        last_time = current_time;

        // Optional: clamp delta_time so dragging/resizing the window doesn't cause a massive physics jump
        if (delta_time > 0.1) {
            delta_time = 0.1;
        }

        // Update game logic here using delta_time (e.g., position += velocity * delta_time)

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // ... Render OpenGL scene and ImGui frame ...

        // ImGuiWindowFlags_AlwaysAutoResize prevents text clipping as numbers grow
        ImGui::SetNextWindowPos(ImVec2(40, 40));
        ImGui::Begin("Overlay", nullptr,
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoBackground |
            ImGuiWindowFlags_AlwaysAutoResize
        );
        ImGui::Text("Elapsed Time: %.2f s", elapsed_time);
        ImGui::Text("Delta Time:   %.4f s (%.0f FPS)", delta_time, 1.0 / delta_time);
        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(main_window);
    }
}
