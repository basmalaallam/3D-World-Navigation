// DMET502 Project 2 - 3D World Navigation
// Theme: Abandoned Museum (horror)
//   Scene 1: Main Hall      Scene 2: Underground Archive
//
// Controls: W/S/A/D move, arrow keys turn the view, E interact, TAB switch scene,
//           F horror effect, L flashlight, 1-4 (or click the buttons) camera views, ESC quit.
// Bonus: 8 sound effects / music (audio.cpp).

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>

#include "shader.h"
#include "model.h"
#include "scene.h"
#include "ui.h"
#include "audio.h"

// ---------------- settings ----------------
int windowWidth = 1280;
int windowHeight = 720;
const float MOVE_SPEED = 3.5f;          // metres per second
const float TURN_SPEED = 90.0f;         // degrees per second
const float FOV = 45.0f;
const float INTERACT_DURATION = 5.0f;   // seconds
extern const glm::vec3 PLAYER_EYE_OFFSET(0.0f, 1.65f, 0.0f);

// ---------------- scenes ----------------
Scene scenes[2];
int currentScene = 0;

// ---------------- player ----------------
Model playerModel;
glm::vec3 playerPos;
float yaw = -90.0f;    // left / right (degrees)
float pitch = 0.0f;    // up / down (degrees)

// ---------------- camera views ----------------
enum ViewMode { VIEW_PLAYER, VIEW_TOP, VIEW_FRONT, VIEW_SIDE };
ViewMode viewMode = VIEW_PLAYER;
bool thirdPerson = false;
Button buttons[4];

// ---------------- interaction ----------------
int activeObject = -1;        // object being interacted with (-1 = none)
float interactTime = 0.0f;
float messageTimer = 0.0f;    // shows "nothing to interact with" for a short time

// ---------------- horror ----------------
bool horrorOn = false;

// ---------------- bonus: sound ----------------
bool flashlightOn = true;   // L key
float stepTimer = 0.0f;     // time until the next footstep sound
float bumpTimer = 0.0f;     // so the "hit the wall" sound does not repeat every frame

// ---------------- rendering ----------------
Shader lightingShader;
Shader lampShader;
unsigned int cubeVAO;

// ===========================================================================
// Helpers
// ===========================================================================

glm::vec3 getForward()   // flat direction the player faces (used for walking)
{
    return glm::normalize(glm::vec3(cos(glm::radians(yaw)), 0.0f, sin(glm::radians(yaw))));
}

glm::vec3 getLookDirection()   // includes the up/down angle
{
    glm::vec3 dir;
    dir.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    dir.y = sin(glm::radians(pitch));
    dir.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    return glm::normalize(dir);
}

// small pseudo random number in [0,1] that changes "steps" times per second (for flickering)
float flickerNoise(float time, float steps, float seed)
{
    float x = sin(floor(time * steps) * 12.9898f + seed * 78.233f) * 43758.5453f;
    return x - floor(x);
}

void resetObject(SceneObject& obj)
{
    obj.animOffset = glm::vec3(0.0f);
    obj.animRotation = 0.0f;
    obj.animScale = 1.0f;
    obj.tint = glm::vec3(1.0f);
}

void stopInteraction()
{
    if (activeObject >= 0)
        resetObject(scenes[currentScene].objects[activeObject]);
    activeObject = -1;
}

void switchScene()
{
    stopInteraction();
    currentScene = 1 - currentScene;
    playerPos = scenes[currentScene].playerStart;
    yaw = scenes[currentScene].playerStartYaw;
    pitch = 0.0f;
}

