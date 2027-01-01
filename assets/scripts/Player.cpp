#include "Player.h"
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
    // A weapon hit something that breaks. Only the player listens: with every weapon listening it would count once for each of them
    Net::On(scene, "damage", this, [&scene](int from, const Json& a) {
        GameObject* target = ObjectAt(scene, a, 0);
        if (auto* d = target ? target->Get<Destructible>() : nullptr)
            d->Damage(scene, NumberAt(a, 1), VectorAt(a, 2));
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
        if (auto* coll = owner->Get<Collider>()) coll->enabled = false;
        if (auto* body = owner->Get<Rigidbody>()) body->kinematic = true;     // stays where it died
        std::string error;
        if (auto* animator = owner->Get<Animator>(); animator && !animator->SetValue("Death", true, error)) LOG_WARN("No death animation: %s", error.c_str());
    }
}

// Something touches this object. It needs a Collider.
void Player::OnCollision(Scene& scene, GameObject& other) {
}

// The weapon takes the place of the one in the right hand.
void Player::PickUpWeapon(Scene& scene, GameObject& other) {
	if (health <= 0 || !other.Get<Weapon>()) return;
	for (auto& child : owner->children) {
		auto* hand = child->Get<BoneAttachment>();
		if (child->destroyed || !hand || hand->bone != Human::RightHand) continue;
		GameObject* old = child.get();
		const Affine4 place = hand->home;
		if (auto* c = other.Get<Collider>()) c->enabled = false;      // it can't be picked up twice
		other.SetParent(owner, false);
		auto* bone = other.Add<BoneAttachment>();
		bone->bone = Human::RightHand;
		bone->home = place;
		bone->started = bone->ready = true;
		weapon = other;
		scene.Destroy(*old);
		LOG_INFO("Picked up weapon: %s", other.name.c_str());
		return;
	}
}
