#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "model.h"

// Animation played when the player interacts with an object (E key)
enum InteractAnim { ANIM_ROTATE, ANIM_LIFT, ANIM_SCALE, ANIM_COLOR };

// Animation an object plays on its own while the horror effect is on (F key)
enum HorrorAnim { HORROR_NONE, HORROR_ROCK, HORROR_SWING, HORROR_TILT, HORROR_SHAKE };

// Which side of the room a box is on (so the Top/Front/Side views can hide it)
enum BoxSide { SIDE_NONE, SIDE_CEILING, SIDE_FRONT_WALL, SIDE_RIGHT_WALL };

struct SceneObject {
    std::string name;
    Model model;
    glm::vec3 position = glm::vec3(0.0f);
    float rotationY = 0.0f;   // degrees
    float scale = 1.0f;

    // interaction settings
    bool interactive = false;
    InteractAnim anim = ANIM_ROTATE;
    float range = 3.0f;            // how close the player must be
    float maxAngle = 30.0f;        // how directly the player must look at it (degrees)
    glm::vec3 cameraOffset = glm::vec3(0.0f, 0.5f, 2.0f);   // camera position during the interaction
    glm::vec3 tintColor = glm::vec3(1.0f);                  // colour for ANIM_COLOR

    HorrorAnim horror = HORROR_NONE;

    // current animation state (reset after every interaction)
    glm::vec3 animOffset = glm::vec3(0.0f);
    float animRotation = 0.0f;
    float animScale = 1.0f;
    glm::vec3 tint = glm::vec3(1.0f);
};

// A textured box: floor, walls, ceiling and pedestals are made from these
struct Box {
    glm::vec3 center;
    glm::vec3 size;
    unsigned int diffuseMap;
    unsigned int specularMap;
    glm::vec2 uvScale;
    BoxSide side;
};

struct Scene {
    std::string name;
    float halfWidth = 10.0f;   // room goes from -halfWidth to +halfWidth on x
    float halfDepth = 10.0f;   // and from -halfDepth to +halfDepth on z
    float height = 4.0f;
    std::vector<SceneObject> objects;
    std::vector<Box> boxes;

    glm::vec3 pointLightPos[2];
    glm::vec3 pointLightColor[2];
    int swingingLightObject = -1;   // the lamp object that point light 0 hangs from

    glm::vec3 playerStart;
    float playerStartYaw = -90.0f;
};

void buildMainHall(Scene& scene);
void buildArchive(Scene& scene);

// Model matrix of an object: translation, rotation and scale (+ any animation)
glm::mat4 getObjectMatrix(const SceneObject& obj, float time, bool horrorOn);

// Angle (degrees) of the slow horror rocking / swinging / tilting animations
float horrorAngle(HorrorAnim type, float time);

// Centre of an object in world space (used to aim the camera at it)
glm::vec3 getObjectCenter(const SceneObject& obj);
