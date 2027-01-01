#include "Shoot.h"
#include "Arsenal.h"
#include "Player.h"
#include "ShootAnimation.h"
#include "Weapon.h"
#include <map>
#include <random>

SCRIPT(Shoot)

// The values that the Inspector shows and scenes keep.
void Shoot::Reflect(Visitor& v) {
    v.Float("Speed", speed);
    v.PrefabRef("Particle", particle);
}

// Once, when the game starts or the object appears.
void Shoot::Start(Scene& scene) {
    Net::On(scene, "damage", this, [&scene](int from, const Json& a) {
        GameObject* target = ObjectAt(scene, a, 0);
        if (auto* d = target ? target->Get<Destructible>() : nullptr)
            d->Damage(scene, NumberAt(a, 1), VectorAt(a, 2));
        });
}

// Every frame. dt: the seconds since the last one.
void Shoot::Update(Scene& scene, float dt) {
    if (dt <= 0) return;
    wait = std::max(wait - dt, 0.0f);
    const Weapon* weapon = Arsenal::Held(*owner);
    if (wait > 0 || !(asked || (held && weapon && weapon->automatic))) return;
    asked = false;
    Fire(scene);
}

void Shoot::OnInput(Scene& scene, const InputEvent& e) {
    if (e.action != "Shoot") return;
    if (e.phase == InputEvent::Start) { held = true; asked = wait < 0.15f; }        // a click that comes a little too early still counts
    if (e.phase == InputEvent::Cancel) held = false;
}

// A random direction inside a cone around the view. It stays in the slice that the player sees.
static Vec4 Scatter(const GameObject& camera, float degrees) {
    static std::mt19937 random{ std::random_device{}() };
    if (degrees <= 0) return camera.Forward();
    std::uniform_real_distribution<float> any(0, 1);
    const float turn = any(random) * 2 * kPi, away = std::tan(degrees * kDeg) * std::sqrt(any(random));
    return Normalize(camera.Forward() + camera.Right() * (std::cos(turn) * away) + camera.Up() * (std::sin(turn) * away));
}

void Shoot::Fire(Scene& scene) {
    if (!mainCamera) return;
    const Weapon plain, *held = Arsenal::Held(*owner), &weapon = held ? *held : plain;      // without an Arsenal it is a plain pistol
    wait = 1 / std::max(weapon.rate, 0.1f);
    const Vec4 eye = mainCamera->WorldPosition(), look = mainCamera->Forward();
    ShootAnimation::Play(scene, eye + look * weapon.range);

    // All pellets that hit the same object are one hit, so that a shotgun sends one message and makes one hole
    struct Hits { RayHit first; int count = 0; };
    std::map<uint64_t, Hits> all;
    QueryFilter others; others.ignore = { owner };      // not myself
    for (int i = 0; i < std::max(weapon.pellets, 1); i++) {
        RayHit hit;
        if (!Raycast(scene, eye, Scatter(*mainCamera, weapon.spread), weapon.range, hit, 0, others) || !hit.object) continue;
        if (auto* sparks = particle.Spawn(scene, hit.point, hit.normal.AsUp())) Net::Share(scene, *sparks);
        Hits& it = all[hit.object->id];
        if (!it.count++) it.first = hit;
    }
    for (auto& [id, it] : all) {
        GameObject& target = *it.first.object;
        const int damage = weapon.damage * it.count, who = Net::Owner(scene, target);
        LOG_INFO("Hit %s with %d of %d for %d", target.name.c_str(), it.count, weapon.pellets, damage);
        if (auto* player = target.Get<Player>()) player->health -= damage;              // a Player on this machine
        else if (&target == Net::Player(scene, who))                                    // somebody else's player
            Net::Send(scene, "hurt", Arguments(damage, it.first.point, it.first.normal), who);
        if (target.Get<Destructible>())
            Net::Send(scene, "damage", Arguments(target, damage * weapon.building, it.first.point));
        if (auto* wall = target.Get<Carvable>(); wall && weapon.hole > 0)
            wall->Carve(scene, it.first.point, look, weapon.hole);
    }
}

// Something touches this object. It needs a Collider.
void Shoot::OnCollision(Scene& scene, GameObject& other) {
}
