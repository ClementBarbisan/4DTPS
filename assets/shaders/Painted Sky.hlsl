// A sky painted on the walls and the ceiling of a small room. It depends only on the direction in which you look, so the room seems endless.
property color top = (0.02, 0.02, 0.09);
property color horizon = (0.35, 0.12, 0.45);
property float stars = 1 range(0, 1);
property float clouds = 0.3 range(0, 1);

void surface(inout SurfaceInfo s)
{
    float3 ray = normalize(s.world.xyz - gCamPos.xyz);
    float up = saturate(ray.y);
    float3 c = lerp(horizon.rgb, top.rgb, pow(up, 0.5));
    float cloud = Fbm(float4(ray * 3, time * 0.03 + s.world.w * 0.1));
    c += horizon.rgb * clouds * smoothstep(0.45, 0.8, cloud) * 2;
    float3 cell = floor(ray * 60), at = frac(ray * 60) - 0.5;
    float star = step(0.985, Hash(float4(cell, 1))) * smoothstep(0.3, 0.05, length(at));
    c += star * stars * (0.6 + 0.4 * sin(time * 2 + cell.x * 7 + cell.y * 3));
    s.color = c; s.unlit = 1;
}
