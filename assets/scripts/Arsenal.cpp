#include "Arsenal.h"
#include "Player.h"
#include "Weapon.h"

SCRIPT(Arsenal)

static std::string ValueName(int player) { return "weapon " + std::to_string(player); }
static BoneAttachment* InRightHand(GameObject& o) {
    auto* b = o.destroyed ? nullptr : o.Get<BoneAttachment>();
    return b && b->bone == Human::RightHand ? b : nullptr;
}

// The values that the Inspector shows and scenes keep.
void Arsenal::Reflect(Visitor& v) {
    static const char* names[kSlots] = { "Weapon 1", "Weapon 2", "Weapon 3", "Weapon 4", "Weapon 5", "Weapon 6" };
    for (int i = 0; i < kSlots; i++) v.PrefabRef(names[i], weapons[i]);
}

// Once, when the game starts or the object appears.
void Arsenal::Start(Scene& scene) {
    GameObject* figure = FigureOf(*owner);
    bool found = false;
    if (figure) for (auto& c : figure->children) if (!found && InRightHand(*c)) { grip = c->transform; found = true; }
    if (!found) LOG_WARN("Arsenal on '%s': nothing hangs on its right hand, so weapons appear in its middle", owner->name.c_str());
}

Weapon* Arsenal::Held(GameObject& player) {
    GameObject* figure = FigureOf(player);
    if (figure) for (auto& c : figure->children) if (!c->destroyed) if (auto* w = c->Get<Weapon>()) return w;
    return nullptr;
}

bool Arsenal::IsAlive(const Scene& scene, int player) {
    const Json value = Net::Get(scene, ValueName(player));
    return value.arr.size() < 2 || BoolAt(value, 1);
}

// Each machine makes the weapons of all players by itself, so they need no network object.
void Arsenal::Equip(Scene& scene, GameObject& player, const std::string& name) {
    GameObject* figure = FigureOf(player);
    if (!figure || name.empty() || name == missing) return;
    if (auto* w = Held(player)) if (w->owner->name == name) return;
    GameObject* weapon = scene.SpawnPrefab(name, {});
    if (!weapon) { missing = name; return; }
    for (auto& c : figure->children) if (InRightHand(*c)) scene.Destroy(*c);
    scene.Reparent(*weapon, figure);
    weapon->name = name;
    weapon->transform.position = grip.position;
    weapon->transform.rotation = grip.rotation;
    auto* bone = weapon->Add<BoneAttachment>();
    bone->bone = Human::RightHand;
    bone->home = weapon->transform.Local();         // by itself it would take the place in the hand as it is now, in the middle of a movement
    bone->started = bone->ready = true;
}

void Arsenal::OnInput(Scene& scene, const InputEvent& e) {
    const auto* self = Get<Player>();
    if (e.phase != InputEvent::Start || (self && self->health <= 0)) return;
    for (int i = 0; i < kSlots; i++) if (weapons[i] && e.action == "Weapon " + std::to_string(i + 1)) current = i;
    const int step = e.action == "Next Weapon" ? 1 : e.action == "Previous Weapon" ? kSlots - 1 : 0;
    for (int i = 0; step && i < kSlots; i++) {              // past empty slots
        current = (current + step) % kSlots;
        if (weapons[current]) break;
    }
}

// Every frame. dt: the seconds since the last one.
void Arsenal::Update(Scene& scene, float dt) {
    const auto* self = Get<Player>();
    const bool alive = !self || self->health > 0;
    const int me = Net::Me(scene);
    Net::Set(scene, ValueName(me), Arguments(weapons[current].name, alive));        // sends it only when it is new, and tells those who join later
    for (int i = 1; i <= kPlayers; i++) {
        GameObject* player = i == me ? owner : Net::Player(scene, i);
        const Json value = player ? Net::Get(scene, ValueName(i)) : Json();
        if (value.arr.size() > 0) Equip(scene, *player, TextAt(value, 0));
    }
    if (alive) scene.hud.push_back(std::to_string(current + 1) + "  " + weapons[current].name);
}
