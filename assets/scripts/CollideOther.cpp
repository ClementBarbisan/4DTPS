#include "CollideOther.h"
#include "Player.h"

SCRIPT(CollideOther)

// The values that the Inspector shows and scenes keep.
void CollideOther::Reflect(Visitor& v) {
    v.Float("Speed", speed);
}

// Once, when the game starts or the object appears.
void CollideOther::Start(Scene& scene) {
}

// Every frame. dt: the seconds since the last one.
void CollideOther::Update(Scene& scene, float dt) {
    Rotate(XW, speed * dt);
}

// Something touches this object. It needs a Collider.
void CollideOther::OnCollision(Scene& scene, GameObject& other) {
    const int hit = Net::Owner(scene, other);
    if (auto* player = other.Get<Player>()) {                       // the player of this machine
        player->health -= 10;
        LOG_INFO("Player health: %d", player->health);
    } else if (&other == Net::Player(scene, hit)) {                 // the figure of another player: tell their machine
        Net::Send(scene, "hurt", Arguments(10), hit);
    }
}
