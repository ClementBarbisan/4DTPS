-- Waves and looks at you when you come near
properties = { near = 5 }

function update(dt)
    local player = scene.find("Player")
    local close = player and self:distance_to(player) < properties.near
    self:look(close and player:bone("Head") or nil)
    if close and not greeted then self:play("Humanoid/Wave", { loop = true, fade = 0.3 }) end
    if not close and greeted then self:play("Humanoid/Idle", { loop = true, fade = 0.3 }) end
    greeted = close
end
