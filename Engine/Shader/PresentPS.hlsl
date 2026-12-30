// Enlarges the scene by a whole number: every scene pixel becomes a square of screen pixels.
cbuffer Placement : register(b0)
{
  int2 originPixels;
  int scale;
};

Texture2D<float4> scene : register(t0);

float4 main(float4 position : SV_Position) : SV_Target
{
  // The scissor rectangle keeps out everything before the origin, so the difference is never negative.
  const uint2 pixel = uint2(int2(position.xy) - originPixels);
  return float4(scene.Load(int3(pixel / uint(scale), 0)).rgb, 1.0);
}
