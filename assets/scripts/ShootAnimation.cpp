#include "ShootAnimation.h"
#include "Arsenal.h"
#include "Player.h"
#include "Weapon.h"

SCRIPT(ShootAnimation)

// The values that the Inspector shows and scenes keep.
void ShootAnimation::Reflect(Visitor& v) {
    v.Float("Raise Time", raise, 0.01f, 0.01f, 1);
    v.Float("Hold Time", hold, 0.01f, 0.1f, 10);
}

void ShootAnimation::Play(Scene& scene, const Vec4& target) {
    Net::Send(scene, "shot", Arguments(target));
}

// Once, when the game starts or the object appears.
void ShootAnimation::Start(Scene& scene) {
    Net::On(scene, "shot", this, [this](int from, const Json& a) {
        Arm& arm = arms[from];
        arm.target = VectorAt(a, 0);
        arm.time = arm.time <= hold ? 0 : -raise;
    });
}

// The arm would reach through the body if the character looked away from the target.
void ShootAnimation::Face(bool on) {
    auto* controller = Get<ThirdPersonController>();
    if (!controller || on == turned) return;
    if (on) faced = controller->faceCamera;
    controller->faceCamera = on ? true : faced;
    turned = on;
}

// How far the last shot still pushes the weapon back, in arm lengths
static float Recoil(const Weapon* weapon, float time) {
    return time < 0 ? 0 : (weapon ? weapon->kick : 0.3f) * std::min(time / 0.03f, 1.0f) * std::exp(-10 * time);
}

// Every frame. dt: the seconds since the last one.
void ShootAnimation::Update(Scene& scene, float dt) {
    if (dt <= 0) return;
    const int me = Net::Me(scene);
    for (int id = 1; id <= Arsenal::kPlayers; id++) {
        GameObject* player = id == me ? owner : Net::Player(scene, id);
        GameObject* figure = player ? FigureOf(*player) : nullptr;
        auto* humanoid = figure ? figure->Get<Humanoid>() : nullptr;
        if (!humanoid) { arms.erase(id); continue; }
        Arm& arm = arms[id];
        arm.time += dt;
        auto* weapon = Arsenal::Held(*player);
        const auto* self = id == me ? Get<Player>() : nullptr;
        const bool alive = self ? self->health > 0 : Arsenal::IsAlive(scene, id);
        const bool lower = arm.time > hold || !alive;
        const bool rifle = weapon && weapon->twoHanded;
        auto& goal = humanoid->hands[1];
        const bool rests = lower && (rifle ? arm.up <= 0 : goal.part <= 0);
        if (id == me) {
            Face(!rests);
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

void ShootAnimation::HoldRifle(GameObject& figure, Humanoid& humanoid, Weapon& weapon, Arm& arm, bool alive, bool lower, float dt) {
    Vec4 right, left, elbow, wrist;
    const Model* model = BonesOf(figure);
    auto* bone = weapon.owner->Get<BoneAttachment>();
    if (!model || !bone || !BonePlace(figure, Human::RightUpperArm, right) || !BonePlace(figure, Human::LeftUpperArm, left)
        || !BonePlace(figure, Human::RightForearm, elbow) || !BonePlace(figure, Human::RightHand, wrist)) return;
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
    const auto* arsenal = Get<Arsenal>();
    const Mat4 turned = Orthonormalize(hand.m), now = turned * (arsenal ? arsenal->grip.rotation : Mat4());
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
