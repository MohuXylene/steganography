#pragma once

#include <memory>
#include <fstream>
#include <string>

namespace ppm {
      struct HeaderInfo {
            char16_t magicNumber, maxColor; 
            char32_t height, width, arrayOffset;
      };
      auto readHeader(const std::unique_ptr<std::fstream>& image) -> std::unique_ptr<ppm::HeaderInfo>;

      auto encodeMessage(const std::unique_ptr<std::fstream>& image,const std::string& message,
                         const std::unique_ptr<ppm::HeaderInfo>& info) -> bool;

      auto decodeMessage(const std::unique_ptr<std::fstream>& image,
                         const std::unique_ptr<ppm::HeaderInfo>& info) -> std::string;                    
}