// Returns the closest interactive object that the player is near AND looking at, or -1.
int findInteractTarget()
{
    Scene& scene = scenes[currentScene];
    glm::vec3 eye = playerPos + PLAYER_EYE_OFFSET;
    glm::vec3 look = getLookDirection();
    int best = -1;
    float bestDistance = 1000.0f;
    for (int i = 0; i < (int)scene.objects.size(); i++) {
        SceneObject& obj = scene.objects[i];
        if (!obj.interactive) continue;

        glm::vec3 toObject = obj.position - playerPos;
        toObject.y = 0.0f;
        float distance = glm::length(toObject);
        if (distance > obj.range) continue;   // too far away

        glm::vec3 aim = getObjectCenter(obj) - eye;
        float aimDistance = glm::length(aim);
        if (aimDistance < 0.0001f) continue;
        float alignment = glm::dot(aim / aimDistance, look);
        if (alignment < cos(glm::radians(obj.maxAngle))) continue;

        if (distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    return best;
}

// ===========================================================================
// Input
// ===========================================================================

void pressViewButton(int index)
{
    playSound("camera");
    if (index == 0) viewMode = (viewMode == VIEW_TOP) ? VIEW_PLAYER : VIEW_TOP;
    if (index == 1) viewMode = (viewMode == VIEW_FRONT) ? VIEW_PLAYER : VIEW_FRONT;
    if (index == 2) viewMode = (viewMode == VIEW_SIDE) ? VIEW_PLAYER : VIEW_SIDE;
    if (index == 3) {
        // back to the player's view, or switch first person <-> third person
        if (viewMode != VIEW_PLAYER) viewMode = VIEW_PLAYER;
        else thirdPerson = !thirdPerson;
    }
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS) return;

    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, true);
    if (key == GLFW_KEY_TAB) {
        switchScene();
        playSound("switch");
    }
    if (key == GLFW_KEY_F) {
        horrorOn = !horrorOn;
        if (horrorOn) playSound("horror");
        setMusicVolume(horrorOn ? 1.0f : 0.6f);   // the music gets louder in horror mode
    }
    if (key == GLFW_KEY_L) {
        flashlightOn = !flashlightOn;
        playSound("flashlight");
    }
    if (key == GLFW_KEY_1) pressViewButton(0);
    if (key == GLFW_KEY_2) pressViewButton(1);
    if (key == GLFW_KEY_3) pressViewButton(2);
    if (key == GLFW_KEY_4) pressViewButton(3);

    if (key == GLFW_KEY_E && activeObject < 0) {
        int target = findInteractTarget();
        if (target >= 0) {
            activeObject = target;
            playSound("interact");
            interactTime = 0.0f;
        } else {
            messageTimer = 1.5f;
        }
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;
    double mx, my;
    glfwGetCursorPos(window, &mx, &my);
    for (int i = 0; i < 4; i++)
        if (buttonContains(buttons[i], mx, my))
            pressViewButton(i);
}

void layoutButtons()
{
    const char* labels[4] = { "Top", "Front", "Side", "Perspective" };
    float w[4] = { 100, 110, 100, 190 };
    float x = windowWidth - 20.0f;
    for (int i = 3; i >= 0; i--) {
        x -= w[i];
        buttons[i].label = labels[i];
        buttons[i].x = x;
        buttons[i].y = 20;
        buttons[i].w = w[i];
        buttons[i].h = 46;
        x -= 10;
    }
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void windowSizeCallback(GLFWwindow* window, int width, int height)
{
    if (width == 0 || height == 0) return;   // minimised
    windowWidth = width;
    windowHeight = height;
    uiResize(width, height);
    layoutButtons();
}

// Movement with W/A/S/D and turning with the arrow keys. Uses deltaTime so the
// speed is the same at any frame rate.
void processMovement(GLFWwindow* window, float deltaTime)
{
    if (activeObject >= 0) return;   // the camera is busy showing an object

    glm::vec3 forward = getForward();
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0, 1, 0)));
    float step = MOVE_SPEED * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) playerPos += forward * step;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) playerPos -= forward * step;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) playerPos -= right * step;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) playerPos += right * step;

    // footstep sound every 0.45 s while walking
    bool walking = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS ||
                   glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
    stepTimer -= deltaTime;
    if (walking && stepTimer <= 0.0f) {
        playSound("footstep");
        stepTimer = 0.45f;
    }

    float turn = TURN_SPEED * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) yaw -= turn;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) yaw += turn;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) pitch += turn;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) pitch -= turn;
    pitch = glm::clamp(pitch, -60.0f, 60.0f);

    // boundaries: keep the player inside the room
    Scene& scene = scenes[currentScene];
    float margin = 0.5f;
    glm::vec3 before = playerPos;
    playerPos.z = glm::clamp(playerPos.z, -scene.halfDepth + margin, scene.halfDepth - margin);
    playerPos.x = glm::clamp(playerPos.x, -scene.halfWidth + margin, scene.halfWidth - margin);

    // sound when the player walks into a wall
    bumpTimer -= deltaTime;
    if (playerPos != before && bumpTimer <= 0.0f) {
        playSound("bump");
        bumpTimer = 0.6f;
    }
}

