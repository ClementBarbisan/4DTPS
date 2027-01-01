#pragma once
#include "4DSpace.h"

struct PickUpWeapon : Behaviour {

    void Reflect(Visitor& v) override;
    void Start(Scene& scene) override;
    void Update(Scene& scene, float dt) override;
    void OnCollision(Scene& scene, GameObject& other) override;
};
