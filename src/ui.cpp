#include "ui.h"
#include "shader.h"
#include "model.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>

static Shader uiShader;
static unsigned int uiVAO, uiVBO;
static unsigned int fontTexture;

// the font image has 16 columns x 6 rows of characters (ASCII 32..127), each cell 32x48 pixels
static const float CELL_ASPECT = 32.0f / 48.0f;

void uiInit(int windowWidth, int windowHeight)
{
    uiShader.load("shaders/ui.vert", "shaders/ui.frag");
    fontTexture = loadTexture("assets/ui/font.png");

    glGenVertexArrays(1, &uiVAO);
    glGenBuffers(1, &uiVBO);
    glBindVertexArray(uiVAO);
    glBindBuffer(GL_ARRAY_BUFFER, uiVBO);
    glBufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(float), NULL, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    uiResize(windowWidth, windowHeight);
}

void uiResize(int windowWidth, int windowHeight)
{
    uiShader.use();
    uiShader.setMat4("projection", glm::ortho(0.0f, (float)windowWidth, (float)windowHeight, 0.0f));
    uiShader.setInt("fontTexture", 0);
}

void uiBegin()
{
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    uiShader.use();
    glBindVertexArray(uiVAO);
    glBindBuffer(GL_ARRAY_BUFFER, uiVBO);
}

void uiEnd()
{
    glBindVertexArray(0);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

// draws one rectangle with texture coordinates (u0,v0)-(u1,v1)
static void drawQuad(float x, float y, float w, float h, float u0, float v0, float u1, float v1)
{
    float quad[6][4] = {
        { x,     y,     u0, v0 }, { x,     y + h, u0, v1 }, { x + w, y + h, u1, v1 },
        { x,     y,     u0, v0 }, { x + w, y + h, u1, v1 }, { x + w, y,     u1, v0 },
    };
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void uiRect(float x, float y, float w, float h, glm::vec4 color)
{
    uiShader.setBool("useTexture", false);
    uiShader.setVec4("color", color);
    drawQuad(x, y, w, h, 0, 0, 0, 0);
}

float uiTextWidth(const std::string& text, float size)
{
    return text.size() * size * CELL_ASPECT * 0.75f;
}

void uiText(const std::string& text, float x, float y, float size, glm::vec4 color)
{
    uiShader.setBool("useTexture", true);
    uiShader.setVec4("color", color);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fontTexture);

    float charW = size * CELL_ASPECT;
    for (size_t i = 0; i < text.size(); i++) {
        int c = (unsigned char)text[i] - 32;
        if (c < 0 || c > 95) c = 0;
        int col = c % 16;
        int row = c / 16;
        // the image was flipped when loaded, so row 0 is at the top of the texture (v = 1)
        float u0 = col / 16.0f, u1 = (col + 1) / 16.0f;
        float v0 = 1.0f - row / 6.0f, v1 = 1.0f - (row + 1) / 6.0f;
        drawQuad(x + i * charW * 0.75f, y, charW, size, u0, v0, u1, v1);
    }
}

void uiButton(const Button& button, bool active)
{
    glm::vec4 back = active ? glm::vec4(0.55f, 0.1f, 0.1f, 0.85f) : glm::vec4(0.1f, 0.1f, 0.12f, 0.75f);
    uiRect(button.x, button.y, button.w, button.h, glm::vec4(0.7f, 0.7f, 0.7f, 0.9f));   // border
    uiRect(button.x + 2, button.y + 2, button.w - 4, button.h - 4, back);
    float size = 22.0f;
    float tx = button.x + (button.w - uiTextWidth(button.label, size)) / 2;
    float ty = button.y + (button.h - size) / 2;
    uiText(button.label, tx, ty, size, glm::vec4(1.0f));
}

bool buttonContains(const Button& button, double mouseX, double mouseY)
{
    return mouseX >= button.x && mouseX <= button.x + button.w &&
           mouseY >= button.y && mouseY <= button.y + button.h;
}
