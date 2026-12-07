#include "engine.h"
#include "camera_controller.h"
#include "imgui_internal.h"
#include "shader.h"
#include "viewport.h"

void loop() {
    double start_time = glfwGetTime();
    double last_time = start_time;

    Viewport main_viewport("Viewport");
    CameraController camera;
    Shader cube_shader("src/cube.glsl", "src/cube.frag");

    // Enable depth testing so back faces don't draw over front faces
    glEnable(GL_DEPTH_TEST);

    float vertices[] = {
        // Positions          // Colors (RGB)
        // Back face (Red)
        -0.5f, -0.5f, -0.5f,  0.043f, 0.043f, 0.271f,
        0.5f, -0.5f, -0.5f,  0.043f, 0.043f, 0.271f,
        0.5f,  0.5f, -0.5f,  0.043f, 0.043f, 0.271f,
        0.5f,  0.5f, -0.5f,  0.043f, 0.043f, 0.271f,
        -0.5f,  0.5f, -0.5f,  0.043f, 0.043f, 0.271f,
        -0.5f, -0.5f, -0.5f,  0.043f, 0.043f, 0.271f,

        // Front face (Green)
        -0.5f, -0.5f,  0.5f,  0.110f, 0.110f, 0.486f,
        0.5f, -0.5f,  0.5f,  0.110f, 0.110f, 0.486f,
        0.5f,  0.5f,  0.5f,  0.110f, 0.110f, 0.486f,
        0.5f,  0.5f,  0.5f,  0.110f, 0.110f, 0.486f,
        -0.5f,  0.5f,  0.5f,  0.110f, 0.110f, 0.486f,
        -0.5f, -0.5f,  0.5f,  0.110f, 0.110f, 0.486f,

        // Left face (Blue)
        -0.5f,  0.5f,  0.5f,  0.282f, 0.239f, 0.545f,
        -0.5f,  0.5f, -0.5f,  0.282f, 0.239f, 0.545f,
        -0.5f, -0.5f, -0.5f,  0.282f, 0.239f, 0.545f,
        -0.5f, -0.5f, -0.5f,  0.282f, 0.239f, 0.545f,
        -0.5f, -0.5f,  0.5f,  0.282f, 0.239f, 0.545f,
        -0.5f,  0.5f,  0.5f,  0.282f, 0.239f, 0.545f,

        // Right face (Yellow)
        0.5f,  0.5f,  0.5f,  0.541f, 0.169f, 0.886f,
        0.5f,  0.5f, -0.5f,  0.541f, 0.169f, 0.886f,
        0.5f, -0.5f, -0.5f,  0.541f, 0.169f, 0.886f,
        0.5f, -0.5f, -0.5f,  0.541f, 0.169f, 0.886f,
        0.5f, -0.5f,  0.5f,  0.541f, 0.169f, 0.886f,
        0.5f,  0.5f,  0.5f,  0.541f, 0.169f, 0.886f,

        // Bottom face (Cyan)
        -0.5f, -0.5f, -0.5f,  0.780f, 0.082f, 0.522f,
        0.5f, -0.5f, -0.5f,  0.780f, 0.082f, 0.522f,
        0.5f, -0.5f,  0.5f,  0.780f, 0.082f, 0.522f,
        0.5f, -0.5f,  0.5f,  0.780f, 0.082f, 0.522f,
        -0.5f, -0.5f,  0.5f,  0.780f, 0.082f, 0.522f,
        -0.5f, -0.5f, -0.5f,  0.780f, 0.082f, 0.522f,

        // Top face (Magenta)
        -0.5f,  0.5f, -0.5f,  0.580f, 0.0f, 0.827f,
        0.5f,  0.5f, -0.5f,  0.580f, 0.0f, 0.827f,
        0.5f,  0.5f,  0.5f,  0.580f, 0.0f, 0.827f,
        0.5f,  0.5f,  0.5f,  0.580f, 0.0f, 0.827f,
        -0.5f,  0.5f,  0.5f,  0.580f, 0.0f, 0.827f,
        -0.5f,  0.5f, -0.5f,  0.580f, 0.0f, 0.827f
    };

    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Position attribute (location = 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Color attribute (location = 1)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);


    while (!glfwWindowShouldClose(main_window)) {
        glfwPollEvents();

        double current_time = glfwGetTime();
        double elapsed_time = current_time - start_time;
        double delta_time = current_time - last_time;
        last_time = current_time;
        if (delta_time > 0.1) delta_time = 0.1;

        camera.Update(main_window, static_cast<float>(delta_time), main_viewport.IsFocused(),
                      ImGui::GetIO().WantCaptureKeyboard, main_viewport.camera_speed);

        // 1. Render 3D scene into Viewport FBO
        main_viewport.BeginRender();
        cube_shader.use();
        const std::array<float, 16> model = {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        };
        cube_shader.setMat4("model", model);
        cube_shader.setMat4("view", camera.GetViewMatrix());
        cube_shader.setMat4("projection", camera.GetProjectionMatrix(main_viewport.GetAspectRatio()));
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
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

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(cube_shader.ID);
}