#include "scene.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <iostream>

// Loads assets/models/<file>/<file>.obj and adds it to the scene. Returns its index.
static int addObject(Scene& scene, const std::string& name, const std::string& file,
                     glm::vec3 position, float rotationY, float scale)
{
    SceneObject obj;
    obj.name = name;
    obj.position = position;
    obj.rotationY = rotationY;
    obj.scale = scale;
    if (!obj.model.load("assets/models/" + file + "/" + file + ".obj"))
        std::cout << "Model missing: " << file << std::endl;
    scene.objects.push_back(obj);
    return (int)scene.objects.size() - 1;
}

static void makeInteractive(Scene& scene, int index, InteractAnim anim, float range, float maxAngle,
                            glm::vec3 cameraOffset)
{
    SceneObject& obj = scene.objects[index];
    obj.interactive = true;
    obj.anim = anim;
    obj.range = range;
    obj.maxAngle = maxAngle;
    obj.cameraOffset = cameraOffset;
}

static void addBox(Scene& scene, glm::vec3 center, glm::vec3 size, unsigned int diffuse, unsigned int specular,
                   glm::vec2 uvScale, BoxSide side = SIDE_NONE)
{
    Box box = { center, size, diffuse, specular, uvScale, side };
    scene.boxes.push_back(box);
}

// Floor, ceiling and four walls. Every texture repeats about once every 2 metres.
static void addRoom(Scene& scene, const std::string& floorTex, const std::string& wallTex, const std::string& ceilingTex)
{
    unsigned int floorD = loadTexture("assets/textures/" + floorTex + "_diff.jpg");
    unsigned int floorS = loadTexture("assets/textures/" + floorTex + "_spec.jpg");
    unsigned int wallD = loadTexture("assets/textures/" + wallTex + "_diff.jpg");
    unsigned int wallS = loadTexture("assets/textures/" + wallTex + "_spec.jpg");
    unsigned int ceilD = loadTexture("assets/textures/" + ceilingTex + "_diff.jpg");
    unsigned int ceilS = loadTexture("assets/textures/" + ceilingTex + "_spec.jpg");

    float w = scene.halfWidth, d = scene.halfDepth, h = scene.height;
    float t = 0.2f;   // wall thickness
    addBox(scene, glm::vec3(0, -t / 2, 0), glm::vec3(2 * w, t, 2 * d), floorD, floorS, glm::vec2(w, d));
    addBox(scene, glm::vec3(0, h + t / 2, 0), glm::vec3(2 * w, t, 2 * d), ceilD, ceilS, glm::vec2(w / 2, d / 2), SIDE_CEILING);
    addBox(scene, glm::vec3(0, h / 2, -d - t / 2), glm::vec3(2 * w, h, t), wallD, wallS, glm::vec2(w / 1.5f, h / 3));
    addBox(scene, glm::vec3(0, h / 2, d + t / 2), glm::vec3(2 * w, h, t), wallD, wallS, glm::vec2(w / 1.5f, h / 3), SIDE_FRONT_WALL);
    addBox(scene, glm::vec3(-w - t / 2, h / 2, 0), glm::vec3(t, h, 2 * d), wallD, wallS, glm::vec2(d / 1.5f, h / 3));
    addBox(scene, glm::vec3(w + t / 2, h / 2, 0), glm::vec3(t, h, 2 * d), wallD, wallS, glm::vec2(d / 1.5f, h / 3), SIDE_RIGHT_WALL);
}

