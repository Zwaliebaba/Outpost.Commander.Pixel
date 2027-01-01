#include "pch.h"

#include "DdsFile.h"

#include <fstream>

namespace Neuron
{

  namespace
  {

    constexpr std::uint32_t DDS_MAGIC = 0x20534444U;    // "DDS "
    constexpr std::uint32_t DX10_FOUR_CC = 0x30315844U; // "DX10"
    constexpr std::uint32_t FOUR_CC_FLAG = 0x4U;
    constexpr std::uint32_t HEADER_BYTES = 124;
    constexpr std::uint32_t PIXEL_BYTES = 4;

    /// The part of a DDS file before its pixels, as the Windows SDK documentation lays it out.
    struct DdsHeader
    {
      std::uint32_t magic;
      std::uint32_t headerBytes;
      std::uint32_t flags;
      std::uint32_t heightPixels;
      std::uint32_t widthPixels;
      std::uint32_t pitchBytes;
      std::uint32_t depth;
      std::uint32_t mipCount;
      std::array<std::uint32_t, 11> reserved;
      std::uint32_t formatBytes;
      std::uint32_t formatFlags;
      std::uint32_t fourCc;
      std::array<std::uint32_t, 5> bitMasks;
      std::array<std::uint32_t, 4> caps;
      std::uint32_t reservedEnd;
      std::uint32_t dxgiFormat; // From here on the DX10 header.
      std::uint32_t dimension;
      std::uint32_t miscFlags;
      std::uint32_t arrayCount;
      std::uint32_t alphaMode;
    };
    static_assert(sizeof(DdsHeader) == 148);

  } // namespace

  Image ReadDds(std::span<const std::byte> _file)
  {
    DdsHeader header{};
    if (_file.size() < sizeof(header))
    {
      throw std::runtime_error("The texture is too short to be a DDS file.");
    }
    std::memcpy(&header, _file.data(), sizeof(header));
    if (header.magic != DDS_MAGIC || header.headerBytes != HEADER_BYTES)
    {
      throw std::runtime_error("The texture is not a DDS file.");
    }
    const bool hasDx10Header = (header.formatFlags & FOUR_CC_FLAG) != 0 && header.fourCc == DX10_FOUR_CC;
    if (!hasDx10Header || header.dxgiFormat != DXGI_FORMAT_R8G8B8A8_UNORM || header.dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D ||
        header.mipCount > 1)
    {
      throw std::runtime_error("The texture must be an uncompressed R8G8B8A8_UNORM image without mipmaps.");
    }
    const bool hasGoodSize = header.widthPixels > 0 && header.widthPixels <= D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION &&
                             header.heightPixels > 0 && header.heightPixels <= D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    const bool hasGoodCount = header.arrayCount > 0 && header.arrayCount <= D3D12_REQ_TEXTURE2D_ARRAY_AXIS_DIMENSION;
    const std::size_t pixelBytes = std::size_t{header.widthPixels} * header.heightPixels * header.arrayCount * PIXEL_BYTES;
    if (!hasGoodSize || !hasGoodCount || _file.size() - sizeof(header) != pixelBytes)
    {
      throw std::runtime_error("The size of the texture does not match its header.");
    }
    const std::span<const std::byte> pixels = _file.subspan(sizeof(header));
    return {header.widthPixels, header.heightPixels, header.arrayCount, {pixels.begin(), pixels.end()}};
  }

  Image ReadDdsFile(const std::filesystem::path& _filePath)
  {
    std::ifstream file(_filePath, std::ios::binary | std::ios::ate);
    if (!file)
    {
      throw std::runtime_error("Unable to open the DDS file.");
    }
    const std::streamoff fileSize = file.tellg();
    if (fileSize < 0)
    {
      throw std::runtime_error("Unable to determine the DDS file size.");
    }
    if (fileSize == 0)
    {
      throw std::runtime_error("The DDS file is empty.");
    }
    std::vector<std::byte> bytes(static_cast<std::size_t>(fileSize));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size())))
    {
      throw std::runtime_error("Unable to read the DDS file.");
    }
    return ReadDds(bytes);
  }

} // namespace Neuron
