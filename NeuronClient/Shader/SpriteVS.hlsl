// One instanced quad per sprite. Positions and source rectangles are whole pixels.
cbuffer Scene : register(b0)
{
  float2 sceneSizePixels;
};

struct Output
{
  float4 position : SV_Position;
  float2 texturePixel : TEXTUREPIXEL;
  float4 tint : TINT;
  nointerpolation uint3 picture : PICTURE; // Which texture, which slice, and whether it needs the palette.
  nointerpolation float middleY : MIDDLEY; // Of the sprite, in pixels of the scene.
};

Output main(int4 target : TARGET, int4 source : SOURCE, float4 tint : TINT, uint3 picture : PICTURE, uint vertex : SV_VertexID)
{
  const float2 corner = float2(vertex & 1, vertex >> 1);
  const float2 scenePixel = float2(target.xy) + corner * float2(target.zw);

  Output output;
  output.position = float4(scenePixel.x / sceneSizePixels.x * 2.0 - 1.0, 1.0 - scenePixel.y / sceneSizePixels.y * 2.0, 0.0, 1.0);
  output.texturePixel = float2(source.xy) + corner * float2(source.zw);
  output.tint = tint;
  output.picture = picture;
  output.middleY = target.y + target.w * 0.5;
  return output;
}
