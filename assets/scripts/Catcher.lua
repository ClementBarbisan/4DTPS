-- Reaches for the ball as long as it is close enough, with the nearer hand
function update(dt)
    local ball = scene.find("Glowing Ball")
    for _, hand in ipairs{ "Left Hand", "Right Hand" } do
        local other = hand == "Left Hand" and "Right Hand" or "Left Hand"
        local mine, theirs = self:bone(hand), self:bone(other)
        local near = (ball.position - self:bone("Chest")).length < 1.3
        self:reach(hand, near and (ball.position - mine).length <= (ball.position - theirs).length + 0.1 and ball or nil)
    end
    self:look(ball)
end
