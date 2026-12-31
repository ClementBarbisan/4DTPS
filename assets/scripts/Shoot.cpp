#include "Shoot.h"
#include "Player.h"
#include "ShootAnimation.h"

SCRIPT(Shoot)

// The values that the Inspector shows and scenes keep.
void Shoot::Reflect(Visitor& v) {
    v.Float("Speed", speed);
    v.PrefabRef("Particle", particle);
}

// Once, when the game starts or the object appears.
void Shoot::Start(Scene& scene) {
}

// Every frame. dt: the seconds since the last one.
void Shoot::Update(Scene& scene, float dt) {
}

void Shoot::OnInput(Scene& scene, const InputEvent& e) {
    if (e.action != "Shoot") return;
    if (e.phase == InputEvent::Start) {
        QueryFilter others; others.ignore = { owner };      // not myself
        if (mainCamera) ShootAnimation::Play(scene, mainCamera->WorldPosition() + mainCamera->Forward() * 250);
        if (mainCamera && Raycast(scene, mainCamera->WorldPosition(), mainCamera->Forward(), 250, hit, 0, others) && hit.object)     // the line stays for 2 seconds
        {
            LOG_INFO("Hit %s", hit.object->name.c_str());
            const int who = Net::Owner(scene, *hit.object);
            auto* sparks = particle.Spawn(scene, hit.point, hit.normal.AsUp());
            Net::Share(scene, *sparks);
            if (auto* player = hit.object->Get<Player>()) {
                player->health -= 10;
            }// a Player on this machine
            else if (hit.object == Net::Player(scene, who)) {                             // somebody else's player
                Net::Send(scene, "hurt", Arguments(10, hit.point, hit.normal), who);
                LOG_INFO("Hurt player %d", who);
            }
        }
        LOG_INFO("Pressed on %s", e.device.c_str());
    }
}

// Something touches this object. It needs a Collider.
void Shoot::OnCollision(Scene& scene, GameObject& other) {
}
