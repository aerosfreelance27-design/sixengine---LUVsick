#include "engine.h"
#include "imgui_internal.h"
#include "shader.h"
#include "viewport.h"

void loop() {
    double start_time = glfwGetTime();
    double last_time = start_time;

    Viewport main_viewport("Viewport");
    Shader cube_shader("src/cube.glsl", "src/cube.frag");

    float cube_vertices[] = {
        -0.6f, -0.6f, 0.0f,
         0.6f, -0.6f, 0.0f,
         0.0f,  0.6f, 0.0f
    };

    GLuint cube_vbo = 0;
    GLuint cube_vao = 0;
    glGenVertexArrays(1, &cube_vao);
    glGenBuffers(1, &cube_vbo);
    glBindVertexArray(cube_vao);
    glBindBuffer(GL_ARRAY_BUFFER, cube_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube_vertices), cube_vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    while (!glfwWindowShouldClose(main_window)) {
        glfwPollEvents();

        double current_time = glfwGetTime();
        double elapsed_time = current_time - start_time;
        double delta_time = current_time - last_time;
        last_time = current_time;
        if (delta_time > 0.1) delta_time = 0.1;

        // Example: Only move camera when mouse is over the viewport
        if (main_viewport.IsHovered()) {
            // UpdateCamera(delta_time, main_viewport.camera_speed);
        }

        // 1. Render 3D scene into Viewport FBO
        main_viewport.BeginRender();
        cube_shader.use();
        glBindVertexArray(cube_vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindVertexArray(0);
        main_viewport.EndRender();

        // 2. Clear main OS window & start ImGui
        int display_w, display_h;
        glfwGetFramebufferSize(main_window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ApplyLuvsickTheme();

        // 3. DockSpace & Initial Layout
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGuiID dockspace_id = ImGui::GetID("MainEditorDockSpace");
        ImGui::DockSpaceOverViewport(dockspace_id, viewport);

        static bool first_time = true;
        if (first_time) {
            first_time = false;
            ImGui::DockBuilderRemoveNode(dockspace_id);
            ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
            ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->Size);

            ImGuiID dock_main = dockspace_id;
            ImGuiID dock_far_right = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Right, 0.28f, nullptr, &dock_main);
            ImGuiID dock_right_top = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Right, 0.22f, nullptr, &dock_main);
            ImGuiID dock_right_bottom = ImGui::DockBuilderSplitNode(dock_right_top, ImGuiDir_Down, 0.55f, nullptr, &dock_right_top);
            ImGuiID dock_bottom = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Down, 0.30f, nullptr, &dock_main);
            ImGuiID dock_left = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Left, 0.08f, nullptr, &dock_main);

            ImGui::DockBuilderDockWindow("Viewport", dock_main);
            ImGui::DockBuilderDockWindow("Modes", dock_left);
            ImGui::DockBuilderDockWindow("Content Browser", dock_bottom);
            ImGui::DockBuilderDockWindow("Output Log", dock_bottom);
            ImGui::DockBuilderDockWindow("World Outliner", dock_right_top);
            ImGui::DockBuilderDockWindow("Details", dock_right_bottom);
            ImGui::DockBuilderDockWindow("Animation Preview", dock_far_right);

            ImGui::DockBuilderFinish(dockspace_id);
        }

        // 4. Draw Viewport & Panels
        main_viewport.DrawUI(elapsed_time, delta_time, titleFont);

        ImGui::Begin("Modes");
        ImGui::Text("Tools");
        ImGui::End();

        ImGui::Begin("Content Browser");
        ImGui::Text("Assets & Folders...");
        ImGui::End();

        ImGui::Begin("Output Log");
        ImGui::Text("Engine logs...");
        ImGui::PushFont(titleFont);
        ImGui::Text("Elapsed Time: %.2f s", elapsed_time);
        ImGui::Text("Delta Time:   %.4f s (%.0f FPS)", delta_time, 1.0 / delta_time);
        ImGui::PopFont();
        ImGui::End();

        ImGui::Begin("World Outliner");
        ImGui::Text("Scene Hierarchy");
        ImGui::End();

        ImGui::Begin("Details");
        ImGui::Text("Transform & Properties");
        ImGui::End();

        ImGui::Begin("Animation Preview");
        ImGui::Text("Secondary Viewport");
        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(main_window);
    }

    glDeleteVertexArrays(1, &cube_vao);
    glDeleteBuffers(1, &cube_vbo);
    glDeleteProgram(cube_shader.ID);
}