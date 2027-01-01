#include "Weapon.h"
#include "Arsenal.h"
#include "Player.h"
#include <random>

SCRIPT(Weapon)

// The values that the Inspector shows and scenes keep.
void Weapon::Reflect(Visitor& v) {
    v.Int("Damage", damage);
    v.Float("Building Damage", building, 0.05f, 0, 100);
    v.Float("Shots Per Second", rate, 0.1f, 0.1f, 30);
    v.Bool("Automatic", automatic);
    v.Int("Pellets", pellets);
    v.Float("Spread", spread, 0.05f, 0, 45);
    v.Float("Range", range, 1, 1, 1000);
    v.Float("Hole Size", hole, 0.05f, 0, 20);
    v.Float("Kick", kick, 0.01f, 0, 0.9f);
    v.Bool("Two Handed", twoHanded);
    v.Float("Front Hand", support, 0.01f, 0, 2);
    v.Float("Raise Time", raise, 0.01f, 0.01f, 1);
    v.Float("Hold Time", hold, 0.01f, 0.1f, 10);
    v.PrefabRef("Particle", particle);
}

// Once, when the game starts or the object appears.
void Weapon::Start(Scene& scene) {
    Net::On(scene, "shot", this, [this](int from, const Json& a) {
        if (!Holder()) return;
        Arm& arm = arms[from];
        arm.target = VectorAt(a, 0);
        arm.time = arm.time <= hold ? 0 : -raise;
    });
}

Player* Weapon::Holder() const {
    for (GameObject* o = owner->parent; o; o = o->parent) if (auto* player = o->Get<Player>()) return player;
    return nullptr;
}

// Every frame. dt: the seconds since the last one.
void Weapon::Update(Scene& scene, float dt) {
    if (dt <= 0) return;
    wait = std::max(wait - dt, 0.0f);
    Player* player = Holder();
    if (player) Animate(scene, *player, dt);
    if (!player || player->health <= 0) { held = asked = false; return; }       // on the ground, or the holder is dead
    if (wait > 0 || !(asked || (held && automatic))) return;
    asked = false;
    Fire(scene, *player);
}

