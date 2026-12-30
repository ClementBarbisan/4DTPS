-- Stepping on it opens or closes the gate. Each machine notices only its own player.
function on_collision(other)
    if other.name == "Player" then
        net.set("gate open", not net.get("gate open", false))
    end
end

function update()
    self.color = net.get("gate open", false) and vec4(0.3, 1, 0.4, 1) or vec4(1, 0.3, 0.25, 1)
end