// ===========================================================================
// Interaction animation
// ===========================================================================

void updateInteraction(float deltaTime)
{
    if (activeObject < 0) return;
    SceneObject& obj = scenes[currentScene].objects[activeObject];

    interactTime += deltaTime;
    float p = interactTime / INTERACT_DURATION;   // 0 -> 1
    if (p >= 1.0f) {
        stopInteraction();   // camera goes back to normal and the object is reset
        return;
    }
    float amount = sin(p * 3.14159f);   // 0 -> 1 -> 0

    if (obj.anim == ANIM_ROTATE) obj.animRotation = 360.0f * p;
    if (obj.anim == ANIM_LIFT) obj.animOffset.y = 0.6f * amount;
    if (obj.anim == ANIM_SCALE) obj.animScale = 1.0f + 0.35f * amount;
    if (obj.anim == ANIM_COLOR) obj.tint = glm::mix(glm::vec3(1.0f), obj.tintColor, amount);
}

// ===========================================================================
// Camera
// ===========================================================================

// Camera for the player (first or third person). Also used during interactions.
void getPlayerCamera(glm::vec3& eye, glm::vec3& target)
{
    glm::vec3 look = getLookDirection();
    if (!thirdPerson) {
        eye = playerPos + PLAYER_EYE_OFFSET;
        target = eye + look;
    } else {
        glm::vec3 forward = getForward();
        glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0, 1, 0)));
        eye = playerPos + glm::vec3(0, 2.2f, 0) - forward * 4.0f + right * 0.8f;   // behind, over the shoulder
        target = playerPos + glm::vec3(0, 1.2f, 0) + look * 4.0f;
        // don't let the camera go through the walls
        Scene& scene = scenes[currentScene];
        eye.x = glm::clamp(eye.x, -scene.halfWidth + 0.2f, scene.halfWidth - 0.2f);
        eye.z = glm::clamp(eye.z, -scene.halfDepth + 0.2f, scene.halfDepth - 0.2f);
        eye.y = glm::min(eye.y, scene.height - 0.2f);
    }
}

void getCamera(glm::vec3& eye, glm::vec3& target, glm::vec3& up, float aspect)
{
    Scene& scene = scenes[currentScene];
    up = glm::vec3(0, 1, 0);
    float tanHalf = tan(glm::radians(FOV / 2.0f));

    if (viewMode == VIEW_TOP) {
        // high enough to see the whole floor
        float dist = glm::max(scene.halfWidth / (tanHalf * aspect), scene.halfDepth / tanHalf) * 1.15f;
        eye = glm::vec3(0, dist, 0);
        target = glm::vec3(0, 0, 0);
        up = glm::vec3(0, 0, -1);
    } else if (viewMode == VIEW_FRONT) {
        float dist = glm::max(scene.halfWidth / (tanHalf * aspect), scene.height / tanHalf) * 1.1f;
        eye = glm::vec3(0, scene.height * 0.9f, scene.halfDepth + dist);
        target = glm::vec3(0, scene.height * 0.3f, 0);
    } else if (viewMode == VIEW_SIDE) {
        float dist = glm::max(scene.halfDepth / (tanHalf * aspect), scene.height / tanHalf) * 1.1f;
        eye = glm::vec3(scene.halfWidth + dist, scene.height * 0.9f, 0);
        target = glm::vec3(0, scene.height * 0.3f, 0);
    } else {
        getPlayerCamera(eye, target);
    }

    if (activeObject >= 0) {
        // Blend from the selected view to the exhibit and back.
        const SceneObject& obj = scene.objects[activeObject];
        glm::vec3 center = getObjectCenter(obj);
        float blend = glm::smoothstep(0.0f, 1.0f, interactTime) *
                      (1.0f - glm::smoothstep(INTERACT_DURATION - 1.0f, INTERACT_DURATION, interactTime));
        eye = glm::mix(eye, center + obj.cameraOffset, blend);
        target = glm::mix(target, center, blend);
        up = glm::mix(up, glm::vec3(0, 1, 0), blend);
    }

    // horror effect: the camera shakes
    if (horrorOn) {
        float t = (float)glfwGetTime();
        glm::vec3 shake(sin(t * 23.0f) * 0.04f, sin(t * 31.0f) * 0.03f, cos(t * 27.0f) * 0.04f);
        eye += shake;
        target += shake * 2.0f;
    }
}