void Weapon::OnInput(Scene& scene, const InputEvent& e) {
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

void Weapon::Fire(Scene& scene, Player& player) {
    if (!mainCamera) return;
    wait = 1 / std::max(rate, 0.1f);
    const Vec4 eye = mainCamera->WorldPosition(), look = mainCamera->Forward();
    Net::Send(scene, "shot", Arguments(eye + look * range));       // every machine shows it

    // All pellets that hit the same object are one hit, so that a shotgun sends one message and makes one hole
    struct Hits { RayHit first; int count = 0; };
    std::map<uint64_t, Hits> all;
    QueryFilter others; others.ignore = { player.owner, owner };      // not myself
    for (int i = 0; i < std::max(pellets, 1); i++) {
        RayHit hit;
        if (!Raycast(scene, eye, Scatter(*mainCamera, spread), range, hit, 0, others) || !hit.object) continue;
        if (auto* sparks = particle.Spawn(scene, hit.point, hit.normal.AsUp())) Net::Share(scene, *sparks);
        Hits& it = all[hit.object->id];
        if (!it.count++) it.first = hit;
    }
    for (auto& [id, it] : all) {
        GameObject& target = *it.first.object;
        const int total = damage * it.count, who = Net::Owner(scene, target);
        LOG_INFO("Hit %s with %d of %d for %d", target.name.c_str(), it.count, pellets, total);
        if (auto* victim = target.Get<Player>()) victim->health -= total;              // a Player on this machine
        else if (&target == Net::Player(scene, who))                                    // somebody else's player
            Net::Send(scene, "hurt", Arguments(total, it.first.point, it.first.normal), who);
        if (target.Get<Destructible>())
            Net::Send(scene, "damage", Arguments(target, total * building, it.first.point));
        if (auto* wall = target.Get<Carvable>(); wall && hole > 0)
            wall->Carve(scene, it.first.point, look, hole);
    }
}

// The arm would reach through the body if the character looked away from the target.
static void Face(Player& player, bool on) {
    auto* controller = player.owner->Get<ThirdPersonController>();
    if (!controller || on == player.turned) return;
    if (on) player.faced = controller->faceCamera;
    controller->faceCamera = on ? true : player.faced;
    player.turned = on;
}

// How far the last shot still pushes the weapon back, in arm lengths
static float Recoil(const Weapon* weapon, float time) {
    return time < 0 ? 0 : (weapon ? weapon->kick : 0.3f) * std::min(time / 0.03f, 1.0f) * std::exp(-10 * time);
}

void Weapon::Animate(Scene& scene, Player& self, float dt) {
    const int me = Net::Me(scene);
    for (int id = 1; id <= Arsenal::kPlayers; id++) {
        GameObject* player = id == me ? self.owner : Net::Player(scene, id);
        GameObject* figure = player ? FigureOf(*player) : nullptr;
        auto* humanoid = figure ? figure->Get<Humanoid>() : nullptr;
        if (!humanoid) { arms.erase(id); continue; }
        Arm& arm = arms[id];
        arm.time += dt;
        Weapon* weapon = id == me ? this : Arsenal::Held(*player);
        const bool alive = id == me ? self.health > 0 : Arsenal::IsAlive(scene, id);
        const bool lower = arm.time > hold || !alive;
        const bool rifle = weapon && weapon->twoHanded;
        auto& goal = humanoid->hands[1];
        const bool rests = lower && (rifle ? arm.up <= 0 : goal.part <= 0);
        if (id == me) {
            Face(self, !rests);
            if (!rests && mainCamera) arm.target = mainCamera->WorldPosition() + mainCamera->Forward() * Length(arm.target - mainCamera->WorldPosition());     // follows the view
        }
        if (rifle) { HoldRifle(*figure, *humanoid, *weapon, arm, alive, lower, dt); continue; }

        arm.up = 0;
        humanoid->Aim(humanoid->hands[0], nullptr);
        Vec4 shoulder, elbow, hand;
        if (rests || !BonePlace(*figure, Human::RightUpperArm, shoulder) || !BonePlace(*figure, Human::RightForearm, elbow) || !BonePlace(*figure, Human::RightHand, hand)) {
            humanoid->Aim(goal, nullptr);
            continue;
        }
        const float length = Length(elbow - shoulder) + Length(hand - elbow);
        const Vec4 place = shoulder + Normalize(arm.target - shoulder) * (length * (1 - Recoil(weapon, arm.time)));
        humanoid->Aim(goal, lower ? nullptr : &place);
        if (lower) goal.at = place;                                         // the Humanoid lets the arm sink; until it is down it still follows the target
        else goal.part = std::min(goal.part + dt / raise, 1.0f);
    }
}

void Weapon::HoldRifle(GameObject& figure, Humanoid& humanoid, Weapon& weapon, Arm& arm, bool alive, bool lower, float dt) {
    Vec4 right, left, elbow, wrist;
    const Model* model = BonesOf(figure);
    auto* bone = weapon.owner->Get<BoneAttachment>();
    if (!model || !bone || !bone->ready || !BonePlace(figure, Human::RightUpperArm, right) || !BonePlace(figure, Human::LeftUpperArm, left)
        || !BonePlace(figure, Human::RightForearm, elbow) || !BonePlace(figure, Human::RightHand, wrist)) return;
    if (!weapon.gripped) { weapon.grip = Orthonormalize(bone->home.m); weapon.gripped = true; }
    arm.up = std::clamp(arm.up + (lower ? -dt / 0.25f : dt / raise), 0.0f, 1.0f);
    const float length = Length(elbow - right) + Length(wrist - elbow), high = arm.up * arm.up * (3 - 2 * arm.up), back = Recoil(&weapon, arm.time);
    const Vec4 up = Normalize(figure.Up()), ahead = Normalize(figure.Forward()) * (FacesBack(figure) ? -1.0f : 1.0f), across = Normalize(left - right);

    // At rest in front of the belly, the barrel down and to the left; raised below the chin, along the line to the target.
    const Vec4 aim = arm.up > 0 ? Normalize(arm.target - right) : ahead;
    const Vec4 rest = ahead * 0.5f - up * 0.5f + across * 0.2f, raised = aim * (0.55f - back) - up * 0.35f + across * 0.3f;
    const Vec4 way = Normalize(Lerp(Normalize(ahead * 0.7f - up * 0.45f + across * 0.55f), Normalize(aim + up * (back * 0.5f)), high));
    const Vec4 place = right + Lerp(rest, raised, high) * length;
    // The dead let go: the arms sink, and with them the weapon goes back to how it hangs in the hand.
    auto& goal = humanoid.hands[1];
    humanoid.Aim(goal, alive ? &place : nullptr);
    goal.at = place;

    // The forearm does not point where the barrel should, so the weapon turns in the hand.
    const int index = bone->Find(model->skeleton);
    const auto bones = BonePlaces(figure);
    if (index < 0 || index >= (int)bones.size()) return;
    const Affine4 hand = bones[index] * Inverse(model->skeleton.place * model->skeleton.Places(model->skeleton.Rest())[index]);
    const Mat4 turned = Orthonormalize(hand.m), now = turned * weapon.grip;
    const float part = goal.part;
    const Vec4 front = Normalize(Lerp(now.Col(2), way, part));
    Mat4 turn = RotateTowards(now.Col(2), front);
    const Vec4 top = turn * now.Col(1), level = Normalize(up - front * Dot(up, front));
    turn = RotateTowards(top, Normalize(Lerp(top, level, part))) * turn;
    bone->home.m = Transpose(turned) * (turn * now);

    // The left hand below the barrel. The goal is the wrist, the palm is a little further.
    const Vec4 handle = hand.Point(bone->home.t) + front * weapon.support;
    const Vec4 palm = handle - Normalize(handle - left) * (length * 0.25f);
    humanoid.Aim(humanoid.hands[0], alive ? &palm : nullptr);
    humanoid.hands[0].at = palm;
}
