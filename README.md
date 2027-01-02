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
| Shoot | Left mouse button, hold it for automatic weapons | – |
| Choose a weapon | 1 to 6 | – |
| Next / previous weapon | Mouse wheel | D-pad right / left |
| Jump | Space | A |
| Run | Shift | Press left stick |
| Move along W | Q / E | LB / RB |
| Turn into W | Right mouse button + mouse | LT + right stick |
| Straighten the view | R | Y |

Change them in **Window > Input**, or in [assets/input.json](assets/input.json).

## Weapons

Every player carries all six. There is no ammunition to run out of.

| Key | Weapon | Damage | Shots per second | Notes |
|---|---|---|---|---|
| 1 | Pistol | 10 | 6 | Exact |
| 2 | Revolver | 30 | 2 | Strong kick |
| 3 | SMG | 6 | 13 | Automatic, spreads |
| 4 | Assault Rifle | 12 | 8 | Automatic |
| 5 | Shotgun | 8 × 8 | 1.2 | Eight pellets, short range, wide holes |
| 6 | Sniper Rifle | 70 | 0.7 | Exact, longest range |

Players start with 100 health. Things that break take 2.5 times the damage.

Each weapon is a prefab in [assets/prefabs](assets/prefabs) with a `Weapon` component that holds these numbers. To add one, duplicate a weapon prefab, change it, and choose it in one of the six fields of `Arsenal` on the Golem_2 prefab. In a weapon prefab the grip is in the middle, the barrel points along Z and the sights are on the Y side.

## Labyrinth

Open the scene [Labyrinth](assets/scenes/Labyrinth.scene4d) and press Play. The `Labyrinth` script builds it from the wall, scrap, monolith and building models of the project. Every wall has a gap along W, each at another W: change W with Q / E until the wall is gone, then walk through. Whoever touches the glowing monolith in the middle first wins.

- **Weapons** float above the orange lights. Each is at its own W, which is shown when you come near. Touch one to hold it instead of your weapon; it is then gone for everyone. `Weapons` sets how many there are, `Weapon 1` to `6` which prefabs.
- **Carvable buildings** stand in yards of 2 x 2 cells, each around another W: change W until one is gone, then walk through its place. Shots make holes in them, and every player sees the same holes. `Carvable Buildings` sets how many there are at most, `Building W Size` how long they are along W, `Carvable 1` to `3` which models.

To have one in another scene, add `Labyrinth` to an empty object that stands on the ground. Its fields set the number of cells, the size of the walls, how far one can go along W (`W Range`), how long the gaps are (`W Gap`) and the models. With `Seed` 0 each game has another labyrinth; any other number always gives the same one.

## Multiplayer

- **In the editor:** click **1 Player** in the toolbar, choose up to four players and press Play. Click a view to control that player.
- **In a built game:** press Esc, then **Host** or **Join**. The host's PC must accept connections on port 7777.

Everyone needs a game built with the same version of the editor.

## How it works

The game is the scene [TPSMulti](assets/scenes/TPSMulti.scene4d). Its two Start Spots create the players from the [Golem_2](assets/prefabs/Golem_2.prefab4d) prefab.

The scripts are in [assets/scripts](assets/scripts):

| Script | What it does |
|---|---|
| `Player` | Holds the health, 100 at the start. At 0 it plays the death animation and stops the player; there is no respawn yet. |
| `Weapon` | On a weapon prefab: its damage, rate of fire, spread, kick and so on. |
| `Arsenal` | The weapons that a player carries. Switches between them and puts the right one into the hand of every player. |
| `Shoot` | Fires the weapon in the hand: rays from the camera to the crosshair, sparks where they hit, damage to players and walls. |
| `ShootAnimation` | Lifts the weapon towards the target and kicks it back, for your own golem and for the other players. Rifles are held with both hands. |
| `ShootScript` | An alternative weapon that launches `Bullet` prefabs. Used by the Golem_1 and Mannequin prefabs. |
| `Labyrinth` | Builds a labyrinth when the game starts. All machines build the same one from a shared seed. |
| `CollideOther` | On `Bullet`: spins it, and takes 10 health from a player it touches. |

Scripts run only on the machine of the player they belong to. To hurt somebody else, a script sends a `hurt` message to that player's machine. Shots are announced to everyone with a `shot` message, so that all machines show the animation, and which weapon each player holds is a shared value.

The `Pistol` object inside the Golem_2 prefab, attached to its right hand, shows where the grip of every weapon goes: move it to move them all. Walking, running, jumping and dying come from the [Mannequin](assets/animations/Mannequin.states4d) animation states.

## Building the game

Press **Ctrl+B** in the editor (**File > Build Game**). [build_settings.json](build_settings.json) is set to a Windows build with Vulkan, which needs `glslc` from the Vulkan SDK or the Android NDK. Direct3D 11 needs nothing extra.

## Good to know

- The editor writes `Scripts.vcxproj` and overwrites changes made to it. Add scripts to `assets/scripts` instead.
- `obj` holds compiled scripts. It is not in git and is made again when needed.
- For the engine itself, see its [README](https://github.com/ClementBarbisan/4DEditor#readme), the [C++ scripting guide](https://github.com/ClementBarbisan/4DEditor/blob/main/docs/Cpp.md) and the [reference](https://github.com/ClementBarbisan/4DEditor/blob/main/docs/Reference.md).