// ---------------------------------------------------------------------------
// Scene 1: Abandoned Museum - Main Hall (big room with statues and paintings)
// ---------------------------------------------------------------------------
void buildMainHall(Scene& scene)
{
    scene.name = "Scene 1: Abandoned Museum - Main Hall";
    scene.halfWidth = 12.0f;
    scene.halfDepth = 8.0f;
    scene.height = 6.0f;
    scene.playerStart = glm::vec3(0.0f, 0.0f, 4.0f);
    scene.playerStartYaw = -90.0f;
    addRoom(scene, "herringbone_parquet", "decrepit_wallpaper", "ceiling_interior");

    // stone pedestals for the small exhibits
    unsigned int stoneD = loadTexture("assets/textures/concrete_wall_008_diff.jpg");
    unsigned int stoneS = loadTexture("assets/textures/concrete_wall_008_spec.jpg");
    addBox(scene, glm::vec3(0, 0.15f, -5.5f), glm::vec3(2.4f, 0.3f, 2.4f), stoneD, stoneS, glm::vec2(1, 0.3f));
    addBox(scene, glm::vec3(-7, 0.55f, -3), glm::vec3(0.7f, 1.1f, 0.7f), stoneD, stoneS, glm::vec2(0.5f, 1));
    addBox(scene, glm::vec3(7, 0.5f, -3), glm::vec3(1.2f, 1.0f, 0.8f), stoneD, stoneS, glm::vec2(0.8f, 1));
    addBox(scene, glm::vec3(5, 0.4f, 4), glm::vec3(0.6f, 0.8f, 0.6f), stoneD, stoneS, glm::vec2(0.5f, 1));

    int bust = addObject(scene, "Marble Bust", "marble_bust_01", glm::vec3(-7, 1.1f, -3), 0.0f, 1.8f);
    int horse = addObject(scene, "Horse Statue", "horse_statue_01", glm::vec3(7, 1.0f, -3), 0.0f, 4.0f);
    int clock = addObject(scene, "Grandfather Clock", "vintage_grandfather_clock_01", glm::vec3(-11.5f, 0, 3), 90.0f, 1.1f);
    int painting = addObject(scene, "Old Painting", "fancy_picture_frame_01", glm::vec3(-4, 1.8f, -7.95f), 0.0f, 3.0f);
    addObject(scene, "Gothic Statue", "gothic_statue", glm::vec3(0, 0.3f, -5.5f), 0.0f, 1.2f);
    int chandelier = addObject(scene, "Chandelier", "chandelier_01", glm::vec3(0, 4.4f, 0), 0.0f, 2.0f);
    int chair = addObject(scene, "Rocking Chair", "rockingchair_01", glm::vec3(9, 0, 5), -135.0f, 1.0f);
    addObject(scene, "Antique Vase", "antique_ceramic_vase_01", glm::vec3(5, 0.8f, 4), 0.0f, 1.5f);
    addObject(scene, "Wooden Bench", "painted_wooden_bench", glm::vec3(0, 0, 2), 0.0f, 1.2f);
    int lion = addObject(scene, "Lion Head", "lion_head", glm::vec3(11.9f, 2.5f, 0), -90.0f, 2.0f);

    // four interactive objects, each with a different animation, range, angle and camera spot
    makeInteractive(scene, bust, ANIM_ROTATE, 2.5f, 30.0f, glm::vec3(0.0f, 0.7f, 1.6f));
    makeInteractive(scene, horse, ANIM_LIFT, 3.0f, 35.0f, glm::vec3(-0.7f, 0.35f, 1.45f));
    makeInteractive(scene, clock, ANIM_SCALE, 3.0f, 25.0f, glm::vec3(4.6f, 0.5f, 0.0f));
    makeInteractive(scene, painting, ANIM_COLOR, 4.0f, 20.0f, glm::vec3(0.0f, 0.0f, 2.8f));
    scene.objects[painting].tintColor = glm::vec3(1.6f, 0.3f, 0.3f);

    // objects that move on their own in horror mode
    scene.objects[chair].horror = HORROR_ROCK;
    scene.objects[chandelier].horror = HORROR_SWING;
    scene.objects[painting].horror = HORROR_TILT;
    scene.objects[lion].horror = HORROR_SHAKE;

    // point light 0 = the chandelier, point light 1 = a red emergency light in the corner
    scene.swingingLightObject = chandelier;
    scene.pointLightPos[0] = glm::vec3(0, 4.3f, 0);
    scene.pointLightColor[0] = glm::vec3(1.0f, 0.8f, 0.5f);
    scene.pointLightPos[1] = glm::vec3(10.5f, 5.0f, -6.5f);
    scene.pointLightColor[1] = glm::vec3(1.0f, 0.15f, 0.1f);
}

