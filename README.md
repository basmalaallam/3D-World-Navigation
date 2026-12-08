# Abandoned Museum

Abandoned Museum is a 3D exploration project built with OpenGL. Walk through the Main Hall and the Underground Museum Archive, inspect exhibits from dedicated camera angles, and switch between first-person, third-person, and room overview cameras. Each room has ten distinct imported models and four interactive objects. Horror mode adds camera shake, flickering and moving lights, and props that animate on their own.

![Abandoned Museum gameplay overview](screenshots_overview.png)

## Build and run on Windows

Install Visual Studio 2022 with the **Desktop development with C++** workload. GLFW, GLAD, GLM, and stb_image are bundled in `external/`. The app uses OpenGL 3.3 Core.

Open PowerShell in the project folder and run:

```powershell
.\build.bat
.\build\Museum.exe
```

Keep `assets/` and `shaders/` in the project folder. The executable loads both at runtime. You can also open the folder in Visual Studio as a CMake project and select the Museum target.

## Controls

| Input | Action |
| --- | --- |
| W / S | Walk forward or backward |
| A / D | Strafe left or right |
| Arrow keys | Turn left or right and look up or down |
| E | Examine the closest eligible object when the prompt appears |
| Tab | Switch rooms |
| F | Toggle horror mode |
| 1 / 2 / 3 | Select Top, Front, or Side. Press the active view again to return to the player camera. |
| 4 | Return to the player camera from an overview. In the player view, switch between first and third person. |
| Esc | Quit |

You can also click the four on-screen camera buttons.

## Interactive objects

| Animation | Main Hall | Underground Archive |
| --- | --- | --- |
| Rotate | Marble Bust | Microscope |
| Lift | Horse Statue | Wooden Crate |
| Scale | Grandfather Clock | Wine Barrel |
| Change color | Old Painting | Oil Lamp |

An inspection lasts five seconds. The camera moves toward the exhibit, then returns to navigation. The exhibit resets when the inspection ends or you switch rooms.

## Implementation

1. [`src/main.cpp`](src/main.cpp) runs the frame loop. `processMovement` applies movement and turning using elapsed time and clamps the player inside the room. `findInteractTarget` checks an object's floor distance and the full viewing angle from the player's eyes. `updateInteraction` advances the animation, and `getCamera` selects the view or blends toward the exhibit.
2. [`src/scene.cpp`](src/scene.cpp) defines both layouts and stores each exhibit's position, rotation, scale, interaction limits, and camera offset. `getObjectMatrix` composes translation, rotation, and scale and applies the selected animation.
3. [`src/model.cpp`](src/model.cpp) reads OBJ geometry and MTL texture references and uploads vertex data. [`shaders/lighting.frag`](shaders/lighting.frag) combines Phong lighting from directional moonlight, two point lights, and the player's spotlight. [`src/ui.cpp`](src/ui.cpp) draws the HUD and camera buttons.

## Local smoke test

```powershell
.\tools\build_autotest.bat
.\build\Museum_autotest.exe
```

The test build prints sampled interaction, boundary, and button results and writes screenshots to `tools/shots/`. For a live check, use the normal build and try the controls in both rooms.

## Asset credits

- Environment models and textures from [Poly Haven](https://polyhaven.com), licensed CC0.
- Cesium Man player model from the Khronos glTF Sample Assets, © Cesium, licensed CC BY 4.0.
