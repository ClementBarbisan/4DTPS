-- Greets the player. Needs a MeshRenderer.
properties = {
    distance = 3,
    message = "Hello from Lua! Press F to earn a point.",
    near_color = vec4(1, 0.5, 0.2, 1),
}

local home, far_color, player

function start()
    home = self.position
    far_color = self.color
    player = scene.find("Player")
end

function update(dt)
    self:rotate("XW", 60 * dt)
    self:rotate("XZ", 30 * dt)
    self.position = home + vec4(0, 0.2 * math.sin(2 * scene.time()), 0, 0)

    if player and self:distance_to(player) < properties.distance then
        self.color = properties.near_color
        hud(properties.message)
        if input.pressed("F") then
            game.score = game.score + 1
        end
    else
        self.color = far_color
    end
end
