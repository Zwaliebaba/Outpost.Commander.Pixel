#pragma once

#include "NeuronCore.h"

#include <xaudio2.h>
#include <x3daudio.h>

#include <DirectXMath.h>

#include <cstdint>
#include <span>

namespace Neuron
{

  /// Where the ears are. The axes are those of X3DAudio: seen from above, right is clockwise from front. The two directions have a length of
  /// one and stand square to each other.
  struct SoundListener
  {
    DirectX::XMFLOAT3 position{};
    DirectX::XMFLOAT3 front{0.0F, 0.0F, 1.0F};
    DirectX::XMFLOAT3 up{0.0F, 1.0F, 0.0F};
  };

  /// How loud a sound is at a distance: one up to _nearUnits, then half as loud at twice the distance, and nothing from _farUnits on.
  [[nodiscard]] float LoudnessAt(float _distanceUnits, float _nearUnits, float _farUnits) noexcept;

  /// Turns a place around the listener into a level for every speaker.
  class SoundSpace
  {
  public:
    /// The mask says which speakers there are, as SPEAKER_FRONT_LEFT and the like. Throws std::runtime_error when X3DAudio refuses it.
    explicit SoundSpace(std::uint32_t _speakerMask);

    [[nodiscard]] std::uint32_t SpeakerCount() const noexcept;
    /// Fills one level for each speaker, in the order of the mask.
    void FindLevels(const SoundListener& _listener, const DirectX::XMFLOAT3& _place, float _nearUnits, float _farUnits,
                    std::span<float> _levels) const noexcept;

  private:
    std::uint32_t m_speakerMask;
    X3DAUDIO_HANDLE m_handle{};
  };

} // namespace Neuron
