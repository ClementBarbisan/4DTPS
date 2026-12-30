#include "Player.h"
#include "ShootScript.h"

SCRIPT(Player)

// The values that the Inspector shows and scenes keep.
void Player::Reflect(Visitor& v) {
    v.Float("Speed", speed);
    v.Int("Initial Health", intialHealth);
    v.Int("Health", health);
}

// Once, when the game starts or the object appears.
void Player::Start(Scene& scene) {
    health = intialHealth;
    // Another machine tells that this player was hit there
    Net::On(scene, "hurt", this, [this](int from, const Json& a) {
        health -= (int)NumberAt(a, 0);
        if (health <= 0)
        {
            std::string error;
            owner->Get<Animator>()->SetValue("Death", true, error);
            owner->Get<ThirdPersonController>()->enabled = false;
            owner->Get<ShootScript>()->enabled = false;
        }
        LOG_INFO("Player health: %d", health);
    });
}

// Every frame. dt: the seconds since the last one.
void Player::Update(Scene& scene, float dt) {
}

// Something touches this object. It needs a Collider.
void Player::OnCollision(Scene& scene, GameObject& other) {
    health -= 1;
    if (health <= 0)
    {
        std::string error;
        owner->Get<Animator>()->SetValue("Death", true, error);
        owner->Get<ThirdPersonController>()->enabled = false;
        owner->Get<ShootScript>()->enabled = false;
    }
    LOG_INFO("Player health: %d", health);
}