// ===========================================================================
// Lights (Lab 5: one directional, point lights and one spotlight)
// ===========================================================================

void setLights(float time, const glm::vec3& eye)
{
    Scene& scene = scenes[currentScene];
    Shader& s = lightingShader;

    // 1) Directional light: pale blue moonlight. Slowly gets brighter/darker (clouds).
    float moon = 0.8f + 0.2f * sin(time * 0.5f);
    if (horrorOn) moon = 0.25f;
    s.setVec3("dirLight.direction", glm::vec3(-0.3f, -1.0f, -0.4f));
    s.setVec3("dirLight.ambient", glm::vec3(0.13f, 0.13f, 0.16f) * moon);
    s.setVec3("dirLight.diffuse", glm::vec3(0.25f, 0.28f, 0.40f) * moon);
    s.setVec3("dirLight.specular", glm::vec3(0.2f, 0.2f, 0.3f) * moon);

    // 2) Point lights: lamps. Their intensity changes automatically.
    for (int i = 0; i < 2; i++) {
        glm::vec3 color = scene.pointLightColor[i];
        glm::vec3 pos = scene.pointLightPos[i];
        float intensity;
        if (i == 0) intensity = 0.9f + 0.1f * sin(time * 3.0f);   // gentle flame-like pulse
        else intensity = 0.55f + 0.45f * sin(time * 1.5f);        // slowly fades in and out

        if (horrorOn) {
            // flicker, turn red and swing together with the lamp
            float n = flickerNoise(time, 10.0f, (float)i);
            intensity = (n < 0.25f) ? 0.05f : 0.4f + 0.6f * n;
            color = glm::mix(color, glm::vec3(1.0f, 0.1f, 0.05f), 0.6f);
            if (i == 0 && scene.swingingLightObject >= 0) {
                const SceneObject& fixture = scene.objects[scene.swingingLightObject];
                glm::vec4 localPosition = glm::inverse(getObjectMatrix(fixture, time, false)) * glm::vec4(pos, 1);
                pos = glm::vec3(getObjectMatrix(fixture, time, true) * localPosition);
            }
        }
        color *= intensity;

        std::string name = "pointLights[" + std::to_string(i) + "]";
        s.setVec3(name + ".position", pos);
        s.setVec3(name + ".ambient", color * 0.05f);
        s.setVec3(name + ".diffuse", color);
        s.setVec3(name + ".specular", color);
        s.setFloat(name + ".constant", 1.0f);
        s.setFloat(name + ".linear", i == 0 ? 0.09f : 0.22f);
        s.setFloat(name + ".quadratic", i == 0 ? 0.032f : 0.20f);

        // the small bulb shows the light's colour (lamp shader, like in Lab 5)
        lampShader.use();
        lampShader.setVec3("lampColor", glm::min(color * 1.5f, glm::vec3(1.0f)));
        glm::mat4 model = glm::translate(glm::mat4(1.0f), pos);
        model = glm::scale(model, glm::vec3(0.12f));
        lampShader.setMat4("model", model);
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        s.use();
    }

    // 3) Spotlight: the player's flashlight, pointing where the player looks
    glm::vec3 lightPos = playerPos + glm::vec3(0, 1.5f, 0);
    if (viewMode == VIEW_PLAYER && !thirdPerson && activeObject < 0) lightPos = eye;
    float flash = flashlightOn ? 1.0f : 0.0f;   // L turns the flashlight on / off
    if (horrorOn && flickerNoise(time, 8.0f, 5.0f) < 0.15f) flash *= 0.1f;   // flashlight sometimes fails
    s.setVec3("spotLight.position", lightPos);
    s.setVec3("spotLight.direction", getLookDirection());
    s.setFloat("spotLight.cutOff", cos(glm::radians(12.5f)));
    s.setFloat("spotLight.outerCutOff", cos(glm::radians(17.5f)));
    s.setFloat("spotLight.constant", 1.0f);
    s.setFloat("spotLight.linear", 0.045f);
    s.setFloat("spotLight.quadratic", 0.0075f);
    s.setVec3("spotLight.ambient", glm::vec3(0.0f));
    s.setVec3("spotLight.diffuse", glm::vec3(1.0f, 0.95f, 0.85f) * 1.2f * flash);
    s.setVec3("spotLight.specular", glm::vec3(1.0f) * flash);
}

