#include "Labyrinth.h"
#include "PickUpWeapon.h"
#include "engine/Model.h"

SCRIPT(Labyrinth)

static const char* kSeed = "labyrinth seed", * kWinner = "labyrinth winner";

// The values that the Inspector shows and scenes keep.
void Labyrinth::Reflect(Visitor& v) {
    v.Int("Columns", columns, 2, 20);
    v.Int("Rows", rows, 2, 20);
    v.Int("Seed", seed, 0, 1000000);
    v.Float("Cell Size", cell, 0.1f, 2, 30);
    v.Float("Wall Height", height, 0.1f, 1, 30);
    v.Float("Wall Thickness", thickness, 0.05f, 0.1f, 10);
    v.Float("W Range", range, 0.1f, 1, 50);
    v.Float("W Gap", gap, 0.05f, 0.7f, 20);
    v.Float("Loops", loops, 0.01f, 0, 1);
    v.Bool("Place Players", placePlayers);
    static const char* wallNames[kWalls] = { "Wall 1", "Wall 2", "Wall 3" };
    static const char* propNames[kProps] = { "Prop 1", "Prop 2", "Prop 3", "Prop 4", "Prop 5", "Prop 6" };
    static const char* landmarkNames[kLandmarks] = { "Landmark 1", "Landmark 2", "Landmark 3" };
    for (int i = 0; i < kWalls; i++) v.MeshRef(wallNames[i], walls[i]);
    for (int i = 0; i < kProps; i++) v.MeshRef(propNames[i], props[i]);
    for (int i = 0; i < kLandmarks; i++) v.MeshRef(landmarkNames[i], landmarks[i]);
    v.MeshRef("Goal", goal);
    static const char* buildingNames[kBuildings] = { "Carvable 1", "Carvable 2", "Carvable 3" };
    v.Int("Carvable Buildings", buildingCount, 0, 30);
    v.Float("Building W Size", buildingSize, 0.1f, 0.5f, 100);
    for (int i = 0; i < kBuildings; i++) v.MeshRef(buildingNames[i], buildings[i]);
    static const char* weaponNames[kWeapons] = { "Weapon 1", "Weapon 2", "Weapon 3", "Weapon 4", "Weapon 5", "Weapon 6" };
    v.Int("Weapons", weaponCount, 0, 100);
    for (int i = 0; i < kWeapons; i++) v.PrefabRef(weaponNames[i], weapons[i]);
}

bool* Labyrinth::Door(int x, int z, int side) {
    switch (side) {
        case 0: return x + 1 < columns ? &At(x, z).right : nullptr;
        case 1: return x > 0 ? &At(x - 1, z).right : nullptr;
        case 2: return z + 1 < rows ? &At(x, z).front : nullptr;
        default: return z > 0 ? &At(x, z - 1).front : nullptr;
    }
}

static const int kStep[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };

Vec4 Labyrinth::Middle(int x, int z) const {
    return Vec4((x - (columns - 1) * 0.5f) * cell, 0, (z - (rows - 1) * 0.5f) * cell, 0);
}

// Walks through all cells and opens the wall to each new one. At a dead end it goes back to the last cell with a neighbor that is still closed.
void Labyrinth::Dig() {
    struct Spot { int x, z; };
    cells.assign((size_t)columns * rows, {});
    std::vector<char> seen(cells.size(), 0);
    std::vector<Spot> way{ { Chance(columns), Chance(rows) } };
    seen[way[0].z * columns + way[0].x] = 1;
    while (!way.empty()) {
        const Spot at = way.back();
        int sides[4], n = 0;
        for (int i = 0; i < 4; i++) if (Door(at.x, at.z, i) && !seen[(at.z + kStep[i][1]) * columns + at.x + kStep[i][0]]) sides[n++] = i;
        if (!n) { way.pop_back(); continue; }
        const int side = sides[Chance(n)];
        *Door(at.x, at.z, side) = true;
        way.push_back({ at.x + kStep[side][0], at.z + kStep[side][1] });
        seen[way.back().z * columns + way.back().x] = 1;
    }
    for (int z = 0; z < rows; z++) for (int x = 0; x < columns; x++) for (int side = 0; side < 4; side += 2)
        if (bool* door = Door(x, z, side)) if (Chance(1000) < (int)(loops * 1000)) *door = true;
}

