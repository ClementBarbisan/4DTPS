-- A door into a world that is only visible through it.
--
-- The door has a place along W, like everything else. As you move ana or kata its opening shrinks, and at the distance "reach" it is closed.
-- Inside, moving that far along W leads out as well.
--
-- Below this object are:
--   Frame        the posts and the beam. They shrink together with the opening.
--   Doorway      fills the opening. Its material is "Write Invisibly": it draws nothing, but writes its Stencil Value on the screen.
--   World        everything behind the door. Its materials are "Show Inside" with the same value, so they show only where the Doorway is.
--   Everywhere   a box around the whole world, written like the Doorway. It is on while the player is inside, and then the world shows everywhere.
--   Walls        colliders of the world, on while the player is inside. From outside the place is empty.
-- Forward (blue axis) points into the world.
properties = {
    value = 1,          -- the Stencil Value of this world, different for each door
    width = 2.6,        -- of the opening
    height = 3.2,
    depth = 8,          -- of the world behind it
    reach = 3,          -- how far the door and its world go along W, to each side
}

local player, frame, doorway, world, everywhere, walls
local inside, before = false, nil

local function show()
    everywhere.active, walls.active = inside, inside
end

function start()
    player = scene.find("Player")
    frame = self:find_child("Frame")
    doorway, world = self:find_child("Doorway"), self:find_child("World")
    everywhere, walls = self:find_child("Everywhere"), self:find_child("Walls")
    game.inside_door = 0
    show()
end

function update(dt)
    local eye = vr.active() and vr.head() or player.position
    local way, f = eye - self.position, self.forward
    local deep = way:dot(f)                              -- how far behind the door the player is; negative in front of it
    local side = math.abs(way.x * f.z - way.z * f.x)
    local away = math.abs(way.w) / properties.reach       -- 0 at the W of the door, 1 where it ends
    local open = away < 1 and math.sqrt(1 - away * away) or 0    -- like the slices of a ball
    local was = inside
    if inside then
        inside = away < 1 and deep > 0 and deep < properties.depth + 1 and side < properties.depth / 2 + 1
    elseif before and before <= 0 and deep > 0 then      -- just went through the plane of the door: through the opening?
        inside = side < properties.width / 2 * open and way.y < properties.height * open and deep - before < 1
    end
    before = deep
    if inside ~= was then
        game.inside_door = inside and properties.value or 0
        show()
    end
    doorway.active = open > 0.02 and game.inside_door == 0 and deep <= 0 -- only from the front, and not from within another world
    world.active = doorway.active or inside              -- what nobody can see need not be drawn

    if inside then open = 1 end                          -- from within, the frame fills the hole in the painted sky
    if frame then frame.active = open > 0.02 end
    if frame and frame.active then frame.scale = vec4(open, open, 1, 1) end

    -- Thin, so that it does not stick out behind the frame when seen from the side. Close up it reaches into the world,
    -- so that it still fills the view while the camera passes through its front.
    local thick, size = deep > -0.7 and 0.6 or 0.02, doorway.scale
    local high = properties.height * math.max(open, 0.02)
    doorway.scale = vec4(properties.width * math.max(open, 0.02), high, thick, size.w)
    doorway.position = self.position + vec4(0, high / 2, 0, 0) + f * (thick / 2)
end
