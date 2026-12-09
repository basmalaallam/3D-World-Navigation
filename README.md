# DMET502 Project 2 – 3D World Navigation: Abandoned Museum (horror)

Two scenes from one theme, built with OpenGL 3.3 Core, GLFW, GLAD, GLM and stb_image.

- **Scene 1: Abandoned Museum – Main Hall**: a big hall with statues, a painting, a chandelier and a red emergency light.
- **Scene 2: Underground Museum Archive**: a low stone storage room with shelves, a desk, crates and a hanging lamp.

## Build and run

You need Visual Studio 2022 (or newer) with the "Desktop development with C++" workload. Nothing else is needed: GLFW, GLAD, GLM and stb_image are already in `external/`.

**Option A (double-click / command line):**

```
build.bat
build\Museum.exe
```

Run it from the project folder or the `build` folder. The program finds `shaders/` and `assets/` on its own.

**Option B (Visual Studio + CMake):** File → Open → Folder… → choose this folder, wait for CMake, then pick `Museum.exe` as the start item and press F5.

## Controls

| Key | Action |
|---|---|
| W / S | Move forward / backward |
| A / D | Move left / right |
| Arrow keys | Turn the view left / right / up / down |
| E | Interact with the object you are near and looking at |
| TAB | Switch scene (any time) |
| F | Horror effect on / off (any time, both scenes) |
| L | Flashlight on / off |
| 1 / 2 / 3 / 4 or click the buttons | Top / Front / Side / Perspective |
| ESC | Quit |

The **Perspective** button (4) switches between first person and third person. When you are in Top, Front or Side view, it brings you back to the normal player view. Clicking the same view button again also brings you back. You can walk in every view.

## Folder structure

```
DMET502_Project2_Museum/
  src/
    main.cpp      window, main loop, input, camera views, interactions, lights, horror effect, HUD
    scene.h/.cpp  the two scenes: which models, where they are, which ones are interactive
    model.h/.cpp  OBJ + MTL loader, texture loading (stb_image), cube used for the room
    shader.h/.cpp loads/compiles GLSL files, uniform helpers
    ui.h/.cpp     2D text and the four on-screen buttons
    audio.h/.cpp  bonus: sound effects and looping background music (miniaudio)
  shaders/
    lighting.vert/.frag  Phong lighting with diffuse + specular maps, directional, 2 point and spot light (Lab 5)
    lamp.vert/.frag      the small glowing bulbs that show where the point lights are
    ui.vert/.frag        on-screen text and buttons
  assets/
    models/<name>/      one folder per model: .obj, .mtl, diffuse map, specular map
    textures/           floor, wall and ceiling textures (+ specular maps)
    ui/font.png         font image for the on-screen text
    sounds/             the 8 sound files (.wav)
  external/             GLFW, GLAD, GLM, stb_image, miniaudio
  tools/                helper scripts (NOT needed to build or run, see below)
  build.bat, CMakeLists.txt
```

## Requirement checklist

| Requirement (Project 2 PDF) | How it is done |
|---|---|
| Two different scenes from one theme | Main Hall and Underground Archive (`buildMainHall`, `buildArchive` in `scene.cpp`) |
| Models loaded from external files | `.obj` + `.mtl` files loaded by `Model::load` in `model.cpp` |
| At least 8 imported models per scene | 10 in each scene (list below) |
| No repeated models | Every object loads its own model file; no file is used twice, not even between scenes |
| Textures on every model | Every model has a diffuse map and a specular map (`map_Kd`, `map_Ks`) |
| Own model matrix (T, R, S) per model | `getObjectMatrix` in `scene.cpp`: translate → rotateY → scale |
| Ground surface | Textured floor in each room (parquet / damaged concrete) |
| Boundaries | `processMovement` clamps the player inside the room (0.5 m margin) |
| WASD + arrows, time-based | `processMovement` multiplies speed by `deltaTime` |
| Player model | CesiumMan (`assets/models/player`), visible in third person and in Top/Front/Side views |
| First and third person | Perspective button / key 4, `getPlayerCamera` |
| 4 on-screen buttons (Top, Front, Side, Perspective) | `ui.cpp` + `layoutButtons`, mouse click or keys 1–4 |
| Each view frames the whole scene | camera distance calculated from the room size and the field of view; the wall/ceiling in front of the camera is hidden |
| Move the player in every view | movement is the same in every view |
| 4 interactive objects per scene, each with its own range and angle | `makeInteractive(...)` in `scene.cpp`, checked in `findInteractTarget` |
| E only works within range and angle | `findInteractTarget` checks distance ≤ range and angle ≤ maxAngle |
| Multiple animation types | rotate, lift (translate), scale, colour change in each scene |
| Camera moves to a predefined spot and focuses on the object | `cameraOffset` per object, smooth move in `getCamera` |
| Camera returns, object resets | after 5 s `stopInteraction` → `resetObject` |
| Scene switching any time | TAB → `switchScene`, both scenes are loaded at start |
| 3 light types | moonlight (directional), 2 lamps (point), flashlight (spot) in `lighting.frag` |
| Lighting in shaders, visible on textured models | Phong (ambient + diffuse + specular) with diffuse and specular maps, normal matrix, attenuation, soft spotlight edge |
| Lights change automatically | moonlight slowly brightens/darkens, chandelier pulses, emergency light / oil lamp fades in and out |
| Horror effect toggle (F) | camera shake, lights flicker/turn red/dim and the main lamp swings, objects move on their own |
| Bonus: sound effects | 8 sounds, see the Bonus section below |
| OpenGL 3.3 core, own shaders | `glfwWindowHint` 3.3 core profile, shaders in `shaders/` |

