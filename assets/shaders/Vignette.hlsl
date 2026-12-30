// Darkens the corners and outlines what is marked with Stencil Value 2.
property float strength = 0.35 range(0, 1);
property color outline = (1, 0.85, 0.3);

float3 fullscreen(ScreenInfo s)
{
    float2 px = 2 / gScreen.xy; bool edge = false;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++)
        edge = edge || (ScreenStencil(s.uv + px * float2(x, y)) == 2) != (s.stencil == 2);
    float3 c = edge ? outline.rgb : s.color;
    return c * (1 - strength * dot(s.uv - 0.5, s.uv - 0.5) * 2);
}
