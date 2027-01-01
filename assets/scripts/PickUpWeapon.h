#pragma once
#include "4DSpace.h"

struct PickUpWeapon : Behaviour {
    float speed = 90;            // degrees per second. The Inspector shows this comment as a tip

    void Reflect(Visitor& v) override;
    void Start(Scene& scene) override;
    void Update(Scene& scene, float dt) override;
    void OnCollision(Scene& scene, GameObject& other) override;
};
