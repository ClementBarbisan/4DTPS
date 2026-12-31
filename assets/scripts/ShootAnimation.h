#pragma once
#include "4DSpace.h"
#include <map>

// The movement of a shot: the right arm lifts the gun towards the target, kicks back and comes down again. Only the arm moves, so the figure
// can walk, run and jump meanwhile. It is apart from Shoot because it also moves the arms of the other players, which goes on when this one is dead.
struct ShootAnimation : Behaviour {
    float raise = 0.08f;        // seconds until the arm is up
    float hold = 0.6f;          // seconds that it stays up after the last shot
    float kick = 0.3f;          // how far the shot pushes the hand back, in arm lengths

    void Reflect(Visitor& v) override;
    void Start(Scene& scene) override;
    void Update(Scene& scene, float dt) override;

    // Tells every machine that this player shoots at a place in the world
    static void Play(Scene& scene, const Vec4& target);

private:
    struct Shot { Vec4 target; float time = 0; };       // time: since the gun fired, negative while the arm still comes up
    std::map<int, Shot> shots;                          // by the number of the player
    bool turned = false, faced = false;                 // turned: the character looks where the camera looks. faced: whether it did so before

    void Face(bool on);
};
