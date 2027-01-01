#pragma once
#include "4DSpace.h"

// Does nothing any more: each Weapon moves the arms by itself. It is only here for objects that still have this component.
struct ShootAnimation : Behaviour {
    void Reflect(Visitor& v) override;
};
