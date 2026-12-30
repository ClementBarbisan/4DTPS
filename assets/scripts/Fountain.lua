-- Throws random 4D shapes into the air and removes the oldest ones.
properties = {
    interval = 1.5,
    max_shapes = 8,
    speed = 7,
}

local meshes = { "5-Cell", "16-Cell", "24-Cell", "Duocylinder", "Hypercone", "Tesseract" }
local shapes = {}

local function throw()
    local shape = scene.spawn{
        name = "Fountain Shape",
        mesh = meshes[math.random(#meshes)],
        position = self.position + vec4(0, 1.2, 0, 0),
        scale = 0.7,
        color = vec4(math.random(), math.random(), math.random(), 1),
        physics = true,
    }
    shape.velocity = vec4(math.random() * 2 - 1, properties.speed, math.random() * 2 - 1, math.random() - 0.5)

    table.insert(shapes, shape)
    if #shapes > properties.max_shapes then
        table.remove(shapes, 1):destroy()
    end
    after(properties.interval, throw)
end

function start()
    throw()
end
