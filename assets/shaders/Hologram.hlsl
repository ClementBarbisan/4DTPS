// Glowing lines that wander through all four dimensions, brighter at the rim.
property color tint = (0.25, 0.85, 1);
property float density = 6 range(1, 20);
property float speed = 1 range(0, 5);

void surface(inout SurfaceInfo s)
{
    float wave = frac((s.world.y + s.world.w) * density - time * speed);
    float hit = smoothstep(0.55, 0.95, wave) + pow(1 - s.facing, 2);
    s.color = 0;
    s.emission = tint.rgb * hit * 1.5;
    s.opacity = saturate(0.15 + hit * 0.7);
}
