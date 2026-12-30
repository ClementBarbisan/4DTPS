-- A gate for everyone. The host moves it, and the others see it move because it has a NetworkObject.
local closed

function start()
    closed = self.position
end

function update(dt)
    if not self.mine then return end            -- on the other machines it follows by itself
    local open = net.get("gate open", false)
    local want = closed + vec4(0, open and 3.2 or 0, 0, 0)
    self.position = self.position + (want - self.position) * math.min(1, dt * 4)
end
