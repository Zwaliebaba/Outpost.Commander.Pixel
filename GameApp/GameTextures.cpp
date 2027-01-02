#include "pch.h"

#include "GameTextures.h"

#include "DdsFile.h"
#include "GameCanvas.h"
#include "RockField.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <string_view>

namespace Game
{

  namespace
  {

    constexpr auto FACINGS = static_cast<std::uint32_t>(FACING_COUNT);
    constexpr std::array<TextureDescription, TEXTURE_COUNT> FILES{{
      {"Interface", 1, false},
      {"Planet", 1, false},
      {"Wren", SHIP_SLICE_COUNT, true},
      {"WrenFits", static_cast<std::uint32_t>(FIND_COUNT) * FACINGS, true},
      {"Ram", SHIP_SLICE_COUNT, true},
      {"Lurker", SHIP_SLICE_COUNT, true},
      {"Rock", ROCK_SHAPE_COUNT* ROCK_ROTATION_FRAME_COUNT, true},
      {"Outpost", OUTPOST_FRAME_COUNT, true},
      {"Wreck", WRECK_DEBRIS_FRAME_COUNT* WRECK_SPARK_COUNT, true},
      {"Finds", static_cast<std::uint32_t>(FIND_COUNT), true},
      {"Freighter", SHIP_SLICE_COUNT, true},
      {"Scout", SHIP_SLICE_COUNT, true},
      {"EscapePod", SHIP_SLICE_COUNT, true},
      {"ScoutWreck", SHIP_WRECK_DEBRIS_FRAME_COUNT* WRECK_SPARK_COUNT* FACINGS, true},
      {"Beacon", BEACON_FRAME_COUNT, true},
      {"CargoCrate", 2, true},
      {"AccessCard", 1, true},
      {"WrenWreck", SHIP_WRECK_DEBRIS_FRAME_COUNT* WRECK_SPARK_COUNT* FACINGS, true},
      {"RamWreck", SHIP_WRECK_DEBRIS_FRAME_COUNT* WRECK_SPARK_COUNT* FACINGS, true},
      {"LurkerWreck", SHIP_WRECK_DEBRIS_FRAME_COUNT* WRECK_SPARK_COUNT* FACINGS, true},
      {"MvpUi", 1, false},
      {"CrewPortraits", 1, false},
      {"MvpEffects", 1, false},
      {"Rooms", 6, false},
      {"FirstEvening", SCENE_PICTURE_COUNT, false},
      {"RadarDish", RADAR_DISH_FRAME_COUNT, true},
      {"Courier", SHIP_SLICE_COUNT, true},
      {"CourierWreck", SHIP_WRECK_DEBRIS_FRAME_COUNT* WRECK_SPARK_COUNT* FACINGS, true},
      {"OwnRam", SHIP_SLICE_COUNT, true},
      {"DisguisedRam", SHIP_SLICE_COUNT, true},
      {"Ice", ROCK_ROTATION_FRAME_COUNT, true},
    }};

    float CycleSeconds(float _elapsedSeconds, float _periodSeconds) noexcept
    {
      return std::fmod(std::max(0.0F, _elapsedSeconds), _periodSeconds);
    }

    std::uint32_t LoopFrame(float _elapsedSeconds, float _periodSeconds, std::uint32_t _count) noexcept
    {
      const float fraction = CycleSeconds(_elapsedSeconds, _periodSeconds) / _periodSeconds;
      return std::min(static_cast<std::uint32_t>(fraction * static_cast<float>(_count)), _count - 1);
    }

  } // namespace

  const TextureDescription& DescribeTexture(TextureId _texture) noexcept
  {
    return FILES[static_cast<std::size_t>(_texture)];
  }

  std::uint32_t ShipAnimationSlice(std::uint32_t _facing, float _elapsedSeconds, bool _isThrusting, bool _isBoosting) noexcept
  {
    constexpr float FLAME_PERIOD_SECONDS = 1.0F / 12.0F;
    constexpr float NAV_PERIOD_SECONDS = 2.8F;
    constexpr float NAV_LIT_SECONDS = 0.20F;
    std::uint32_t flame = 0;
    if (_isThrusting)
    {
      flame = _isBoosting || CycleSeconds(_elapsedSeconds, FLAME_PERIOD_SECONDS) < FLAME_PERIOD_SECONDS * 0.5F ? 2U : 1U;
    }
    const bool isNavLit = CycleSeconds(_elapsedSeconds, NAV_PERIOD_SECONDS) < NAV_LIT_SECONDS;
    const std::uint32_t row = flame + (isNavLit ? static_cast<std::uint32_t>(FLAME_COUNT) : 0U);
    return row * FACINGS + _facing % FACINGS;
  }

  OutpostFrame OutpostMastFrame(float _elapsedSeconds, bool _isSupplied) noexcept
  {
    constexpr float PERIOD_SECONDS = 3.0F;
    constexpr float LIT_SECONDS = 0.4F;
    const bool isLit = CycleSeconds(_elapsedSeconds, PERIOD_SECONDS) < LIT_SECONDS;
    if (_isSupplied)
    {
      return isLit ? OutpostFrame::Supplied : OutpostFrame::SuppliedBeaconDark;
    }
    return isLit ? OutpostFrame::Restored : OutpostFrame::RestoredBeaconDark;
  }

