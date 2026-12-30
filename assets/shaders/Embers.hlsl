// Dark rock with glowing cracks that move slowly.
property color glow = (1, 0.3, 0.05);
property float size = 0.9 range(0.1, 4);

void surface(inout SurfaceInfo s)
{
    float n = Fbm(float4(s.world.xyz * size, s.world.w * size + time * 0.05));
    float crack = 1 - smoothstep(0, 0.045, abs(n - 0.5));
    s.color = lerp(float3(0.05, 0.035, 0.035), float3(0.12, 0.07, 0.06), n);
    s.emission = glow.rgb * crack * (1.6 + 0.5 * sin(time + n * 20));
    s.roughness = 0.9; s.specular = 0.03;
}