// ---------------------------------------------------------------------------
// Scene 2: Underground Museum Archive (low storage room with shelves and crates)
// ---------------------------------------------------------------------------
void buildArchive(Scene& scene)
{
    scene.name = "Scene 2: Underground Museum Archive";
    scene.halfWidth = 8.0f;
    scene.halfDepth = 10.0f;
    scene.height = 3.5f;
    scene.playerStart = glm::vec3(0.0f, 0.0f, 5.5f);
    scene.playerStartYaw = -90.0f;
    addRoom(scene, "damaged_concrete_floor", "old_stone_wall", "concrete_wall_008");

    addObject(scene, "Bookshelf", "wooden_bookshelf_worn", glm::vec3(-7.6f, 0, -4), 90.0f, 1.0f);
    addObject(scene, "Steel Shelves", "steel_frame_shelves_01", glm::vec3(-7.7f, 0, 3), 90.0f, 0.1f);
    int cabinet = addObject(scene, "Gothic Cabinet", "gothiccabinet_01", glm::vec3(0, 0, -9.4f), 0.0f, 1.0f);
    addObject(scene, "Office Desk", "metal_office_desk", glm::vec3(2, 0, 0), 0.0f, 1.0f);
    int microscope = addObject(scene, "Microscope", "vintage_microscope", glm::vec3(2.6f, 0.79f, -0.1f), 0.0f, 1.5f);
    int oilLamp = addObject(scene, "Oil Lamp", "vintage_oil_lamp", glm::vec3(1.2f, 0.79f, 0.0f), 0.0f, 0.8f);
    int hangingLamp = addObject(scene, "Hanging Lamp", "hanging_industrial_lamp", glm::vec3(-2, 2.14f, -4), 0.0f, 1.0f);
    int crate = addObject(scene, "Wooden Crate", "wooden_crate_01", glm::vec3(5, 0, -6), 20.0f, 1.5f);
    int barrel = addObject(scene, "Wine Barrel", "wine_barrel_01", glm::vec3(6, 0, 6), 0.0f, 1.0f);
    int suitcase = addObject(scene, "Old Suitcase", "vintage_suitcase", glm::vec3(-4, 0, 7), 30.0f, 1.0f);

    makeInteractive(scene, microscope, ANIM_ROTATE, 2.5f, 30.0f, glm::vec3(0.0f, 0.5f, 1.0f));
    makeInteractive(scene, oilLamp, ANIM_COLOR, 2.2f, 25.0f, glm::vec3(-0.2f, 0.25f, 0.9f));
    makeInteractive(scene, crate, ANIM_LIFT, 3.0f, 35.0f, glm::vec3(-1.0f, 0.75f, 1.35f));
    makeInteractive(scene, barrel, ANIM_SCALE, 3.0f, 30.0f, glm::vec3(-1.7f, 0.7f, -2.0f));
    scene.objects[oilLamp].tintColor = glm::vec3(0.4f, 1.6f, 0.5f);

    scene.objects[hangingLamp].horror = HORROR_SWING;
    scene.objects[cabinet].horror = HORROR_SHAKE;
    scene.objects[suitcase].horror = HORROR_ROCK;

    // point light 0 = the hanging lamp, point light 1 = the oil lamp on the desk
    scene.swingingLightObject = hangingLamp;
    scene.pointLightPos[0] = glm::vec3(-2, 2.2f, -4);
    scene.pointLightColor[0] = glm::vec3(1.0f, 0.85f, 0.6f);
    scene.pointLightPos[1] = glm::vec3(1.2f, 1.3f, 0.0f);
    scene.pointLightColor[1] = glm::vec3(1.0f, 0.55f, 0.2f);
}

// Rotation used by the horror animations (degrees), changes slowly with time
float horrorAngle(HorrorAnim type, float time)
{
    if (type == HORROR_ROCK) return 12.0f * sin(time * 2.0f);
    if (type == HORROR_SWING) return 10.0f * sin(time * 1.3f);
    if (type == HORROR_TILT) return 8.0f * sin(time * 0.7f);
    return 0.0f;
}

glm::mat4 getObjectMatrix(const SceneObject& obj, float time, bool horrorOn)
{
    float height = (obj.model.maxPoint.y - obj.model.minPoint.y) * obj.scale;

    glm::mat4 m = glm::mat4(1.0f);
    m = glm::translate(m, obj.position + obj.animOffset);
    m = glm::rotate(m, glm::radians(obj.rotationY + obj.animRotation), glm::vec3(0, 1, 0));

    if (horrorOn && obj.horror != HORROR_NONE) {
        float angle = glm::radians(horrorAngle(obj.horror, time));
        if (obj.horror == HORROR_ROCK) {
            m = glm::rotate(m, angle, glm::vec3(1, 0, 0));   // rocks around its base (local x axis)
        } else if (obj.horror == HORROR_SWING) {
            m = glm::translate(m, glm::vec3(0, height, 0));  // swings around the top (ceiling)
            m = glm::rotate(m, angle, glm::vec3(0, 0, 1));
            m = glm::translate(m, glm::vec3(0, -height, 0));
        } else if (obj.horror == HORROR_TILT) {
            m = glm::translate(m, glm::vec3(0, height / 2, 0));  // tilts around its centre
            m = glm::rotate(m, angle, glm::vec3(0, 0, 1));
            m = glm::translate(m, glm::vec3(0, -height / 2, 0));
        } else if (obj.horror == HORROR_SHAKE) {
            m = glm::translate(m, glm::vec3(0.02f * sin(time * 37.0f), 0, 0.02f * sin(time * 23.0f)));
        }
    }

    m = glm::scale(m, glm::vec3(obj.scale * obj.animScale));
    return m;
}

glm::vec3 getObjectCenter(const SceneObject& obj)
{
    glm::vec3 localCenter = (obj.model.minPoint + obj.model.maxPoint) * 0.5f;
    return glm::vec3(getObjectMatrix(obj, 0.0f, false) * glm::vec4(localCenter, 1.0f));
}
