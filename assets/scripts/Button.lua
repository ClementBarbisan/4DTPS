-- Fires its own event "pressed" when somebody steps on it or leaves. Door.lua listens to it.
local down = false

function update(dt)
    local someone = false
    for _, object in ipairs(physics.overlap_box(self.position + vec4(0, 0.5, 0, 0), vec4(1.6, 1, 1.6, 1.6), { ignore = self })) do
        if object:has("Rigidbody") then someone = true end
    end
    if someone ~= down then
        down = someone
        self.color = down and vec4(0.4, 1, 0.5, 1) or vec4(1, 0.4, 0.3, 1)
        self:event("pressed"):fire(down)
    end
end
