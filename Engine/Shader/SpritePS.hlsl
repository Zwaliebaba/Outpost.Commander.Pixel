Texture2D<float4> sheet : register(t0);

float4 main(float4 position : SV_Position, float2 sheetPixel : SHEETPIXEL, float4 tint : TINT) : SV_Target
{
  // Load, not Sample: a texel is a pixel, and nothing is ever filtered.
  return sheet.Load(int3(sheetPixel, 0)) * tint;
}
