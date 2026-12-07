#pragma once

// GLEW must always come before GLFW and ImGui
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "events.hpp"
#include "input.hpp"
#include "inputActions.hpp"
#include "editorTheme.hpp"
#include "inputSystem.hpp"

extern GLFWwindow* main_window;
extern ImFont* defaultFont;
extern ImFont* titleFont;
void loop();
void Update(double delta_time);
