#pragma once

#include <memory>
#include <fstream>
#include <string>

namespace bmp {
      struct HeaderInfo {
            char32_t size, DIB, width, height;
            char16_t signature, bitsPerPixel;
      };
      auto readHeader(const std::unique_ptr<std::fstream>& image) -> std::unique_ptr<bmp::HeaderInfo>;

      auto encodeMessage(const std::unique_ptr<std::fstream>& image,const std::string& message,
                         const std::unique_ptr<bmp::HeaderInfo>& info) -> bool;

      auto decodeMessage(const std::unique_ptr<std::fstream>& image,
                         const std::unique_ptr<bmp::HeaderInfo>& info) -> std::string;
}