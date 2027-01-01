#include "Weapon.h"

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
}
