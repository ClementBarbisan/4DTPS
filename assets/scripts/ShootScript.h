#pragma once
#include "4DSpace.h"

struct ShootScript : Behaviour {
    float force = 90;
    std::string bulletPrefab = "Bullet";

    void Reflect(Visitor& v) override;
    void Start(Scene& scene) override;
    void Update(Scene& scene, float dt) override;
    void OnCollision(Scene& scene, GameObject& other) override;
};
