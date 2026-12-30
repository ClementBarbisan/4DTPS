-- Waves when the player comes near, and calms down again afterwards. The animations came with the 3D model.
properties = { range = 5 }

local player

function start()
    player = scene.find("Player")
end

function update(dt)
    local near = player and self:distance_to(player) < properties.range
    self:play(near and "Wave" or "Idle", 0.4)      -- 0.4 seconds to change over; calling it again while it plays does nothing
end
