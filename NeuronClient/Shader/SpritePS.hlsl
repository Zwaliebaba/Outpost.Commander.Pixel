// Every texture the game has loaded. SpriteRenderer.h has the same numbers.
Texture2DArray<float4> textures[64] : register(t0, space0);
// One slice per set of colors: as it is, hit, and so on. One row per material, one column per step of light. Alpha is 0 for empty space, 1 for what takes light, and between them
// for what glows by itself.
Texture2DArray<float4> palette : register(t0, space1);

struct Light
{
  float2 position; // In pixels of the scene.
  float reachPixels;
  float strength;
  float3 color;
  float padding;
};

cbuffer Lights : register(b1)
{
  uint lightCount;
  Light lights[32];
};

static const int STEP_COUNT = 5;

float4 main(float4 position : SV_Position, float2 texturePixel : TEXTUREPIXEL, float4 tint : TINT,
            nointerpolation uint3 picture : PICTURE, nointerpolation float middleY : MIDDLEY) : SV_Target
{
  // Load, not Sample: a texel is a pixel, and nothing is ever filtered.
  const float4 texel = textures[NonUniformResourceIndex(picture.x)].Load(int4(texturePixel, picture.y, 0));
  // The sprite counts the palettes from 1, and 0 says that the texture has the colors itself.
  if (picture.z == 0)
  {
    return texel * tint;
  }

  // Material, light and normal (ADR-008).
  const int set = int(picture.z) - 1;
  const uint2 surface = uint2(texel.xy * 255.0 + 0.5);
  const int baseStep = min(surface.y * STEP_COUNT / 255, STEP_COUNT - 1);
  const float4 baseColor = palette.Load(int4(baseStep, surface.x, set, 0));
  if (baseColor.a < 1.0 || lightCount == 0)
  {
    return float4(baseColor.rgb, baseColor.a > 0.0 ? 1.0 : 0.0) * tint;
  }

  const float2 across = (texel.zw * 255.0 - 128.0) / 127.0;
  const float3 normal = float3(across, sqrt(saturate(1.0 - dot(across, across)))); // To the right, up, to the viewer.
  float total = 0.0;
  float strongest = 0.0;
  float3 lightColor = 0.0;
  for (uint i = 0; i < lightCount; ++i)
  {
    // A light that is lower on the screen than the ship also stands nearer to the viewer: 1.73 is 1 / tan(30 degrees). The
    // 12 pixels keep a light in the middle of a ship in front of its hull.
    const float2 offset = lights[i].position - position.xy;
    const float3 toLight = float3(offset.x, -offset.y, (lights[i].position.y - middleY) * 1.73 + 12.0);
    const float distance = length(toLight);
    const float fade = saturate(1.0 - distance / lights[i].reachPixels);
    const float amount = saturate(dot(normal, toLight / distance)) * fade * lights[i].strength;
    total += amount;
    if (amount > strongest)
    {
      strongest = amount;
      lightColor = lights[i].color;
    }
  }

  // Whole steps only, for the brightness and for the color of the light. Anything between them would no longer be pixel art. The light
  // only leans the color of the material towards its own, so that a pale hull in a red light stays a pale hull (ADR-037).
  const int extraSteps = min(int(total * STEP_COUNT), 3);
  const float3 lit = palette.Load(int4(min(baseStep + extraSteps, STEP_COUNT - 1), surface.x, set, 0)).rgb;
  const float brightness = dot(lit, float3(0.3, 0.5, 0.2));
  return float4(lerp(lit, lightColor * (0.25 + brightness), extraSteps * 0.08), 1.0) * tint;
}
