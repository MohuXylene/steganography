#include <fmt/core.h>
#include <fstream>
#include <string>
#include <vector>
#include <cmath>

#include "../include/ppm.h"
constexpr char EOT = 3;     // end of text sign

// zrodlo: https://pl.wikipedia.org/wiki/Portable_anymap
auto ppm::readHeader(const std::unique_ptr<std::fstream>& image) -> std::unique_ptr<ppm::HeaderInfo> {
      auto info = std::make_unique<ppm::HeaderInfo>();
      image->read(reinterpret_cast<char*>(&info->magicNumber), 2);
      if((int)info->magicNumber != 0x3650) {      // 0x3650 = P6
            return nullptr;
      }
      
      image->seekg(0, std::ios_base::end);
      auto fileSize = image->tellg();
      image->seekg(3);

      auto letter = char();
      auto nextValue = int(0);
      auto value = std::string();
      auto found = false;
      for(int i =0; i < fileSize && !found; i++) {
            image->read(&letter, 1);
            if(letter == '#') {
                  while(letter != '\n' && i < fileSize) {
                        image->read(&letter, 1);
                        i++;
                  }
            } else if(letter == ' ' || letter == '\n') {
                  if(nextValue == 0) { info->width = std::stoi(value); }
                  if(nextValue == 1) { info->height = std::stoi(value); }
                  if(nextValue == 2) { 
                        info->maxColor = std::stoi(value); 
                        info->arrayOffset = image->tellg();
                        found = true;
                  }
                  value.clear();
                  nextValue++;
            } else {
                  value += letter;
            }
      }
      
      return info;
}

auto ppm::encodeMessage(const std::unique_ptr<std::fstream>& image,const std::string& message,
                        const std::unique_ptr<ppm::HeaderInfo>& info) -> bool {
      auto rowSize = int((int)info->width);
      auto arraySize = int((int)info->height * rowSize * 3);

      if(message.size() + 1 > arraySize / 7) { return false; }

      auto character = char(0);
      auto nextChar = int(0);
      auto array = new char[arraySize];
      image->seekg((int)info->arrayOffset);
      image->read(reinterpret_cast<char*>(array), arraySize);

      for(int nextBit= 0; nextBit < message.size() * 7 + 7; nextBit++) {
            auto index = int(nextBit);
            if(nextBit % 7 == 0 && nextBit / 7 < message.size()) { 
                  character = message[nextChar++]; 
            } else if(nextBit % 7 == 0 && nextBit / 7 >= message.size()) {
                  character = EOT;    // end of text sign
            }
            // setting last bit to 0
            array[index] = array[index] & ~(1);
            // changing last bit
            array[index] = array[index] | ((character >> (nextBit % 7)) & 1);
      }

      image->seekp((int)info->arrayOffset);
      image->write(reinterpret_cast<char*>(array), arraySize);
      delete [] array;
      return true;
}

auto ppm::decodeMessage(const std::unique_ptr<std::fstream>& image,
                        const std::unique_ptr<ppm::HeaderInfo>& info) -> std::string {
      auto rowSize = int((int)info->width);
      auto arraySize = int((int)info->height * rowSize * 3);

      auto character = char(0);
      auto found = bool(false);
      auto message = std::string();
      auto array = new char[arraySize];
      image->seekg((int)info->arrayOffset);

      image->read(reinterpret_cast<char*>(array), arraySize);
      for(int nextBit = 0; nextBit < arraySize && !found; nextBit++) {
            auto index = int(nextBit);
            if(nextBit % 7 == 0 && character != 0) {
                  if(character == EOT) {    // end of text sign
                        found = true;
                        break;
                  }
                  message += character & 0b01111111;
                  character = 0;
            }
            auto lastBit = array[index] & 1;
            character = character | (lastBit << (nextBit % 7));
      }

      image->seekp((int)info->arrayOffset);
      image->write(reinterpret_cast<char*>(array), arraySize);

      delete [] array;
      return message;
}