bool Labyrinth::IsFree(int x, int z) const {
    const bool corner = (x == 0 || x == columns - 1) && (z == 0 || z == rows - 1);
    return !corner && !(x == columns / 2 && z == rows / 2) && !cells[z * columns + x].yard;
}

// Takes away the walls between 2 x 2 cells, as often as there are buildings and room for them.
void Labyrinth::OpenYards() {
    yards.clear();
    std::vector<std::string> models;
    for (auto& b : buildings) if (!b.empty()) models.push_back(b);
    std::vector<std::pair<int, int>> places;
    for (int z = 0; z + 1 < rows; z++) for (int x = 0; x + 1 < columns; x++) places.push_back({ x, z });
    for (int i = (int)places.size() - 1; i > 0; i--) std::swap(places[i], places[Chance(i + 1)]);
    for (auto [x, z] : places) {
        if ((int)yards.size() >= buildingCount || models.empty()) break;
        if (!IsFree(x, z) || !IsFree(x + 1, z) || !IsFree(x, z + 1) || !IsFree(x + 1, z + 1)) continue;
        At(x, z).right = At(x, z + 1).right = At(x, z).front = At(x + 1, z).front = true;
        At(x, z).yard = At(x + 1, z).yard = At(x, z + 1).yard = At(x + 1, z + 1).yard = true;
        // It always leaves enough of W free to get past, and one after the other they are on both sides of W 0
        const float length = std::clamp(buildingSize * Between(0.8f, 1.2f), 0.5f, range * 2 - gap), most = range - length * 0.4f;
        const float w = std::max(most, 0.0f) * Between(0.15f, 1) * (yards.size() % 2 ? -1.0f : 1.0f);
        const Vec4 middle = (Middle(x, z) + Middle(x + 1, z + 1)) * 0.5f + Vec4(0, 0, 0, w);
        yards.push_back({ middle, models[yards.size() % models.size()], 90.0f * Chance(4), length });
    }
}

void Labyrinth::PlaceBuildings(Scene& scene) {
    for (uint64_t id : standing) if (GameObject* old = scene.Find(id)) scene.Destroy(*old);
    standing.clear();
    if (!Net::IsHost(scene)) return;
    for (auto& yard : yards) {
        const Mesh4D* mesh = GetMesh(yard.model);
        if (!mesh) { LOG_WARN("Labyrinth: there is no model '%s'", yard.model.c_str()); continue; }
        const Vec4 half = mesh->halfExtent;
        const float size = cell * 1.05f / std::max({ half.x * 2, half.z * 2, 0.001f });         // leaves a way around it
        GameObject* o = Place(scene, yard.model, yard.middle - Vec4(0, 0.1f, 0, 0), Vec4(std::max(half.x, half.z) * 2 * size, half.y * 2 * size, std::min(half.x, half.z) * 2 * size, yard.length), yard.turn, true);
        if (!o) continue;
        o->name = "Carvable " + yard.model;
        o->SetParent(nullptr);                      // what is shared has to be on its own
        auto* holes = o->Add<Carvable>();
        holes->debris = 2; holes->debrisSeconds = 3;
        standing.push_back(o->id);
    }
}

// Most models get thinner towards their ends along W, and thin parts end sooner. This is the same model, but it stays as it is along W up to its very ends,
// so that a wall is seen exactly where it is solid.
std::shared_ptr<Mesh4D> Labyrinth::Straight(const std::string& model) {
    auto& mesh = straight[model];
    const Model* m = mesh ? nullptr : Models::Find(model);
    if (m && m->solid.empty()) {
        Model copy = *m;
        copy.shape = Model::Straight; copy.twist = 0;
        mesh = std::make_shared<Mesh4D>(copy.Build());
        static uint64_t number = 1ull << 50;
        mesh->version = ++number;
    }
    return mesh;
}

