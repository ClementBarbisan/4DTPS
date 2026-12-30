#include "ShootScript.h"

SCRIPT(ShootScript)

// The values that the Inspector shows and scenes keep.
void ShootScript::Reflect(Visitor& v) {
    v.Float("Force", force);
    v.Text("Bullet Prefab", bulletPrefab);
}

// Once, when the game starts or the object appears.
void ShootScript::Start(Scene& scene) {
}

// Every frame. dt: the seconds since the last one.
void ShootScript::Update(Scene& scene, float dt) {
    if (Input::Pressed(Key::MouseLeft) || Input::Pressed(Key::VRRightTrigger)) {
        // Towards what the crosshair points at
        QueryFilter others; others.ignore = { owner->parent };
        RayHit hit; Vec4 look = mainCamera->Forward(), eye = mainCamera->WorldPosition();
        Vec4 target = Raycast(scene, eye, look, 200, hit, 0, others) ? hit.point : eye + look * 200;
        Vec4 forward = Normalize(target - WorldPosition());
        GameObject* bullet = scene.SpawnPrefab(bulletPrefab, WorldPosition() + forward / 2.0f);
        Net::Share(scene, *bullet);                                 // the others see it too
        if (auto* rb = bullet->Get<Rigidbody>()) {
            rb->velocity = forward * force;
        }
    }

}

// Something touches this object. It needs a Collider.
void ShootScript::OnCollision(Scene& scene, GameObject& other) {
}
