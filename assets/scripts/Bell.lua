-- Rings when the player comes close, also from the side of the fourth dimension.
properties = { pitch = 1, reach = 2.2 }

local near = false

function update(dt)
    local player = scene.find("Player")
    if not player then return end
    local now = self:distance_to(player) < properties.reach
    if now and not near then
        self:play_sound("Bell", { pitch = properties.pitch })
        self.color = vec4(1, 0.9, 0.4, 1)
        after(0.4, function() self.color = vec4(0.85, 0.65, 0.2, 1) end)
    end
    near = now
end
