#pragma once
#include "4DSpace.h"

// Does nothing any more: each Weapon fires by itself. It is only here for objects that still have this component.
struct Shoot : Behaviour {
    void Reflect(Visitor& v) override;
};
