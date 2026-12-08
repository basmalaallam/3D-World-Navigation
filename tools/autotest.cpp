// Test helper (NOT part of the submitted program).
// Built only by tools/build_autotest.bat: renders fixed situations and saves screenshots
// to tools/shots/*.ppm, and prints the results of the interaction range/angle checks.
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <cstdio>
#include <string>
#include <vector>
#include "../src/scene.h"
#include "../src/ui.h"

extern Scene scenes[2];
extern int currentScene;
extern glm::vec3 playerPos;
extern float yaw, pitch;
extern bool thirdPerson, horrorOn;
extern int activeObject;
extern float interactTime;
extern int windowWidth, windowHeight;
extern const glm::vec3 PLAYER_EYE_OFFSET;
enum ViewMode { VIEW_PLAYER, VIEW_TOP, VIEW_FRONT, VIEW_SIDE };
extern ViewMode viewMode;
extern Button buttons[4];
void drawScene(float time, float aspect);
void drawUI(float fps);
void getCamera(glm::vec3& eye, glm::vec3& target, glm::vec3& up, float aspect);
int findInteractTarget();
void updateInteraction(float deltaTime);
void pressViewButton(int index);
void switchScene();
void processMovement(GLFWwindow* window, float deltaTime);

static void shot(GLFWwindow* window, const char* name, float time)
{
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);
    glViewport(0, 0, w, h);
    glClearColor(0.01f, 0.01f, 0.02f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawScene(time, (float)w / h);
    drawUI(60.0f);
    glFinish();
    std::vector<unsigned char> px(w * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    std::string path = std::string("tools/shots/") + name + ".ppm";
    FILE* f = fopen(path.c_str(), "wb");
    fprintf(f, "P6 %d %d 255\n", w, h);
    for (int y = h - 1; y >= 0; y--) fwrite(&px[y * w * 3], 1, w * 3, f);
    fclose(f);
    glfwSwapBuffers(window);
    printf("saved %s\n", path.c_str());
}

static void place(int scene, float x, float z, float yawDeg, float pitchDeg = 0)
{
    currentScene = scene;
    playerPos = glm::vec3(x, 0, z);
    yaw = yawDeg;
    pitch = pitchDeg;
}

// Put the player in front of an object (distance d, looking straight at it) and check E.
static void checkObject(int scene, int i, float d, float yawOffset, const char* label, float pitchOffset = 0)
{
    SceneObject& o = scenes[scene].objects[i];
    glm::vec3 dir = glm::normalize(glm::vec3(o.cameraOffset.x, 0, o.cameraOffset.z));
    glm::vec3 p = o.position + dir * d;
    p.y = 0.0f;
    glm::vec3 aim = getObjectCenter(o) - (p + PLAYER_EYE_OFFSET);
    float aimYaw = glm::degrees(atan2(aim.z, aim.x));
    float aimPitch = glm::degrees(atan2(aim.y, glm::length(glm::vec2(aim.x, aim.z))));
    place(scene, p.x, p.z, aimYaw + yawOffset, aimPitch + pitchOffset);
    int t = findInteractTarget();
    printf("  %-18s %-28s dist %.1f -> %s\n", o.name.c_str(), label, d,
           t == i ? "CAN interact" : (t < 0 ? "no target" : scenes[scene].objects[t].name.c_str()));
}

void runAutotest(GLFWwindow* window)
{
    // 1) interaction checks: inside range, outside range, outside angle
    printf("Interaction checks:\n");
    for (int s = 0; s < 2; s++)
        for (int i = 0; i < (int)scenes[s].objects.size(); i++) {
            SceneObject& o = scenes[s].objects[i];
            if (!o.interactive) continue;
            checkObject(s, i, o.range * 0.7f, 0, "close, looking at it");
            checkObject(s, i, o.range + 0.5f, 0, "too far");
            checkObject(s, i, o.range * 0.7f, o.maxAngle + 10, "close, looking away");
            float pitchOffset = getObjectCenter(o).y < PLAYER_EYE_OFFSET.y ? o.maxAngle + 10 : -o.maxAngle - 10;
            checkObject(s, i, o.range * 0.7f, 0, "close, looking up/down", pitchOffset);
        }

    // 2) boundaries: try to stand outside the room
    printf("Boundary checks:\n");
    for (int s = 0; s < 2; s++) {
        place(s, 100, -100, 0);
        // processMovement clamps the position (it is called with no keys pressed)
        processMovement(window, 0.016f);
        printf("  scene %d: tried (100,-100) -> (%.2f, %.2f), room half size %.1f x %.1f\n", s,
               playerPos.x, playerPos.z, scenes[s].halfWidth, scenes[s].halfDepth);
    }

    // 3) buttons: click the centre of each one
    printf("Button checks:\n");
    for (int b = 0; b < 4; b++) {
        viewMode = VIEW_PLAYER;
        thirdPerson = false;
        double mx = buttons[b].x + buttons[b].w / 2, my = buttons[b].y + buttons[b].h / 2;
        for (int k = 0; k < 4; k++)
            if (buttonContains(buttons[k], mx, my)) pressViewButton(k);
        printf("  click %-12s -> viewMode %d thirdPerson %d\n", buttons[b].label.c_str(), (int)viewMode, (int)thirdPerson);
    }
    viewMode = VIEW_PLAYER;

    // An inspection should start and finish at the selected overview camera.
    currentScene = 0;
    for (ViewMode overview : { VIEW_TOP, VIEW_FRONT, VIEW_SIDE }) {
        viewMode = overview;
        glm::vec3 baseEye, baseTarget, baseUp;
        glm::vec3 eye, target, up;
        const float aspect = 16.0f / 9.0f;
        getCamera(baseEye, baseTarget, baseUp, aspect);
        activeObject = 0;
        interactTime = 0.0f;
        getCamera(eye, target, up, aspect);
        bool sameStart = eye == baseEye && target == baseTarget && up == baseUp;
        updateInteraction(2.5f);
        getCamera(eye, target, up, aspect);
        bool reachedExhibit = glm::length(target - getObjectCenter(scenes[0].objects[0])) < 0.001f;
        updateInteraction(2.5f);
        getCamera(eye, target, up, aspect);
        bool sameEnd = activeObject < 0 && eye == baseEye && target == baseTarget && up == baseUp;
        printf("Overview inspection %d: %s\n", overview,
               sameStart && reachedExhibit && sameEnd ? "PASS" : "FAIL");
    }

    // 4) screenshots
    const char* sceneTag[2] = { "hall", "archive" };
    for (int s = 0; s < 2; s++) {
        horrorOn = false;
        thirdPerson = false;
        viewMode = VIEW_PLAYER;
        place(s, scenes[s].playerStart.x, scenes[s].playerStart.z, scenes[s].playerStartYaw);
        shot(window, (std::string(sceneTag[s]) + "_first").c_str(), 1.0f);
        thirdPerson = true;
        shot(window, (std::string(sceneTag[s]) + "_third").c_str(), 1.0f);
        thirdPerson = false;
        viewMode = VIEW_TOP;   shot(window, (std::string(sceneTag[s]) + "_top").c_str(), 1.0f);
        viewMode = VIEW_FRONT; shot(window, (std::string(sceneTag[s]) + "_front").c_str(), 1.0f);
        viewMode = VIEW_SIDE;  shot(window, (std::string(sceneTag[s]) + "_side").c_str(), 1.0f);
        viewMode = VIEW_PLAYER;
        horrorOn = true;
        place(s, scenes[s].playerStart.x, scenes[s].playerStart.z, scenes[s].playerStartYaw);
        shot(window, (std::string(sceneTag[s]) + "_horror").c_str(), 2.3f);
        horrorOn = false;

        // each interactive object: prompt, then mid-interaction
        int n = 0;
        for (int i = 0; i < (int)scenes[s].objects.size(); i++) {
            SceneObject& o = scenes[s].objects[i];
            if (!o.interactive) continue;
            checkObject(s, i, o.range * 0.7f, 0, "screenshot");
            char name[64];
            snprintf(name, sizeof(name), "%s_obj%d_prompt", sceneTag[s], n);
            shot(window, name, 1.0f);
            activeObject = i;
            interactTime = 0.0f;
            updateInteraction(2.5f);   // middle of the interaction
            snprintf(name, sizeof(name), "%s_obj%d_during", sceneTag[s], n);
            shot(window, name, 3.5f);
            updateInteraction(3.0f);   // past the end -> should reset
            printf("  after interaction: active %d, offset %.2f rot %.1f scale %.2f tint %.2f\n", activeObject,
                   o.animOffset.y, o.animRotation, o.animScale, o.tint.r);
            n++;
        }
    }
}
