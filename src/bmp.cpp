#include <fstream>
#include <string>
#include <cmath>
#include <fmt/core.h>
#include "../include/bmp.h"

constexpr char EOT = 3;     // end of text sign

// zrodlo: https://en.wikipedia.org/wiki/BMP_file_format
auto bmp::readHeader(const std::unique_ptr<std::fstream>& image) -> std::unique_ptr<bmp::HeaderInfo> {
      auto info = std::make_unique<bmp::HeaderInfo>();
      // zrodlo: https://en.cppreference.com/w/cpp/io/basic_istream/seekg
      image->seekg(0);
      image->read(reinterpret_cast<char*>(&info->signature), 2);
      image->read(reinterpret_cast<char*>(&info->size), 4);
      image->seekg(14);
      image->read(reinterpret_cast<char*>(&info->DIB), 4);

      switch((int)info->DIB) {
            case 124:   // BITMAPV5HEADER
            case 40:    // BITMAPINFOHEADER
                  image->read(reinterpret_cast<char*>(&info->width), 4);
                  image->read(reinterpret_cast<char*>(&info->height), 4);
                  image->seekg(28);
                  break;
            case 12:    // BITMAPCOREHEADER OS21XBITMAPHEADER
                  image->read(reinterpret_cast<char*>(&info->width), 2);
                  image->read(reinterpret_cast<char*>(&info->height), 2);
                  image->seekg(24);
                  break;
            default:
                  return nullptr;
      }
      image->read(reinterpret_cast<char*>(&info->bitsPerPixel), 2);
      return info;
}

auto bmp::encodeMessage(const std::unique_ptr<std::fstream>& image,
      const std::string& message, const std::unique_ptr<bmp::HeaderInfo>& info) -> bool {
      auto bpp = int(info->bitsPerPixel);
      auto width = int(info->width);
      auto height = int(std::abs((int)info->height));
      auto rowByteSize = int(std::ceil((double)bpp / 32 * width) * 4);
      auto rowSize = int(bpp / 8 * width);
      auto padding = int(rowByteSize - rowSize);
      auto arrayByteSize = int(rowByteSize * height);
      auto arraySize = int(rowSize * height);
      auto arrayOffset = int((int)info->DIB + 14);
      if(message.size() + 1 > arraySize / 7) { return false; }

      auto row = int(-1);
      auto character = char();
      auto nextChar = int(0);
      auto array = new char8_t[arrayByteSize]();
      image->seekg(arrayOffset);
      image->read(reinterpret_cast<char*>(array), arrayByteSize);
      
      for(int nextBit = 0; nextBit < message.size() * 7 + 7; nextBit++) {
            if(nextBit % rowSize == 0) { 
                  row++;
            }
            auto index = nextBit + padding * row; 

            if(nextBit % 7 == 0 && nextBit/ 7 < message.size()) { 
                  character = message[nextChar++]; 
            } else if(nextBit % 7 == 0 && nextBit / 7 >= message.size()) {
                  character = EOT;    // end of text sign
            }
            // setting last bit to 0
            array[index] = array[index] & ~(1);
            // changing last bit
            array[index] = array[index] | ((character >> (nextBit % 7)) & 1);
      }

      image->seekp(arrayOffset);
      image->write(reinterpret_cast<char*>(array), arrayByteSize);
      delete [] array;
      return true;
}     

auto bmp::decodeMessage(const std::unique_ptr<std::fstream>& image,
                          const std::unique_ptr<bmp::HeaderInfo>& info) -> std::string {
      auto bpp = int(info->bitsPerPixel);
      auto width = int(info->width);
      auto height = int(std::abs((int)info->height));
      auto rowByteSize = int(std::ceil((double)bpp / 32 * width) * 4);
      auto rowSize = int(bpp / 8 * width);
      auto arrayByteSize = int(rowByteSize * height);
      auto arraySize = int(rowSize * height);
      auto arrayOffset = int((int)info->DIB + 14);
      auto padding = int(rowByteSize - rowSize);

      auto row = int(-1);
      auto character = char(0);
      auto found = bool(false);
      auto message = std::string();
      auto array = new char8_t[arrayByteSize]();
      image->seekg(arrayOffset);
      image->read(reinterpret_cast<char*>(array), arrayByteSize);

      for(int nextBit = 0; nextBit < arraySize && !found; nextBit++) {
            if(nextBit % rowSize == 0) { 
                  row++; 
            }
            if(nextBit % 7 == 0 && character != 0) {
                  if(character == EOT) {    // end of text sign
                        found = true;
                        break;
                  }
                  message += character & 0b01111111;
                  character = 0;
            }
            auto lastBit = array[nextBit + padding * row] & 1;
            character = character | (lastBit << (nextBit % 7));
      }

      delete [] array;
      return message;
}