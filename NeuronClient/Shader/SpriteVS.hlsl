// One instanced quad per sprite. Positions and source rectangles are whole pixels.
cbuffer Scene : register(b0)
{
  float2 sceneSizePixels;
};

struct Output
{
  float4 position : SV_Position;
  float2 sheetPixel : SHEETPIXEL;
  float4 tint : TINT;
};

Output main(int4 target : TARGET, int4 source : SOURCE, float4 tint : TINT, uint vertex : SV_VertexID)
{
  const float2 corner = float2(vertex & 1, vertex >> 1);
  const float2 scenePixel = float2(target.xy) + corner * float2(target.zw);

  Output output;
  output.position = float4(scenePixel.x / sceneSizePixels.x * 2.0 - 1.0, 1.0 - scenePixel.y / sceneSizePixels.y * 2.0, 0.0, 1.0);
  output.sheetPixel = float2(source.xy) + corner * float2(source.zw);
  output.tint = tint;
  return output;
}
