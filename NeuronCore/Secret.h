#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Neuron
{

  /// 32 bytes: a secret that nobody can guess, or the SHA-256 of something.
  using Digest = std::array<std::byte, 32>;

  /// From the random numbers of Windows that are meant for secrets. Throws when it has none.
  [[nodiscard]] Digest RandomSecret();
  /// SHA-256. It tells whether two things are the same, and not what they are.
  [[nodiscard]] Digest HashOf(std::span<const std::byte> _bytes);

  /// Two letters for each byte, for a file or a name of a file.
  [[nodiscard]] std::string HexOf(std::span<const std::byte> _bytes);
  /// Nothing when it is not that.
  [[nodiscard]] std::optional<std::vector<std::byte>> BytesOfHex(std::string_view _text);
  /// Nothing when it is not that, or of another length.
  [[nodiscard]] std::optional<Digest> DigestOfHex(std::string_view _text);

  /// Hidden by Windows, so that only the same user on the same computer can read it. Throws when Windows refuses.
  [[nodiscard]] std::vector<std::byte> HideForUser(std::span<const std::byte> _bytes);
  /// Nothing when it was hidden by somebody else or somewhere else, or when it was changed.
  [[nodiscard]] std::optional<std::vector<std::byte>> ShowToUser(std::span<const std::byte> _hidden);

} // namespace Neuron