// A model of the project, as large as `size`, standing on the floor. turn: degrees around the upright axis. Its longer side is along X before that.
// evenly: it does not get thinner along W. Only for models with one material.
GameObject* Labyrinth::Place(Scene& scene, const std::string& model, const Vec4& floor, const Vec4& size, float turn, bool solid, bool evenly) {
    const Model* m = model.empty() ? nullptr : Models::Find(model);
    const Mesh4D* mesh = m ? GetMesh(model) : nullptr;
    GameObject* o = mesh ? Models::Place(scene, model, scene.Find(group), solid) : nullptr;
    if (!o) { if (!model.empty()) LOG_WARN("Labyrinth: there is no model '%s'", model.c_str()); return nullptr; }
    if (evenly && m->materials.size() == 1) if (auto own = Straight(model)) if (auto* look = o->Get<MeshRenderer>()) { look->carved = own; mesh = own.get(); }
    const Vec4 half = mesh->halfExtent;
    const bool across = half.z > half.x;
    auto fit = [](float want, float have) { return want / std::max(have * 2, 0.001f); };
    o->transform.scale = Vec4(fit(across ? size.z : size.x, half.x), fit(size.y, half.y), fit(across ? size.x : size.z, half.z), fit(size.w, half.w));
    o->transform.position = floor + Vec4(0, size.y * 0.5f, 0, 0);
    o->transform.rotation = RotatePlane(XZ, (turn + (across ? 90 : 0)) * kPi / 180);
    return o;
}

// Something that nobody can walk through and nobody sees.
void Labyrinth::Block(Scene& scene, const char* name, const Vec4& middle, const Vec4& size) {
    GameObject* o = scene.Create(name, scene.Find(group));
    o->transform.position = middle;
    o->transform.scale = size;
    o->Add<Collider>()->shape = Collider::Hyperbox;
}

void Labyrinth::Build(Scene& scene) {
    if (GameObject* old = scene.Find(group)) scene.Destroy(*old);
    group = scene.Create("Labyrinth Parts", owner)->id;
    columns = std::clamp(columns, 2, 20); rows = std::clamp(rows, 2, 20); range = std::max(range, 1.0f); gap = std::clamp(gap, 0.7f, range * 1.5f);
    chance.seed((uint32_t)built);
    Dig();
    OpenYards();
    PlaceBuildings(scene);

    std::vector<std::string> wallModels, propModels;
    for (auto& w : walls) if (!w.empty()) wallModels.push_back(w);
    for (auto& p : props) if (!p.empty()) propModels.push_back(p);

    // Walls. Each is two pieces, one on both sides of its gap along W. Boxes do the colliding. They are higher than the
    // walls, because of the jumps.
    const float solid = height + 3;
    auto wall = [&](const Vec4& at, bool alongZ) {
        const float middle = Between(-range + gap * 0.5f, range - gap * 0.5f);
        for (int side = -1; side <= 1; side += 2) {
            const float from = middle * side + gap * 0.5f, piece = range + 1 - from;        // counted to this side. It ends a little outside of the range
            const Vec4 there = at + Vec4(0, 0, 0, side * (from + piece * 0.5f));
            if (!wallModels.empty()) Place(scene, wallModels[Chance((int)wallModels.size())], there - Vec4(0, 0.1f, 0, 0), Vec4(cell + thickness * 0.5f, height, thickness, piece), (alongZ ? 90.0f : 0.0f) + 180.0f * Chance(2), false, true);
            const float length = cell + thickness * 0.9f, width = thickness * 0.9f;
            Block(scene, "Wall", there + Vec4(0, solid * 0.5f, 0, 0), alongZ ? Vec4(width, solid, length, piece) : Vec4(length, solid, width, piece));
        }
    };
    for (int z = 0; z < rows; z++) for (int x = 0; x < columns; x++) {
        const Vec4 at = Middle(x, z), toX(cell * 0.5f, 0, 0, 0), toZ(0, 0, cell * 0.5f, 0);
        if (!At(x, z).right) wall(at + toX, true);
        if (!At(x, z).front) wall(at + toZ, false);
        if (x == 0) wall(at - toX, true);
        if (z == 0) wall(at - toZ, false);
    }

    // Nobody gets past all walls at once by going far along W
    const float wide = columns * cell + thickness, deep = rows * cell + thickness;
    for (int side = -1; side <= 1; side += 2) Block(scene, "End of W", Vec4(0, solid * 0.5f, 0, side * (range + 1)), Vec4(wide, solid, deep, 2));

    // Something in each dead end, in a corner so that it is in front of no wall, and at some W. Not where players begin or the goal is
    const int gx = columns / 2, gz = rows / 2;
    for (int z = 0; z < rows && !propModels.empty(); z++) for (int x = 0; x < columns; x++) {
        int open = 0;
        for (int i = 0; i < 4; i++) if (const bool* door = Door(x, z, i); door && *door) open++;
        if (open != 1 || !IsFree(x, z)) continue;
        const Vec4 aside(Chance(2) ? 1.0f : -1.0f, 0, Chance(2) ? 1.0f : -1.0f, 0);
        const std::string& model = propModels[Chance((int)propModels.size())];
        const Mesh4D* mesh = GetMesh(model);
        if (!mesh) { LOG_WARN("Labyrinth: there is no model '%s'", model.c_str()); continue; }
        const float scale = cell * 0.25f / std::max({ mesh->halfExtent.x * 2, mesh->halfExtent.y, mesh->halfExtent.z * 2, 0.001f });        // at most twice as high as wide
        const Vec4 size = mesh->halfExtent * (2 * scale);
        const float turn = (float)Chance(360);
        Place(scene, model, Middle(x, z) + aside * (cell * 0.25f) + Vec4(0, 0, 0, Between(-range, range) * 0.6f), Vec4(std::max(size.x, size.z), size.y, std::min(size.x, size.z), range), turn, true);
    }

    // Buildings outside, seen over the walls at every W
    for (int i = 0; i < 4; i++) {
        const float size = height * 2.4f, x = wide * 0.5f + size * 0.7f, z = deep * 0.5f + size * 0.7f;
        Place(scene, landmarks[i % kLandmarks], Vec4(i % 2 ? x : -x, -0.1f, i / 2 ? z : -z, 0), Vec4(size, size, size * 0.8f, range * 6), 90.0f * i, true);
    }

    goalAt = Middle(gx, gz) + Vec4(0, 0, 0, (Chance(2) ? 1 : -1) * range * 0.6f);
    if (GameObject* g = Place(scene, goal, goalAt, Vec4(cell * 0.25f, height * 0.9f, cell * 0.25f, range), 0, true))
        if (auto* look = g->Get<MeshRenderer>()) { look->emissive = Vec4(1, 0.75f, 0.25f, 1); look->emission = 0.35f; }
    PlaceWeapons(scene);
    LOG_INFO("Labyrinth %d: %d x %d cells, %d weapons, %d carvable buildings", built, columns, rows, (int)pickups.size(), (int)yards.size());
}