  std::uint32_t RadarDishSlice(float _elapsedSeconds, bool _isPowered) noexcept
  {
    constexpr float TURN_SECONDS = 9.0F;
    return _isPowered ? LoopFrame(_elapsedSeconds, TURN_SECONDS, RADAR_DISH_FRAME_COUNT) : 0U;
  }

  BeaconFrame ActiveBeaconFrame(float _elapsedSeconds) noexcept
  {
    // Two short flares with a reduced glow after each, then a long quiet interval.
    constexpr float PERIOD_SECONDS = 4.0F;
    const float phaseSeconds = CycleSeconds(_elapsedSeconds, PERIOD_SECONDS);
    if (phaseSeconds < 0.16F || (phaseSeconds >= 0.45F && phaseSeconds < 0.61F))
    {
      return BeaconFrame::ActivePulse;
    }
    return phaseSeconds < 0.28F || (phaseSeconds >= 0.61F && phaseSeconds < 0.73F) ? BeaconFrame::Active : BeaconFrame::ActiveDark;
  }

  std::uint32_t WreckAnimationSlice(TextureId _texture, std::uint32_t _facing, float _elapsedSeconds) noexcept
  {
    constexpr float DEBRIS_TURN_SECONDS = 9.6F;
    constexpr float SPARK_PERIOD_SECONDS = 6.7F;
    const bool isFarshield = _texture == TextureId::Wreck;
    const std::uint32_t facings = isFarshield ? 1U : FACINGS;
    const std::uint32_t angles = isFarshield ? WRECK_DEBRIS_FRAME_COUNT : SHIP_WRECK_DEBRIS_FRAME_COUNT;
    const std::uint32_t debris = LoopFrame(_elapsedSeconds, DEBRIS_TURN_SECONDS, angles);
    const float sparkSeconds = CycleSeconds(_elapsedSeconds + 1.25F, SPARK_PERIOD_SECONDS);
    const bool isSparking = sparkSeconds < 0.18F || (sparkSeconds >= 0.32F && sparkSeconds < 0.46F);
    return (debris + (isSparking ? angles : 0U)) * facings + _facing % facings;
  }

  std::uint32_t PreviewAnimationSlice(TextureId _texture, std::uint32_t _slice, float _elapsedSeconds) noexcept
  {
    const std::uint32_t count = DescribeTexture(_texture).sliceCount;
    const std::uint32_t selected = _slice % count;
    switch (_texture)
    {
    case TextureId::Wren:
    case TextureId::Ram:
    case TextureId::Lurker:
    case TextureId::Freighter:
    case TextureId::Scout:
    case TextureId::EscapePod:
    case TextureId::Courier:
      return ShipAnimationSlice(selected % FACINGS, _elapsedSeconds, selected / FACINGS % static_cast<std::uint32_t>(FLAME_COUNT) != 0U);
    case TextureId::Wreck:
    case TextureId::ScoutWreck:
    case TextureId::WrenWreck:
    case TextureId::RamWreck:
    case TextureId::LurkerWreck:
    case TextureId::CourierWreck:
      return WreckAnimationSlice(_texture, selected % FACINGS, _elapsedSeconds);
    case TextureId::Beacon:
      if (selected == static_cast<std::uint32_t>(BeaconFrame::Offline) || selected == static_cast<std::uint32_t>(BeaconFrame::Damaged))
      {
        return selected;
      }
      return static_cast<std::uint32_t>(ActiveBeaconFrame(_elapsedSeconds));
    case TextureId::RadarDish:
      return RadarDishSlice(_elapsedSeconds, true);
    case TextureId::Rock:
      return selected / ROCK_ROTATION_FRAME_COUNT * ROCK_ROTATION_FRAME_COUNT + LoopFrame(_elapsedSeconds, 8.0F, ROCK_ROTATION_FRAME_COUNT);
    case TextureId::Outpost:
      switch (static_cast<OutpostFrame>(selected))
      {
      case OutpostFrame::Restored:
      case OutpostFrame::RestoredBeaconDark:
        return static_cast<std::uint32_t>(OutpostMastFrame(_elapsedSeconds));
      case OutpostFrame::Supplied:
      case OutpostFrame::SuppliedBeaconDark:
        return static_cast<std::uint32_t>(OutpostMastFrame(_elapsedSeconds, true));
      default:
        return selected;
      }
    default:
      constexpr float STEP_SECONDS = 0.16F;
      return (selected + LoopFrame(_elapsedSeconds, STEP_SECONDS * static_cast<float>(count), count)) % count;
    }
  }

  GameTextures LoadGameTextures(const std::filesystem::path& _directory)
  {
    GameTextures textures;
    for (const TextureDescription& file : FILES)
    {
      textures.images.push_back(Neuron::ReadDdsFile(_directory / std::format("{}.dds", file.name)));
      if (textures.images.back().sliceCount != file.sliceCount)
      {
        throw std::runtime_error(
          std::format("{}.dds has {} pictures and the game needs {}.", file.name, textures.images.back().sliceCount, file.sliceCount));
      }
    }
    textures.palette = Neuron::ReadDdsFile(_directory / "Palette.dds");
    if (textures.palette.sliceCount != LOOK_COUNT)
    {
      throw std::runtime_error(
        std::format("Palette.dds has {} sets of colors and the game needs {}.", textures.palette.sliceCount, LOOK_COUNT));
    }
    return textures;
  }

} // namespace Game
