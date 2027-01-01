#pragma once
#include "4DSpace.h"
#include <map>

struct Weapon;

// How the players hold their weapons, and the movement of a shot. A pistol hangs in the right hand; a shot lifts it towards the target, kicks back and lets
// it sink again. Both hands hold a rifle in front of the chest and bring it up. Only the arms move, so the figure can walk, run and jump meanwhile.
// It is apart from Shoot because it also moves the arms of the other players, which goes on when this one is dead.
struct ShootAnimation : Behaviour {
    float raise = 0.08f;        // seconds until the weapon is up
    float hold = 0.6f;          // seconds that it stays up after the last shot

    void Reflect(Visitor& v) override;
    void Start(Scene& scene) override;
    void Update(Scene& scene, float dt) override;

    // Tells every machine that this player shoots at a place in the world
    static void Play(Scene& scene, const Vec4& target);

private:
    struct Arm { Vec4 target; float time = 1000, up = 0; };     // time: since the gun fired, negative while it still comes up. up: how far a rifle is raised, 0 to 1
    std::map<int, Arm> arms;                            // by the number of the player
    bool turned = false, faced = false;                 // turned: the character looks where the camera looks. faced: whether it did so before

    void Face(bool on);
    void HoldRifle(GameObject& figure, Humanoid& humanoid, Weapon& weapon, Arm& arm, bool alive, bool lower, float dt);
};
