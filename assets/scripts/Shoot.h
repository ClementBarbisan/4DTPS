#pragma once
#include "4DSpace.h"

// Fires the weapon that the Arsenal holds.
struct Shoot : Behaviour {
    float speed = 90;
    Prefab particle = "Sparks";

    void Reflect(Visitor& v) override;
    void Start(Scene& scene) override;
    void Update(Scene& scene, float dt) override;
    void OnInput(Scene& scene, const InputEvent& e) override;
    void OnCollision(Scene& scene, GameObject& other) override;

private:
    float wait = 0;                 // seconds until the weapon can fire again
    bool held = false, asked = false;       // held: the button is down. asked: it was pressed and the shot is still to come
    void Fire(Scene& scene);
};
