#include "Player.h"
#include "Shoot.h"
#include "Weapon.h"

SCRIPT(Player)

// The values that the Inspector shows and scenes keep.
void Player::Reflect(Visitor& v) {
    v.Int("Initial Health", intialHealth);
    v.Float("Jump Height", jumpHeight);
	v.ComponentRef("Body", body);
    v.ComponentRef("Weapon", weapon);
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

void Player::OnInput(Scene& scene, const InputEvent& e) {
    if (e.action != "Jump") return;
    if (e.phase == InputEvent::Start) {
        if (body->grounded && doubleJump > 0) {
            body->velocity.y = 0;
            doubleJump--;
        }
        else if (body->grounded == false && doubleJump == 0) {
            body->velocity.y = jumpHeight;
            doubleJump = 1;  // Reset double jump when landing
        }
        LOG_INFO("Pressed on %s", e.device.c_str());
    }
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

void Player::PickUpWeapon(Scene& scene, GameObject& other) {
	if (auto* weaponOther = other.Get<Weapon>()) {
		other.SetParent(weaponParent, false); // Set the weapon's parent to the player's weapon paren
		// Add the weapon to the player's inventory or perform any necessary logic
		LOG_INFO("Picked up weapon: %s", other.name.c_str());
		// Optionally, you can destroy the weapon object after picking it up
		scene.Destroy(*weapon);
        weapon = other; // Store the reference to the picked-up weapon
    }
}
