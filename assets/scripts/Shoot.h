#pragma once
#include "4DSpace.h"

struct Shoot : Behaviour {
    float speed = 90;
    RayHit hit;
    Prefab particle = "Sparks";

    void Reflect(Visitor& v) override;
    void Start(Scene& scene) override;
    void Update(Scene& scene, float dt) override;
    void OnInput(Scene& scene, const InputEvent& e);
    void OnCollision(Scene& scene, GameObject& other) override;
};
