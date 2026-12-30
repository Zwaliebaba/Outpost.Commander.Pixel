// One triangle that covers the viewport.
float4 main(uint vertex : SV_VertexID) : SV_Position
{
  const float2 corner = float2((vertex << 1) & 2, vertex & 2);
  return float4(corner.x * 2.0 - 1.0, 1.0 - corner.y * 2.0, 0.0, 1.0);
}