// ===========================================================================
// Drawing
// ===========================================================================

void drawScene(float time, float aspect)
{
    Scene& scene = scenes[currentScene];
    glm::vec3 eye, target, up;
    getCamera(eye, target, up, aspect);
    glm::mat4 view = glm::lookAt(eye, target, up);
    glm::mat4 projection = glm::perspective(glm::radians(FOV), aspect, 0.05f, 200.0f);

    lampShader.use();
    lampShader.setMat4("view", view);
    lampShader.setMat4("projection", projection);

    lightingShader.use();
    lightingShader.setMat4("view", view);
    lightingShader.setMat4("projection", projection);
    lightingShader.setVec3("viewPos", eye);
    lightingShader.setInt("material.diffuse", 0);
    lightingShader.setInt("material.specular", 1);
    lightingShader.setFloat("material.shininess", 32.0f);
    setLights(time, eye);

    // room boxes (floor, walls, ceiling, pedestals). The Top/Front/Side views hide
    // the ceiling or wall that would block the view.
    lightingShader.setVec3("tint", glm::vec3(1.0f));
    for (size_t i = 0; i < scene.boxes.size(); i++) {
        Box& box = scene.boxes[i];
        if (box.side == SIDE_CEILING && viewMode == VIEW_TOP) continue;
        if (box.side == SIDE_FRONT_WALL && viewMode == VIEW_FRONT) continue;
        if (box.side == SIDE_RIGHT_WALL && viewMode == VIEW_SIDE) continue;
        glm::mat4 model = glm::translate(glm::mat4(1.0f), box.center);
        model = glm::scale(model, box.size);
        lightingShader.setMat4("model", model);
        lightingShader.setVec2("uvScale", box.uvScale);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, box.diffuseMap);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, box.specularMap);
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }

    // imported models
    lightingShader.setVec2("uvScale", glm::vec2(1.0f));
    for (size_t i = 0; i < scene.objects.size(); i++) {
        SceneObject& obj = scene.objects[i];
        bool animateHorror = horrorOn && (int)i != activeObject;
        lightingShader.setMat4("model", getObjectMatrix(obj, time, animateHorror));
        lightingShader.setVec3("tint", obj.tint);
        obj.model.draw(lightingShader);
    }

    // the player model (hidden in first person, because the camera is inside the head,
    // and during an interaction, so it does not block the view of the object)
    bool firstPersonView = (viewMode == VIEW_PLAYER && !thirdPerson);
    if (!firstPersonView && activeObject < 0) {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), playerPos);
        model = glm::rotate(model, glm::radians(-yaw + 90.0f), glm::vec3(0, 1, 0));
        model = glm::scale(model, glm::vec3(1.15f));
        lightingShader.setMat4("model", model);
        lightingShader.setVec3("tint", glm::vec3(1.0f));
        playerModel.draw(lightingShader);
    }
}

