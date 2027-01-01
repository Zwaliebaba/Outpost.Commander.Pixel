#include "pch.h"

#include "Wave.h"

namespace Neuron
{

  namespace
  {

    constexpr std::uint32_t RIFF_TAG = 0x46464952U;   // "RIFF"
    constexpr std::uint32_t WAVE_TAG = 0x45564157U;   // "WAVE"
    constexpr std::uint32_t FORMAT_TAG = 0x20746D66U; // "fmt "
    constexpr std::uint32_t DATA_TAG = 0x61746164U;   // "data"

    constexpr std::uint16_t INTEGER_FORMAT = 1;
    constexpr std::uint16_t FLOAT_FORMAT = 3;
    constexpr std::uint16_t EXTENSIBLE_FORMAT = 0xFFFEU; // The real format is further on.

    /// The part of the format that every .wav file has.
    struct WaveFormat
    {
      std::uint16_t format;
      std::uint16_t channelCount;
      std::uint32_t framesPerSecond;
      std::uint32_t bytesPerSecond;
      std::uint16_t frameBytes;
      std::uint16_t bitsPerSample;
    };
    static_assert(sizeof(WaveFormat) == 16);

    template <typename T> T ReadAt(std::span<const std::byte> _bytes, std::size_t _offset)
    {
      T value{};
      if (_offset > _bytes.size() || _bytes.size() - _offset < sizeof(T))
      {
        throw std::runtime_error("it ends too early");
      }
      std::memcpy(&value, _bytes.data() + _offset, sizeof(T));
      return value;
    }

    void TakeFormat(std::span<const std::byte> _chunk, Wave& _wave)
    {
      constexpr std::size_t REAL_FORMAT_OFFSET = 24;
      constexpr std::uint32_t MIN_FRAMES_PER_SECOND = 1000; // What XAudio2 can play.
      constexpr std::uint32_t MAX_FRAMES_PER_SECOND = 200000;
      const auto format = ReadAt<WaveFormat>(_chunk, 0);
      const std::uint16_t kind = format.format == EXTENSIBLE_FORMAT ? ReadAt<std::uint16_t>(_chunk, REAL_FORMAT_OFFSET) : format.format;
      const std::uint32_t bits = format.bitsPerSample;
      const bool isInteger = kind == INTEGER_FORMAT && (bits == 8 || bits == 16 || bits == 24 || bits == 32);
      const bool isFloat = kind == FLOAT_FORMAT && bits == 32;
      if (!isInteger && !isFloat)
      {
        throw std::runtime_error("only PCM of 8, 16, 24 or 32 bits and 32-bit floats can be played, without compression");
      }
      if (format.channelCount < 1 || format.channelCount > 2 || format.frameBytes != format.channelCount * bits / 8)
      {
        throw std::runtime_error("only one or two channels can be played");
      }
      if (format.framesPerSecond < MIN_FRAMES_PER_SECOND || format.framesPerSecond > MAX_FRAMES_PER_SECOND)
      {
        throw std::runtime_error("the sample rate must be from 1000 to 200000 Hz");
      }
      _wave.channelCount = format.channelCount;
      _wave.framesPerSecond = format.framesPerSecond;
      _wave.bitsPerSample = bits;
      _wave.isFloat = isFloat;
    }

  } // namespace

  Wave ReadWave(std::span<const std::byte> _file)
  {
    constexpr std::size_t FIRST_CHUNK = 12;
    constexpr std::size_t CHUNK_HEADER_BYTES = 8;
    constexpr std::size_t MAX_DATA_BYTES = 0x7FFFFFFFU;
    if (_file.size() < FIRST_CHUNK || ReadAt<std::uint32_t>(_file, 0) != RIFF_TAG || ReadAt<std::uint32_t>(_file, 8) != WAVE_TAG)
    {
      throw std::runtime_error("this is not a .wav file");
    }
    Wave wave;
    std::span<const std::byte> data;
    std::span<const std::byte> rest = _file.subspan(FIRST_CHUNK);
    while (rest.size() >= CHUNK_HEADER_BYTES)
    {
      const auto tag = ReadAt<std::uint32_t>(rest, 0);
      const std::size_t sizeBytes = ReadAt<std::uint32_t>(rest, 4);
      rest = rest.subspan(CHUNK_HEADER_BYTES);
      if (sizeBytes > rest.size())
      {
        throw std::runtime_error("it ends too early");
      }
      if (tag == FORMAT_TAG)
      {
        TakeFormat(rest.first(sizeBytes), wave);
      }
      else if (tag == DATA_TAG)
      {
        data = rest.first(sizeBytes);
      }
      // Every chunk starts at an even place. Some programs forget that after the last one.
      rest = rest.subspan(std::min(sizeBytes + sizeBytes % 2, rest.size()));
    }
    if (wave.channelCount == 0)
    {
      throw std::runtime_error("it does not say what format it has");
    }
    const std::size_t wholeBytes = data.size() - data.size() % wave.FrameBytes();
    if (wholeBytes == 0 || wholeBytes > MAX_DATA_BYTES)
    {
      throw std::runtime_error("it has no sound in it, or more than 2 GB");
    }
    wave.bytes.assign(data.begin(), data.begin() + static_cast<std::ptrdiff_t>(wholeBytes));
    return wave;
  }

} // namespace Neuron
