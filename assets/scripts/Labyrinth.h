#pragma once
#include "4DSpace.h"
#include <random>

// Builds a labyrinth around its object when the game starts, from models of the project. Put it on an empty object that stands on the ground.
// Every wall has a gap along W, each at another W. Who changes W until a wall is gone can walk through it.
// Every machine builds it by itself from the same seed, so that all players have the same one without sending its walls.
struct Labyrinth : Behaviour {
    static constexpr int kWalls = 3, kProps = 6, kLandmarks = 3, kWeapons = 6, kBuildings = 3;
    int columns = 8, rows = 8;      // cells along X and Z
    int seed = 0;                   // the same number always gives the same labyrinth. 0: another one in each game
    float cell = 5;                 // from the middle of one cell to the next
    float height = 5;               // of the walls. Players jump about 4.3
    float thickness = 1.2f;         // of the walls
    float range = 4;                // how far players can go along W inside, to both sides
    float gap = 2;                  // how long the gap of each wall is along W. A golem needs about 0.6
    float loops = 0.08f;            // which part of the other walls is left out. 0: without the gaps there would be exactly one way between two places
    bool placePlayers = true;       // the players begin in the corners, wherever their Start Spots are
    std::string walls[kWalls] = { "Wall_1-textured", "Wall_2-textured", "" };       // one of them for each wall, by chance
    std::string props[kProps] = { "Scrap_2-textured", "Scrap_3-textured", "scrap_1", "Rumble_1", "Rumble_2", "Monolith_3-textured" };      // in dead ends
    std::string landmarks[kLandmarks] = { "Building_1", "Building_2", "Building_3" };      // around it, to know where you are
    std::string goal = "Monolith_2-textured";       // in the middle, at some W: who touches it first wins
    int buildingCount = 8;          // buildings that shots make holes in, each in the middle of a yard of 2 x 2 cells. Fewer if there is no room
    float buildingSize = 3.5f;      // how long they are along W, each around another W. Beyond that they are gone
    std::string buildings[kBuildings] = { "Building_1", "Building_2", "Building_3" };      // in turn
    int weaponCount = 10;           // weapons that lie in the labyrinth, each at another W. Who touches one holds it instead of their own
    Prefab weapons[kWeapons] = { "Shotgun", "SMG", "Assault Rifle", "Sniper Rifle", "Revolver", "" };      // in turn, so that there are about as many of each

    void Reflect(Visitor& v) override;
    void Update(Scene& scene, float dt) override;

private:
    struct Cell { bool right = false, front = false, yard = false; };       // right, front: open towards the next cell along X and Z. yard: a building is there
    std::vector<Cell> cells;
    std::mt19937 chance;
    int built = 0, placed = 0;      // the seed of what stands there, and the number that this player had when it was put into its corner
    std::map<std::string, std::shared_ptr<Mesh4D>> straight;       // the wall models, as Straight makes them
    uint64_t group = 0;             // the object above everything that was built
    Vec4 goalAt;
    struct Pickup { uint64_t weapon = 0, pad = 0; std::string name; };      // pad: the light on the floor below it
    std::vector<Pickup> pickups;
    struct Yard { Vec4 middle; std::string model; float turn = 0, length = 0; };      // length: along W
    std::vector<Yard> yards;
    std::vector<uint64_t> standing;     // the buildings in the yards. Only the host makes them, the others get them from there, and with them every hole

    int Chance(int n) { return (int)(chance() % (uint32_t)n); }
    float Between(float a, float b) { return a + (b - a) * (float)(chance() % 10001) / 10000; }
    Cell& At(int x, int z) { return cells[z * columns + x]; }
    bool* Door(int x, int z, int side);             // side: 0 to 3, X+ X- Z+ Z-. null at the edge
    Vec4 Middle(int x, int z) const;                // on the floor, relative to this object
    bool IsFree(int x, int z) const;    // no player begins there, and there is no goal and no yard
    void Dig();
    void OpenYards();
    void PlaceBuildings(Scene& scene);
    void Build(Scene& scene);
    GameObject* Place(Scene& scene, const std::string& model, const Vec4& floor, const Vec4& size, float turn, bool solid, bool evenly = false);
    std::shared_ptr<Mesh4D> Straight(const std::string& model);
    void Block(Scene& scene, const char* name, const Vec4& middle, const Vec4& size);
    void PlaceWeapons(Scene& scene);
    void WatchWeapons(Scene& scene, const GameObject* player, float dt);
    void PutPlayer(Scene& scene, GameObject& player, int number);
};
