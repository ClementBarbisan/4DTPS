#include "ShootAnimation.h"
#include "Player.h"

SCRIPT(ShootAnimation)

// The values that the Inspector shows and scenes keep.
void ShootAnimation::Reflect(Visitor& v) {
    v.Float("Raise Time", raise, 0.01f, 0.01f, 1);
    v.Float("Hold Time", hold, 0.01f, 0.1f, 10);
    v.Float("Kick", kick, 0.01f, 0, 0.9f);
}

void ShootAnimation::Play(Scene& scene, const Vec4& target) {
    Net::Send(scene, "shot", Arguments(target));
}

// Once, when the game starts or the object appears.
void ShootAnimation::Start(Scene& scene) {
    Net::On(scene, "shot", this, [this](int from, const Json& a) {
        const bool up = shots.count(from) > 0;
        shots[from] = { VectorAt(a, 0), up ? 0 : -raise };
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

// Every frame. dt: the seconds since the last one.
void ShootAnimation::Update(Scene& scene, float dt) {
    if (dt <= 0) return;
    const int me = Net::Me(scene);
    for (auto i = shots.begin(); i != shots.end();) {
        Shot& shot = i->second;
        shot.time += dt;
        GameObject* player = i->first == me ? owner : Net::Player(scene, i->first);
        GameObject* figure = player ? FigureOf(*player) : nullptr;
        auto* humanoid = figure ? figure->Get<Humanoid>() : nullptr;
        const auto* self = i->first == me ? Get<Player>() : nullptr;
        Vec4 shoulder, elbow, hand;
        const bool arm = humanoid && BonePlace(*figure, Human::RightUpperArm, shoulder) && BonePlace(*figure, Human::RightForearm, elbow) && BonePlace(*figure, Human::RightHand, hand);
        const bool lower = shot.time > hold || (self && self->health <= 0);
        if (!arm || (lower && humanoid->hands[1].part <= 0)) {
            if (humanoid) humanoid->Aim(humanoid->hands[1], nullptr);
            if (i->first == me) Face(false);
            i = shots.erase(i);
            continue;
        }
        if (i->first == me) {
            Face(true);
            if (mainCamera) shot.target = mainCamera->WorldPosition() + mainCamera->Forward() * Length(shot.target - mainCamera->WorldPosition());     // follows the view
        }
        const float length = Length(elbow - shoulder) + Length(hand - elbow);
        const float back = shot.time < 0 ? 0 : kick * std::min(shot.time / 0.03f, 1.0f) * std::exp(-10 * shot.time);
        const Vec4 place = shoulder + Normalize(shot.target - shoulder) * (length * (1 - back));
        auto& goal = humanoid->hands[1];
        humanoid->Aim(goal, lower ? nullptr : &place);
        if (lower) goal.at = place;                                         // the Humanoid lets the arm sink; until it is down it still follows the target
        else goal.part = std::min(goal.part + dt / raise, 1.0f);
        ++i;
    }
}
