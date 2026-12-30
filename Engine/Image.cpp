#include "pch.h"

#include "Image.h"

#include "GraphicsHelpers.h"

namespace Engine
{

Image DecodePng(std::span<const std::byte> _file)
{
  using Microsoft::WRL::ComPtr;

  ComPtr<IWICImagingFactory> factory;
  ThrowIfFailed(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)),
                "Creating the image factory");

  // WIC only reads through this pointer; its signature predates const.
  std::vector<BYTE> encoded(_file.size());
  std::memcpy(encoded.data(), _file.data(), _file.size());

  ComPtr<IWICStream> stream;
  ThrowIfFailed(factory->CreateStream(&stream), "Creating an image stream");
  ThrowIfFailed(stream->InitializeFromMemory(encoded.data(), static_cast<DWORD>(encoded.size())), "Opening an image");

  ComPtr<IWICBitmapDecoder> decoder;
  ThrowIfFailed(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder), "Reading an image");
  ComPtr<IWICBitmapFrameDecode> frame;
  ThrowIfFailed(decoder->GetFrame(0, &frame), "Reading an image frame");

  ComPtr<IWICFormatConverter> converter;
  ThrowIfFailed(factory->CreateFormatConverter(&converter), "Creating an image converter");
  ThrowIfFailed(
    converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom),
    "Converting an image");

  Image image;
  ThrowIfFailed(converter->GetSize(&image.widthPixels, &image.heightPixels), "Measuring an image");
  const UINT rowBytes = image.widthPixels * 4;
  std::vector<BYTE> pixels(static_cast<std::size_t>(rowBytes) * image.heightPixels);
  ThrowIfFailed(converter->CopyPixels(nullptr, rowBytes, static_cast<UINT>(pixels.size()), pixels.data()), "Decoding an image");
  image.bytes.resize(pixels.size());
  std::memcpy(image.bytes.data(), pixels.data(), pixels.size());
  return image;
}

} // namespace Engine
