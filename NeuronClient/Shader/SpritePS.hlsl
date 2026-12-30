// Every texture the game has loaded. SpriteRenderer.h has the same number.
Texture2DArray<float4> textures[64] : register(t0, space0);
// One row per material, one column per step of light. The first row is empty space.
Texture2DArray<float4> palette : register(t0, space1);

float4 main(float4 position : SV_Position, float2 texturePixel : TEXTUREPIXEL, float4 tint : TINT,
            nointerpolation uint3 picture : PICTURE) : SV_Target
{
  // Load, not Sample: a texel is a pixel, and nothing is ever filtered.
  const float4 texel = textures[NonUniformResourceIndex(picture.x)].Load(int4(texturePixel, picture.y, 0));
  if (picture.z == 0)
  {
    return texel * tint;
  }

  // Material and light (ADR-008). The light becomes a step first and a color after that, so every pixel stays in the palette.
  const uint2 surface = uint2(texel.xy * 255.0 + 0.5);
  const uint step = min(surface.y * 5 / 255, 4);
  return palette.Load(int4(step, surface.x, 0, 0)) * tint;
}