// Weapons in the middle of cells, each in another free one. The light below is there at every W, the weapon only at its own.
void Labyrinth::PlaceWeapons(Scene& scene) {
    pickups.clear();
    std::vector<Prefab> kinds;
    for (auto& w : weapons) if (w) kinds.push_back(w);
    std::vector<Vec4> places;
    for (int z = 0; z < rows; z++) for (int x = 0; x < columns; x++) {
        if (IsFree(x, z)) places.push_back(Middle(x, z));
    }
    for (int i = (int)places.size() - 1; i > 0; i--) std::swap(places[i], places[Chance(i + 1)]);
    for (int i = 0; i < weaponCount && i < (int)places.size() && !kinds.empty(); i++) {
        const Prefab& kind = kinds[i % kinds.size()];
        const float w = Between(-range, range) * 0.8f;
        GameObject* weapon = kind.Spawn(scene, {});
        if (!weapon) { LOG_WARN("Labyrinth: there is no prefab '%s'", kind.name.c_str()); pickups.push_back({}); continue; }
        weapon->SetParent(scene.Find(group), false);
        weapon->transform.position = places[i] + Vec4(0, 0.5f, 0, w);
        auto* touch = weapon->Get<Collider>() ? weapon->Get<Collider>() : weapon->Add<Collider>();
        touch->shape = Collider::Hyperbox; touch->center = {}; touch->size = Vec4(1, 1, 1, 1); touch->isTrigger = true;
        if (!weapon->Get<PickUpWeapon>()) weapon->Add<PickUpWeapon>();

        GameObject* pad = scene.Create("Weapon Light", scene.Find(group));
        pad->transform.position = places[i] + Vec4(0, 0.02f, 0, 0);
        pad->transform.scale = Vec4(1, 0.04f, 1, range * 2 + 2);
        auto* look = pad->Add<MeshRenderer>();
        look->mesh = "Tesseract"; look->color = look->emissive = Vec4(1, 0.55f, 0.15f, 1); look->emission = 1.2f; look->castShadow = false; look->outline = false;
        pickups.push_back({ weapon->id, pad->id, kind.name });
    }
}

