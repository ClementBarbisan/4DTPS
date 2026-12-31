# 4DTPS

A multiplayer third-person shooter in **four spatial dimensions**, made with the [4DSpace](https://github.com/ClementBarbisan/4DEditor) engine.

You play an armed golem in a snowy field of ruins. What you see is a 3D slice of a 4D world: moving along the fourth axis, W, or turning into it changes which slice you see.

## Getting started

You need Windows 10 or 11 and Visual Studio with the *Desktop development with C++* workload. The editor uses it to compile the scripts.

1. Clone and build the engine. `C:\Git\4DEditor` is the path that this project's Visual Studio files expect:

   ```powershell
   git clone https://github.com/ClementBarbisan/4DEditor.git C:\Git\4DEditor
   cd C:\Git\4DEditor
   .\build.bat
   ```

2. Clone this repository:

   ```powershell
   git clone https://github.com/ClementBarbisan/4DTPS.git C:\Git\4DTPS
   ```

3. Open it in the editor, then press **Play**:

   ```powershell
   C:\Git\4DEditor\bin\Release\4DSpace.exe --project C:\Git\4DTPS
   ```

The editor compiles the C++ scripts when it opens the project and again whenever they change.

## Controls

Letters are positions on a QWERTY keyboard. On AZERTY, WASD is ZQSD and Q / E is A / E.

| Action | Keyboard and mouse | Gamepad |
|---|---|---|
| Move | W A S D | Left stick |
| Look | Mouse | Right stick |
| Shoot | Left mouse button | – |
| Jump | Space | A |
| Run | Shift | Press left stick |
| Move along W | Q / E | LB / RB |
| Turn into W | Right mouse button + mouse | LT + right stick |
| Straighten the view | R | Y |

Change them in **Window > Input**, or in [assets/input.json](assets/input.json).

## Multiplayer

- **In the editor:** click **1 Player** in the toolbar, choose up to four players and press Play. Click a view to control that player.
- **In a built game:** press Esc, then **Host** or **Join**. The host's PC must accept connections on port 7777.

Everyone needs a game built with the same version of the editor.

## How it works

The game is one scene, [TPSMulti](assets/scenes/TPSMulti.scene4d). Its two Start Spots create the players from the [Golem_2](assets/prefabs/Golem_2.prefab4d) prefab.

The scripts are in [assets/scripts](assets/scripts):

| Script | What it does |
|---|---|
| `Player` | Holds the health, 100 at the start. At 0 it plays the death animation and stops the player; there is no respawn yet. |
| `Shoot` | Fires a ray from the camera to the crosshair, makes sparks where it hits and takes 10 health from a player. |
| `ShootAnimation` | Lifts the gun arm towards the target and kicks it back, for your own golem and for the other players. |
| `ShootScript` | An alternative weapon that launches `Bullet` prefabs. Used by the Golem_1 and Mannequin prefabs. |
| `CollideOther` | On `Bullet`: spins it, and takes 10 health from a player it touches. |

Scripts run only on the machine of the player they belong to. To hurt somebody else, a script sends a `hurt` message to that player's machine. Shots are announced to everyone with a `shot` message, so that all machines show the animation.

The gun is the `Gun` object inside the Golem_2 prefab, attached to its right hand. Walking, running, jumping and dying come from the [Mannequin](assets/animations/Mannequin.states4d) animation states.

## Building the game

Press **Ctrl+B** in the editor (**File > Build Game**). [build_settings.json](build_settings.json) is set to a Windows build with Vulkan, which needs `glslc` from the Vulkan SDK or the Android NDK. Direct3D 11 needs nothing extra.

## Good to know

- The editor writes `Scripts.vcxproj` and overwrites changes made to it. Add scripts to `assets/scripts` instead.
- `obj` holds compiled scripts. It is not in git and is made again when needed.
- For the engine itself, see its [README](https://github.com/ClementBarbisan/4DEditor#readme), the [C++ scripting guide](https://github.com/ClementBarbisan/4DEditor/blob/main/docs/Cpp.md) and the [reference](https://github.com/ClementBarbisan/4DEditor/blob/main/docs/Reference.md).
