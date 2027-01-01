#include "PickUpWeapon.h"
#include "Player.h"

SCRIPT(PickUpWeapon)

// The values that the Inspector shows and scenes keep.
void PickUpWeapon::Reflect(Visitor& v) {
    v.Float("Speed", speed);
}

// Once, when the game starts or the object appears.
void PickUpWeapon::Start(Scene& scene) {
}

// Every frame. dt: the seconds since the last one.
void PickUpWeapon::Update(Scene& scene, float dt) {
    Rotate(XW, speed * dt);
}

// Something touches this object. It needs a Collider.
void PickUpWeapon::OnCollision(Scene& scene, GameObject& other) {
	if (auto* player = other.Get<Player>()) {
		player->PickUpWeapon(scene, *owner);
	}
}
