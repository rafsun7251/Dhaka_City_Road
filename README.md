# Dhaka City Road — Combined Code::Blocks Project

Five original group-member scenes, one C++11/OpenGL/FreeGLUT window, and an interactive welcome menu.

## Run in Code::Blocks (Windows 64-bit)

1. Extract the entire ZIP. Do not open the .cbp from inside the ZIP.
2. Open `Dhaka_City_Road.cbp` from the extracted `Dhaka_City_Road` folder.
3. If prompted, select **GNU GCC Compiler** (64-bit MinGW).
4. Close any old running copies of the group projects.
5. Select **Debug**, then Build > Rebuild (Ctrl+F11) followed by Build and Run (F9).
6. The program opens at the interactive intro screen. Click the graphics window and press 1-5, or click a scene row. The original scene opens with all of its own controls.
7. Press F1 or Backspace from any scene to return to the menu. Press Esc to exit.

This ZIP omits old compiled executables and object files so a fresh Rebuild is required.

The bundled static 64-bit FreeGLUT library and headers came from the working
Gulshan/Hatirjheel packages. Shahbag's missing library error is addressed by the
shared `third_party/freeglut/lib/libfreeglut.a` file and its project-relative
linker setting. No additional freeglut.dll is needed for this project.

Do **not** copy extra GLUT libraries into MinGW or add an old project-specific
library to this .cbp. The included static library is 64-bit. If you see
"skipping incompatible" or machine-type errors, use the same 64-bit compiler
that built your Gulshan/Hatirjheel scene (Settings > Compiler > GNU GCC Compiler
> Toolchain executables).

## Switch scenes (top-row number keys)

| Key | Scene |
| --- | --- |
| 1 | Scene 01 - Shahbag Mor |
| 2 | Scene 02 - Ahsan Manzil |
| 3 | Scene 03 - Airport Road |
| 4 | Scene 04 - Gulshan |
| 5 | Scene 05 - Hatirjheel |

F1 or Backspace returns to the intro menu. Clicking a scene row also selects it.
Esc exits from the menu or any scene. The title bar shows the active scene. The intro has no active scene audio or animation updates. Only the current
scene receives local keyboard/mouse input, timer updates and audio. Switching
away preserves its state. Returning continues from that state without a second
timer chain. The scenes have different original aspect ratios, so black margins
may appear instead of stretching their drawings.

## Original controls preserved

| Scene | Controls |
| --- | --- |
| Shahbag | D day/night; R rain; M sound; Up/Down traffic speed (0-10). |
| Ahsan Manzil | Space pause/resume bus and car; N clouds move on/off; left mouse click cycles 1x/2x/3x speed; right mouse click resets vehicles and speed; Q exits. |
| Airport | D day, N night; R rain; M sound; Space/P/F pause/resume cars and plane; Up/Right/+ faster; Down/Left/- slower; V vehicles; A airplane; S sign; H help; 0 reset motion. |
| Gulshan | D day/night; R rain; M sound; Up/Down traffic speed. |
| Hatirjheel | D day/night; R rain; M sound; Up/Down traffic speed. |

Ahsan Manzil has no rain, night mode or audio in its supplied source, so those
features were not invented during this merge. Its N key controls cloud motion.

## Files and explanation (for viva)

- `main.cpp`: one `main()`, one GLUT window and the shared callback functions.
  - `currentScene`: starts at 0 (the intro), and stores 1-5 for the original scenes.
  - `IntroMenu::display()`: draws the menu and the actual control list for every scene.
  - `IntroMenu::hitTest()`: maps a GLUT mouse coordinate into the fitted menu viewport.
  - `passiveMotion()`: highlights the scene row under the mouse.
  - `keyboard()`: catches number keys and Backspace, then sends other keys to the current scene. The special F1 key returns to the menu.
  - `switchScene()`: stops the outgoing scene's sound; changes the current number;
    initializes or resumes the incoming scene; sets its projection and viewport.
  - `display()`: calls only the current scene's actual drawing function.
  - `timer()`: calls one scene update and schedules the next timer. Shahbag keeps
    its original 40 ms interval, the other scenes use 16 ms. The menu uses a 40 ms idle timer and updates no scene.
  - `reshape()`: applies each scene's own coordinate system and aspect ratio.
  - `specialKey()` and `mouse()`: forward arrow keys and mouse events only as needed.
- `scenes/shahbag/`: original museum, monument, street, vehicles, rain and controls.
- `scenes/ahsanmanzil/`: original 1280x720 palace scene and bus, car, cloud controls.
- `scenes/airport/`: original terminal, road, aircraft, all controls and WAV mixer.
- `scenes/gulshan/`: original drawing, separate state/controller and ambient sound.
- `scenes/hatirjheel/`: original drawing, separate state/controller and ambient sound.
- `SceneAudio.rc`: compiles six noncolliding WAV resources into the executable.
- `audio/`: all nine WAV files from the supplied projects; files are separated by scene.
- `third_party/freeglut/`: bundled library, headers and license.
- `Dhaka_City_Road.cbp`: one Code::Blocks project with a single entry point.

We isolated similarly named functions/variables into namespaces; individual
drawing functions do not need to be renamed. The Gulshan and Hatirjheel
`*_scene.cpp` files contain their old main.cpp callback logic, but no additional
main(). The overall controller removes old self-rescheduling scene timers so
inactive scenes cannot continue updating or play their sound.

## Audio

Shahbag, Gulshan and Hatirjheel retain their original recordings using
embedded WAV resources. If replacing their WAVs, rebuild the executable.
The Airport mixer loads `audio/airport/traffic.wav`, `airplane.wav` and
`rain.wav` from disk; keep the extracted folder structure. Replace those in
16-bit PCM WAV format and restart the program. Airport traffic, aircraft and
rain tracks still use its existing mixing and fade logic. Only one scene's
audio can be active; leaving Airport closes its WinMM waveOut stream.

## Verification of the intro update

The updated C++11 controller was compiled with a mock OpenGL/GLUT test harness. Tests passed for the initial intro, keyboard and mouse selection of all five scenes, F1/Backspace return, resize-aware hit testing, Airport 0-key forwarding, Ahsan mouse forwarding, scene activation/deactivation dispatch, timer behavior and exit. All original scene sources, WAV files and third-party library files are byte-identical to the supplied archive. Native Windows execution and actual audio/graphics playback of this update still need to be checked in Code::Blocks.

## Previous merged-project verification (from supplied README)

The merged C++ files compiled and linked in a Linux test harness using the
supplied FreeGLUT declarations, real Mesa OpenGL off-screen rendering, mocked
GLUT event callbacks and mocked Windows WinMM audio. The test rendered all five
scenes, exercised transitions in both directions, resize, representative
original controls, retained per-scene rain/mute settings, Airport WAV decoding,
single timer scheduling, and clean exit. It observed no OpenGL errors or
unbalanced matrix stacks over 25 rendered frames.
The supplied FreeGLUT archive is verified x86-64 Windows COFF with the required
FreeGLUT symbols; the two source archives provide identical library bytes.
Windows native compiler/linker and audible playback were not available here.
Please run F9 on your actual Windows Code::Blocks installation to finish
platform-specific verification.
