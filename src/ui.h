#pragma once
#include <glm/glm.hpp>
#include <string>

// Simple 2D drawing on top of the 3D scene: rectangles and text (in pixels, (0,0) = top-left).
void uiInit(int windowWidth, int windowHeight);
void uiResize(int windowWidth, int windowHeight);
void uiBegin();   // call before drawing UI (turns off depth test, turns on blending)
void uiEnd();
void uiRect(float x, float y, float w, float h, glm::vec4 color);
void uiText(const std::string& text, float x, float y, float size, glm::vec4 color);
float uiTextWidth(const std::string& text, float size);

// An on-screen button. Returns true if the point (mouseX, mouseY) is inside it.
struct Button {
    std::string label;
    float x, y, w, h;
};
void uiButton(const Button& button, bool active);
bool buttonContains(const Button& button, double mouseX, double mouseY);
