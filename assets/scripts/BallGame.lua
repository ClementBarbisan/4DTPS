-- A ball game for everyone in the arena. This script runs on every machine, so it says who does what.
properties = {
    goal = 11,          -- how far along Z the goals are
}
local ball

function start()
    ball = scene.find("Ball")
    net.on("goal", function(from, team)         -- runs on every machine
        print("Goal for " .. team)
        sound.play("Bell")
    end)
end

function update()
    hud("Blue " .. net.get("blue", 0) .. " : " .. net.get("orange", 0) .. " Orange      Players: " .. #net.players())

    -- Only one machine counts, otherwise every goal would count once per player.
    if net.is_host() and math.abs(ball.position.z) > properties.goal then
        local team = ball.position.z > 0 and "blue" or "orange"
        net.set(team, net.get(team, 0) + 1)     -- everyone gets the new score, also those who join later
        net.send("goal", team)
        net.take(ball)                          -- whoever touched it last was moving it
        ball.position, ball.velocity = vec4(0, 3, 0, 0), vec4()
    end
end