// Turns the weapons, says where they are, and takes away what somebody else has picked up.
void Labyrinth::WatchWeapons(Scene& scene, const GameObject* player, float dt) {
    for (size_t i = 0; i < pickups.size(); i++) {
        Pickup& it = pickups[i];
        if (!it.pad) continue;                                          // gone already
        const std::string value = "labyrinth weapon " + std::to_string(i);
        GameObject* weapon = scene.Find(it.weapon);
        GameObject* pad = scene.Find(it.pad);
        const bool lies = weapon && !weapon->destroyed && weapon->parent && weapon->parent->id == group;
        const bool taken = (int)Net::Get(scene, value).FloatOr(0) == built;      // by another player. The number of the labyrinth, so that it does not count for the next one
        if (lies && !taken) {
            weapon->Rotate(XZ, 60 * dt);
            if (!player) continue;
            const Vec4 at = weapon->WorldPosition(), to = player->WorldPosition() - at;
            if (Length(Vec4(to.x, 0, to.z, 0)) > cell * 1.2f) continue;
            char text[96];
            snprintf(text, sizeof text, "%s  W %+.1f", it.name.c_str(), at.w);
            scene.labels.push_back({ Vec4(at.x, at.y + 0.6f, at.z, player->WorldPosition().w), text, Vec4(1, 0.8f, 0.5f, 1) });
            continue;
        }
        if (!lies) Net::Set(scene, value, (double)built);               // the player of this machine has it
        else scene.Destroy(*weapon);
        if (pad) scene.Destroy(*pad);
        it = {};
    }
}

// Player 1 to 4 in the corners, all others somewhere, looking where it is open.
void Labyrinth::PutPlayer(Scene& scene, GameObject& player, int number) {
    std::mt19937 any((uint32_t)(built + number));
    const int i = number - 1;
    const int x = i < 4 ? (i == 1 || i == 2 ? columns - 1 : 0) : (int)(any() % columns), z = i < 4 ? (i == 1 || i == 3 ? rows - 1 : 0) : (int)(any() % rows);
    Vec4 ahead(0, 0, 1, 0);
    for (int side = 0; side < 4; side++) if (const bool* door = Door(x, z, side); door && *door) ahead = Vec4((float)kStep[side][0], 0, (float)kStep[side][1], 0);
    const Vec4 place = WorldPosition() + WorldRotation() * (Middle(x, z) + Vec4(0, 0.6f, 0, 0));
    StartSpot::Put(player, place, (WorldRotation() * ahead).AsForward());
}

// Every frame. dt: the seconds since the last one.
void Labyrinth::Update(Scene& scene, float dt) {
    if (Net::IsHost(scene) && Net::Get(scene, kSeed).FloatOr(0) < 1)
        Net::Set(scene, kSeed, (double)(seed > 0 ? seed : 1 + (int)(std::random_device()() % 999999)));
    const int wanted = (int)Net::Get(scene, kSeed).FloatOr(0);
    if (wanted < 1) return;                         // the host has not told it yet
    if (wanted != built) { built = wanted; placed = 0; Build(scene); }
    if (scene.net && Net::IsHost(scene)) for (uint64_t id : standing) if (GameObject* o = scene.Find(id)) Net::Share(scene, *o);       // once for each; also when others come in later
    GameObject* player = Net::LocalPlayer(scene);
    WatchWeapons(scene, player, dt);
    if (!player) return;
    const int me = Net::Me(scene);
    if (placePlayers && placed != me) { PutPlayer(scene, *player, me); placed = me; }

    const int winner = (int)Net::Get(scene, kWinner).FloatOr(0);
    const Vec4 to = Transpose(WorldRotation()) * (player->WorldPosition() - WorldPosition()) - goalAt;
    if (winner > 0) scene.hud.push_back(winner == me ? "You found the monolith first!" : "Player " + std::to_string(winner) + " found the monolith first");
    else {
        scene.hud.push_back("Find the glowing monolith");
        scene.hud.push_back("Every wall has a gap along W. Change W to walk through: " + Actions::Hint("Move W", Input::LastUsed()));
        if (std::fabs(to.w) < range * 0.5f && Length(Vec4(to.x, 0, to.z, 0)) < cell * 0.3f) Net::Set(scene, kWinner, (double)me);
    }
}
