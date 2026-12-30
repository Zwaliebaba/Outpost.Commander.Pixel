#include "pch.h"

#include "SoundSpace.h"

#include "GraphicsHelpers.h"

#include <bit>

namespace Neuron
{

using DirectX::XMFLOAT3;
using DirectX::XMLoadFloat3;
using DirectX::XMVector3Length;
using DirectX::XMVectorGetX;
using DirectX::XMVectorSubtract;

float LoudnessAt(float _distanceUnits, float _nearUnits, float _farUnits) noexcept
{
  // The natural curve never reaches zero, so it is moved down by what would be left at the far end.
  const float left = _nearUnits / _farUnits;
  const float natural = _nearUnits / std::clamp(_distanceUnits, _nearUnits, _farUnits);
  return (natural - left) / (1.0F - left);
}

SoundSpace::SoundSpace(std::uint32_t _speakerMask)
  : m_speakerMask(_speakerMask)
{
  ThrowIfFailed(X3DAudioInitialize(_speakerMask, X3DAUDIO_SPEED_OF_SOUND, m_handle), "Preparing the 3D sound");
}

std::uint32_t SoundSpace::SpeakerCount() const noexcept
{
  return static_cast<std::uint32_t>(std::popcount(m_speakerMask));
}

void SoundSpace::FindLevels(const SoundListener& _listener, const XMFLOAT3& _place, float _nearUnits, float _farUnits,
                            std::span<float> _levels) const noexcept
{
  X3DAUDIO_LISTENER listener{};
  listener.OrientFront = _listener.front;
  listener.OrientTop = _listener.up;
  listener.Position = _listener.position;

  // X3DAudio finds the direction only. The curve is flat, because the distance is ours.
  std::array<X3DAUDIO_DISTANCE_CURVE_POINT, 2> flat{{{0.0F, 1.0F}, {1.0F, 1.0F}}};
  X3DAUDIO_DISTANCE_CURVE curve{flat.data(), static_cast<UINT32>(flat.size())};
  X3DAUDIO_EMITTER emitter{};
  emitter.OrientFront = {0.0F, 0.0F, 1.0F};
  emitter.OrientTop = {0.0F, 1.0F, 0.0F};
  emitter.Position = _place;
  emitter.ChannelCount = 1;
  emitter.CurveDistanceScaler = 1.0F;
  emitter.pVolumeCurve = &curve;
  // Close by, a sound moves to the middle instead of jumping from one ear to the other.
  emitter.InnerRadius = _nearUnits;
  emitter.InnerRadiusAngle = X3DAUDIO_PI / 8.0F;

  X3DAUDIO_DSP_SETTINGS settings{};
  settings.SrcChannelCount = 1;
  settings.DstChannelCount = SpeakerCount();
  settings.pMatrixCoefficients = _levels.data();
  std::ranges::fill(_levels, 0.0F);
  X3DAudioCalculate(m_handle, &listener, &emitter, X3DAUDIO_CALCULATE_MATRIX, &settings);

  const float distance = XMVectorGetX(XMVector3Length(XMVectorSubtract(XMLoadFloat3(&_place), XMLoadFloat3(&_listener.position))));
  const float loudness = LoudnessAt(distance, _nearUnits, _farUnits);
  // On headphones, a sound in one ear only is unpleasant. With two speakers the other one always gets a part.
  constexpr float OTHER_EAR = 0.25F;
  const float least = _levels.size() == 2 ? std::max(_levels[0], _levels[1]) * OTHER_EAR : 0.0F;
  for (float& level : _levels)
  {
    level = std::max(level, least) * loudness;
  }
}

} // namespace Neuron
