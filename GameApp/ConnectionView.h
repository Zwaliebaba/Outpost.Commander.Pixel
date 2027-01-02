#pragma once

#include "GameCanvas.h"
#include "GameTexts.h"
#include "ScreenArea.h"
#include "Sprite.h"
#include "Starfield.h"

#include <DirectXMath.h>

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace Game
{

  /// Between two tries to reach the server.
  inline constexpr float CONNECTION_PAUSE_SECONDS = 3.0F;

  /// How it stands with the server as long as nobody can play.
  struct ConnectionState
  {
    TextId trouble{};           // From LinkConnecting to LinkElsewhere.
    std::string address{};      // Or the name, as it was asked for.
    std::string foundAddress{}; // Behind the name. Empty when nobody knows it.
    std::string ownAddresses{}; // Of this computer, with commas.
    bool isHere = false;        // The server runs on this computer.
    bool wasPlaying = false;    // It went away in the middle of the game.
    std::uint32_t tryNumber = 1;
    bool triesAgain = true;    // By itself.
    float pauseSeconds = 0.0F; // Until the next try. 0 while one goes on.
  };

  enum class ConnectionKey : std::uint8_t
  {
    TryNow,
    ShowLog,
    Close
  };

  /// What is on the screen while there is no server to play on. Your ship sends a signal to a beacon, which is the server, and the place where
  /// it stops says what is wrong. Below it stands what happened and what the player can do (Design/ADR/ADR-039-connection-screen.md).
  class ConnectionView : private GameCanvas
  {
  public:
    explicit ConnectionView(const GameTextures& _textures);

    void SetLessMotion(bool _isOn) noexcept
    {
      m_hasLessMotion = _isOn;
    }
    /// With the last picture of the game behind it, or with stars when that is empty.
    [[nodiscard]] std::span<const Neuron::Sprite> Build(const ConnectionState& _state, std::span<const Neuron::Sprite> _behind,
                                                        const DirectX::XMINT2& _mousePixel, float _frameSeconds);
    /// The game with a note over it: the server says nothing. From 0 to 1, when it counts as gone.
    [[nodiscard]] std::span<const Neuron::Sprite> BuildWarning(std::span<const Neuron::Sprite> _game, float _silentFraction);
    /// Of the keys that the last picture showed, the one at this pixel.
    [[nodiscard]] std::optional<ConnectionKey> KeyAt(const DirectX::XMINT2& _pixel) const noexcept;

  private:
    struct Report;
    struct KeyPlace
    {
      ConnectionKey key;
      Neuron::ScreenArea area;
    };

    [[nodiscard]] static const Report& ReportOf(const ConnectionState& _state) noexcept;
    void AddSignal(const ConnectionState& _state, const Report& _report);
    void AddPanelOf(const ConnectionState& _state, const Report& _report, const DirectX::XMINT2& _mousePixel);
    void AddKeys(const Report& _report, const DirectX::XMINT2& _topLeft, const DirectX::XMINT2& _mousePixel);
    void AddTry(const ConnectionState& _state, const DirectX::XMINT2& _topRight);
    /// A part of an ellipse around this pixel, twice as wide as high when it is flat like the grid of space.
    void AddArc(const DirectX::XMINT2& _center, const DirectX::XMFLOAT2& _radii, float _halfAngle, Neuron::Tint _tint);
    void AddCross(const DirectX::XMINT2& _center, Neuron::Tint _tint);
    void AddTextAround(std::string_view _text, const DirectX::XMINT2& _topMiddle, Neuron::Tint _tint);
    void AddObject(TextureId _texture, std::uint32_t _slice, const DirectX::XMINT2& _center, Look _look = Look::Normal);

    Starfield m_stars;
    std::vector<KeyPlace> m_keys;
    float m_elapsedSeconds = 0.0F;
    bool m_hasLessMotion = false;
  };

} // namespace Game