void drawUI(float fps)
{
    Scene& scene = scenes[currentScene];
    uiBegin();

    // info panel (top-left)
    const char* viewNames[4] = { "", "Top", "Front", "Side" };
    std::string viewText = (viewMode == VIEW_PLAYER) ? (thirdPerson ? "Third person" : "First person")
                                                     : viewNames[viewMode];
    char fpsText[32];
    snprintf(fpsText, sizeof(fpsText), "FPS: %.0f", fps);
    uiRect(10, 10, 560, 112, glm::vec4(0, 0, 0, 0.55f));
    uiText(scene.name, 20, 18, 24, glm::vec4(1.0f, 0.85f, 0.6f, 1.0f));
    uiText("View: " + viewText, 20, 50, 22, glm::vec4(1.0f));
    uiText(std::string("Horror (F): ") + (horrorOn ? "ON" : "OFF"), 20, 78, 22,
           horrorOn ? glm::vec4(1.0f, 0.2f, 0.2f, 1.0f) : glm::vec4(0.7f, 0.7f, 0.7f, 1.0f));
    uiText(fpsText, 420, 78, 22, glm::vec4(0.7f, 0.7f, 0.7f, 1.0f));

    // the four camera buttons (top-right)
    uiButton(buttons[0], viewMode == VIEW_TOP);
    uiButton(buttons[1], viewMode == VIEW_FRONT);
    uiButton(buttons[2], viewMode == VIEW_SIDE);
    uiButton(buttons[3], viewMode == VIEW_PLAYER);
    uiText("keys 1 - 4", buttons[0].x, 72, 18, glm::vec4(0.8f, 0.8f, 0.8f, 1.0f));

    // interaction message (bottom-centre)
    std::string message;
    if (activeObject >= 0) {
        message = "Examining: " + scene.objects[activeObject].name;
    } else {
        int target = findInteractTarget();
        if (target >= 0) message = "Press E to examine the " + scene.objects[target].name;
        else if (messageTimer > 0.0f) message = "Nothing to interact with here (get closer and look at it)";
    }
    if (!message.empty()) {
        float size = 28.0f;
        float w = uiTextWidth(message, size);
        float x = (windowWidth - w) / 2;
        uiRect(x - 16, windowHeight - 130.0f, w + 32, size + 20, glm::vec4(0, 0, 0, 0.65f));
        uiText(message, x, windowHeight - 120.0f, size, glm::vec4(1.0f, 0.9f, 0.5f, 1.0f));
    }

    // controls help (bottom-left)
    uiRect(10, windowHeight - 46.0f, (float)windowWidth - 20, 36, glm::vec4(0, 0, 0, 0.5f));
    uiText("WASD move  Arrows look  E interact  TAB scene  F horror  L flashlight  1-4/mouse: views  ESC quit",
           20, windowHeight - 40.0f, 20, glm::vec4(0.85f, 0.85f, 0.85f, 1.0f));

    uiEnd();
}

// The program can be started from the project folder or from the build folder.
void findProjectFolder()
{
    for (int i = 0; i < 3; i++) {
        if (std::filesystem::exists("shaders/lighting.vert")) return;
        std::filesystem::current_path("..");
    }
    std::cout << "Could not find the shaders folder. Run the program from the project folder." << std::endl;
}

int main()
{
    findProjectFolder();

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "DMET502 - Abandoned Museum", NULL, NULL);
    if (!window) {
        std::cout << "Failed to create the window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialise GLAD" << std::endl;
        return -1;
    }
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetWindowSizeCallback(window, windowSizeCallback);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    lightingShader.load("shaders/lighting.vert", "shaders/lighting.frag");
    lampShader.load("shaders/lamp.vert", "shaders/lamp.frag");
    uiInit(windowWidth, windowHeight);
    initAudio();
    layoutButtons();
    cubeVAO = createCubeVAO();

    // load everything once, so switching scenes is instant
    std::cout << "Loading models..." << std::endl;
    playerModel.load("assets/models/player/player.obj");
    buildMainHall(scenes[0]);
    buildArchive(scenes[1]);
    playerPos = scenes[0].playerStart;
    yaw = scenes[0].playerStartYaw;
    std::cout << "Done." << std::endl;

#ifdef AUTOTEST
    void runAutotest(GLFWwindow* window);   // tools/autotest.cpp (only in the test build)
    runAutotest(window);
    glfwTerminate();
    return 0;
#endif

    startMusic();
    setMusicVolume(0.6f);

    float lastTime = (float)glfwGetTime();
    float fps = 60.0f;
    while (!glfwWindowShouldClose(window)) {
        float time = (float)glfwGetTime();
        float deltaTime = time - lastTime;
        lastTime = time;
        if (deltaTime > 0.1f) deltaTime = 0.1f;   // avoid big jumps (e.g. when dragging the window)
        fps = fps * 0.95f + (1.0f / glm::max(deltaTime, 0.0001f)) * 0.05f;
        if (messageTimer > 0.0f) messageTimer -= deltaTime;

        processMovement(window, deltaTime);
        updateInteraction(deltaTime);

        int fbWidth, fbHeight;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        if (fbWidth > 0 && fbHeight > 0) {
            glClearColor(0.01f, 0.01f, 0.02f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            drawScene(time, (float)fbWidth / fbHeight);
            drawUI(fps);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    closeAudio();
    glfwTerminate();
    return 0;
}
