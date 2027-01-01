#pragma once
#include "4DSpace.h"

struct Weapon;

// The weapons that a player carries, and which one is in the hand. It puts them into the hands of the other players too.
// The object that hangs on the right hand in the prefab of the player shows where the grip belongs; the weapons take its place.
struct Arsenal : Behaviour {
    static constexpr int kSlots = 6;
    Prefab weapons[kSlots] = { "Pistol", "Revolver", "SMG", "Assault Rifle", "Shotgun", "Sniper Rifle" };
    int current = 0;                // the slot of the weapon in the hand, from 0

    void Reflect(Visitor& v) override;
    void Start(Scene& scene) override;
    void Update(Scene& scene, float dt) override;
    void OnInput(Scene& scene, const InputEvent& e) override;

    static Weapon* Held(GameObject& player);                        // what is in this player's hand, or null
    static bool IsAlive(const Scene& scene, int player);            // as that player's machine says
    static constexpr int kPlayers = NetSession::kMaxPlayers;
    Transform4 grip;                // the place of a weapon in the figure at rest

private:
    void Equip(Scene& scene, GameObject& player, const std::string& name);
    std::string missing;            // a prefab that could not be loaded, to say so only once
};
