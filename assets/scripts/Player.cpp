#include "Player.h"
#include "Shoot.h"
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
    Net::On(scene, "hurt", this, [this, &scene](int from, const Json& a) {
        if (health <= 0) return;                    // already dead
        health -= (int)NumberAt(a, 0);              // Update notices when it reaches 0
        LOG_INFO("Player health: %d", health);
    });
}

// Every frame. dt: the seconds since the last one.

void Player::Update(Scene& scene, float dt) {
    auto* controller = owner->Get<ThirdPersonController>();
    if (health <= 0 && controller && controller->enabled)       // once: a dead player no longer moves or shoots
    {
        controller->enabled = false;
        if (auto* shoot = owner->Get<Shoot>()) shoot->enabled = false;
        if (auto* coll = owner->Get<Collider>()) coll->enabled = false;
        if (auto* body = owner->Get<Rigidbody>()) body->kinematic = true;     // stays where it died
        std::string error;
        if (auto* animator = owner->Get<Animator>(); animator && !animator->SetValue("Death", true, error)) LOG_WARN("No death animation: %s", error.c_str());
    }
}

// Something touches this object. It needs a Collider.
void Player::OnCollision(Scene& scene, GameObject& other) {
}
