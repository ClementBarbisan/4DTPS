#pragma once
#include "4DSpace.h"
#include <map>

struct Player;

// A weapon: what it can do, and the shots. It only fires in the hands of a player who is alive, so it must be somewhere below the object with the Player.
// It also moves the arms of whoever holds it: a pistol hangs in the right hand, a shot lifts it towards the target, kicks back and lets it sink again.
// Both hands hold a rifle in front of the chest and bring it up. Only the arms move, so the figure can walk, run and jump meanwhile.
// It is on the top object of a weapon prefab, whose middle is the grip: the barrel points along Z, the sights are on the Y side.
struct Weapon : Behaviour {
    int damage = 10;                // to a player, for each pellet
    float building = 2.5f;          // times as much to something that breaks
    float rate = 6;                 // shots per second, at most
    bool automatic = false;         // goes on while the button is held
    int pellets = 1;                // rays of one shot
    float spread = 0;               // degrees that a pellet can miss the crosshair by
    float range = 250;
    float hole = 1.5f;              // how wide the hole in a wall is
    float kick = 0.3f;              // how far the shot pushes the hand back, in arm lengths
    bool twoHanded = false;         // both hands hold it, also between the shots
    float support = 0.2f;           // how far in front of the grip the left hand is

    float raise = 0.08f;            // seconds until it is up
    float hold = 0.6f;              // seconds that it stays up after the last shot
    Prefab particle = "Sparks";     // where a shot hits

    void Reflect(Visitor& v) override;
    void Start(Scene& scene) override;
    void Update(Scene& scene, float dt) override;
    void OnInput(Scene& scene, const InputEvent& e) override;

    Player* Holder() const;         // the player of this machine who holds it, or null

private:
    float wait = 0;                 // seconds until it can fire again
    bool held = false, asked = false;       // held: the button is down. asked: it was pressed and the shot is still to come
    void Fire(Scene& scene, Player& player);

    struct Arm { Vec4 target; float time = 1000, up = 0; };     // time: since the gun fired, negative while it still comes up. up: how far a rifle is raised, 0 to 1
    std::map<int, Arm> arms;        // by the number of the player. The figures of other players have no scripts here, so the weapon of this machine's player moves their arms too
    Mat4 grip;                      // how it lies in the hand of the figure at rest
    bool gripped = false;           // grip is known
    void Animate(Scene& scene, Player& player, float dt);
    void HoldRifle(GameObject& figure, Humanoid& humanoid, Weapon& weapon, Arm& arm, bool alive, bool lower, float dt);
};
