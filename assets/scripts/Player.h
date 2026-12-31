#pragma once
#include "4DSpace.h"

struct Player : Behaviour {
    float speed = 90;
    int intialHealth = 100;
    int health;
    

    void Reflect(Visitor& v) override;
    void Start(Scene& scene) override;
    void Update(Scene& scene, float dt) override;
    void OnCollision(Scene& scene, GameObject& other) override;
};