### Models

| Scene 1: Main Hall | Scene 2: Archive |
|---|---|
| Marble Bust – **interactive: rotates 360°** | Microscope – **interactive: rotates 360°** |
| Horse Statue – **interactive: lifts up** | Wooden Crate – **interactive: lifts up** |
| Grandfather Clock – **interactive: grows (scale)** | Wine Barrel – **interactive: grows (scale)** |
| Old Painting – **interactive: turns red** | Oil Lamp – **interactive: turns green** |
| Gothic Statue | Bookshelf |
| Chandelier (horror: swings) | Hanging Lamp (horror: swings) |
| Rocking Chair (horror: rocks) | Gothic Cabinet (horror: shakes) |
| Antique Vase | Old Suitcase (horror: rocks) |
| Wooden Bench | Office Desk |
| Lion Head (horror: shakes) | Steel Shelves |
| Painting also tilts in horror mode | |

Interaction settings (range in metres / max angle):
bust 2.5 / 30°, horse 3 / 35°, clock 3 / 25°, painting 4 / 20°, microscope 2.5 / 30°, oil lamp 2.5 / 30°, crate 3 / 35°, barrel 3 / 30°.

## Bonus: sound

The PDF asks for 5 different sound effects for the bonus. The project has 8, one for every example in the PDF:

| PDF example | Sound file | When it plays (code in `main.cpp`) |
|---|---|---|
| Player movement | `footstep.wav` | every 0.45 s while W/A/S/D is held (`processMovement`) |
| Objects' interactions | `interact.wav` | when E starts an interaction (`keyCallback`) |
| Hitting boundaries | `bump.wav` | when the player walks into a wall (`processMovement`, at most every 0.6 s) |
| Camera views | `camera.wav` | when a view button or key 1–4 is pressed (`pressViewButton`) |
| Background music | `music.wav` | loops all the time; louder in horror mode (`startMusic`, `setMusicVolume`) |
| Light animations on keypresses | `flashlight.wav` | L turns the flashlight on/off (`keyCallback`, `setLights`) |
| Switching between scenes | `switch.wav` | TAB (`keyCallback`) |
| Horror sound effect | `horror.wav` | when F turns the horror effect on (`keyCallback`) |

`audio.cpp` uses miniaudio (one header file, public domain). `playSound("name")` plays
`assets/sounds/name.wav` once, and several sounds can play at the same time. If no audio
device is found, the game still runs without sound.

## Important code, short explanation

- **Main loop (`main.cpp`)**: each frame computes `deltaTime`, moves the player (`processMovement`), updates the interaction (`updateInteraction`), draws the 3D scene (`drawScene`) and then the 2D HUD (`drawUI`).
- **Camera (`getCamera`)**: picks the eye and target for the current view. First person = player's eyes; third person = behind and over the shoulder; Top/Front/Side = fixed cameras outside the room. During an interaction it blends (`glm::mix` with `smoothstep`) from the normal camera to the object's camera spot and back. In horror mode a small `sin`-based shake is added.
- **Interaction (`findInteractTarget`, `updateInteraction`)**: the angle is `acos(dot(directionToObject, playerForward))`. The animation uses `sin(p * π)`, so it goes 0 → 1 → 0, and `resetObject` puts everything back at the end.
- **Lighting (`lighting.frag`)**: same structure as Lab 5 chapter 6: `CalcDirLight`, `CalcPointLight`, `CalcSpotLight`, results added. The diffuse map gives the colour, the specular map controls the shine. `setLights` in `main.cpp` sends all the light values every frame (and makes them flicker in horror mode).
- **Sound (`audio.cpp`)**: `initAudio` starts the miniaudio engine, `playSound` plays a .wav once, `startMusic` loops the music.
- **Model loading (`model.cpp`)**: reads `v`, `vt`, `vn`, `f`, `usemtl` lines from the OBJ file and builds one VAO per material, with 8 floats per vertex (position, normal, uv), the same layout as the labs.

## Asset credits

- All environment models and floor/wall textures: [Poly Haven](https://polyhaven.com), CC0 (public domain).
- Player: "Cesium Man" from the Khronos glTF Sample Assets, © Cesium, CC-BY 4.0.
- Poly Haven provides models as glTF, so `tools/get_models.py` (Python + Pillow) downloaded them and converted them to OBJ/MTL once. It also made the specular maps from the roughness maps. You do not need to run it again.

## Tools folder (not part of the program)

- `tools/get_models.py`: downloads and converts the models/textures (already done).
- `tools/make_font.py`: made `assets/ui/font.png`.
- `tools/make_sounds.py`: made the 8 sounds in `assets/sounds/` (synthesized with numpy, so no outside sound files or licences).
- `tools/soundtest.cpp`: checks that every sound file loads and plays on the audio device.
- `tools/autotest.cpp` + `tools/build_autotest.bat`: a separate test build that checks the interaction range/angle rules, the boundaries and the buttons, and saves screenshots of every view to `tools/shots/`. The normal build does not include it.

## Known limitations

- The player model stands in its T-pose (the model is not animated).
- The player can walk through furniture; only the room walls are boundaries (the PDF only asks for the room boundaries).
- The chandelier and the hanging lamp each have one small glass/bulb part that came without a texture image, so that part uses a plain colour texture. The main parts of both models are textured.
- The sounds are simple synthesized effects, not recorded sounds.
