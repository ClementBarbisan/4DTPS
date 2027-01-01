#pragma once
#include "4DSpace.h"

struct Player : Behaviour {
    int intialHealth = 100;
    int health;
    int doubleJump;
	Ref<Rigidbody> body = nullptr;
    float jumpHeight = 6.5;
	Ref<GameObject> weaponParent = nullptr;
    Ref<GameObject> weapon = nullptr;
    bool turned = false, faced = false;     // turned: the weapon makes the character look where the camera looks. faced: whether it did so before


    void Reflect(Visitor& v) override;
    void Start(Scene& scene) override;
    void Update(Scene& scene, float dt) override;
    void OnInput(Scene& scene, const InputEvent& e) override;
    void OnCollision(Scene& scene, GameObject& other) override;
	void PickUpWeapon(Scene& scene, GameObject& other);
};
