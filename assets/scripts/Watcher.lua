-- Lights up while it can see the player: nothing may be in the way, in any of the four dimensions.
properties = { range = 14 }

local player

function start()
    player = scene.find("Player")
end

function update(dt)
    local way = player.position - self.position
    local hit = physics.raycast(self.position, way:normalized(), properties.range, { ignore = self })
    local seen = hit ~= nil and hit.object == player
    self.color = seen and vec4(1, 0.25, 0.2, 1) or vec4(0.35, 0.4, 0.5, 1)
    self:set("MeshRenderer", "Emission", seen and 1.5 or 0)
end
