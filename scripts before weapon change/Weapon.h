#pragma once
#include "4DSpace.h"

// What one weapon can do. It is on the top object of a weapon prefab, whose middle is the grip: the barrel points along Z, the sights are on the Y side.
struct Weapon : Behaviour {
    int damage = 10;                // to a player, for each pellet
    float building = 2.5f;          // times as much to something that breaks
    float rate = 6;                 // shots per second, at most
    bool automatic = false;         // goes on while the button is held
    int pellets = 1;                // rays of one shot
    float spread = 0;               // degrees that a pellet can miss the crosshair by
    float range = 250;
    float hole = 1.5f;              // how wide the hole in a wall is
    float kick = 0.3f;              // how far the shot pushes the hand back, in arm lengths
    bool twoHanded = false;         // both hands hold it, also between the shots
    float support = 0.2f;           // how far in front of the grip the left hand is

    void Reflect(Visitor& v) override;
};
