-- Slides up while its button is pressed.
properties = {
    button = "Button",
    height = 3.2,
    speed = 4,
}

local closed, target

function start()
    closed = self.position
    target = closed
    scene.find(properties.button):event("pressed"):connect(function(down)
        target = closed + vec4(0, down and properties.height or 0, 0, 0)
    end)
end

function update(dt)
    local way = target - self.position
    local step = properties.speed * dt
    self.position = way.length <= step and target or self.position + way:normalized() * step
end
