#include <fmt/core.h>
#include <fmt/ranges.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

#include <format> // for file_time_type format
#include <chrono>

#include "../include/bmp.h"
#include "../include/ppm.h"

const std::vector<std::string> SUPPORTED_EXTENSIONS = {".bmp", ".ppm"};

auto openFile(std::string dir) -> std::unique_ptr<std::fstream>;
auto checkFile(std::filesystem::path path) -> bool;

auto info(std::string dir) -> int {
      namespace fs = std::filesystem;

      auto path = fs::path(dir);
      if(!checkFile(path)) {
            return 1;
      }
      auto file = openFile(dir);
      if(file == nullptr) {
            return 1;
      }
      auto extension = path.extension().string();
      if(extension.compare(".bmp") == 0) {
            auto fileInfo = bmp::readHeader(file);
            if(fileInfo == nullptr || (int)fileInfo->signature != 0x4D42) { // 0x424D == BM
                  fmt::print("file: {} format of the image is not recognized\n", dir);
                  return 1;
            }

            // fmt::print("bpp: {}\n", (int)fileInfo->bitsPerPixel);
            fmt::print("extension: {}\n", extension);
            fmt::print("dimensions: {}px x {}px\n", (int)fileInfo->width, std::abs((int)fileInfo->height));
            fmt::print("size: {} bytes\n", (int)fileInfo->size);
      } else if(extension.compare(".ppm") == 0) {
            auto fileInfo = ppm::readHeader(file);
            if(fileInfo == nullptr) {
                  fmt::print("file: {} format of the image is not recognized\n", dir);
                  return 1;
            }

            fmt::print("extension: {}\n", extension);
            fmt::print("dimensions: {}px x {}px\n", (int)fileInfo->width, std::abs((int)fileInfo->height));
            auto size = int((int)fileInfo->width * (int)fileInfo->height + (int)fileInfo->arrayOffset);
            fmt::print("size: {} bytes\n", size);
      }
      auto ftt = fs::file_time_type(fs::last_write_time(path));
      fmt::print("last time modified: {}\n", std::format("{}", ftt));
      return 0;
}

auto encode(std::string dir, std::string message) -> int {
      namespace fs = std::filesystem;

      auto path = fs::path(dir);
      if(!checkFile(path)) {
            return 1;
      }
      auto file = openFile(path.string());
      if(file == nullptr) {
            return 1;
      }
      auto extension = path.extension().string();
      if(extension.compare(".bmp") == 0) {
            auto fileInfo = bmp::readHeader(file);
            if(fileInfo == nullptr || (int)fileInfo->signature != 0x4D42) { // 0x424D == BM
                  fmt::print("file: {} format of the image is not recognized\n", dir);
                  return 1;
            }
            bmp::encodeMessage(file, message, fileInfo);
      } else if(extension.compare(".ppm") == 0) {
            auto fileInfo = ppm::readHeader(file);
            if(fileInfo == nullptr) {
                  fmt::print("file: {} format of the image is not recognized\n", dir);
                  return 1;
            }
            ppm::encodeMessage(file, message, fileInfo);
            // fmt::print("message: {}\n", ppm::decodeMessageI(file, fileInfo));
      }
      fmt::print("successfully encoded the image\n");
      return 0;
}

auto decode(std::string dir) -> int {
      namespace fs = std::filesystem;

      auto path = fs::path(dir);
      if(!checkFile(path)) {
            return 1;
      }
      auto file = openFile(dir);
      if(file == nullptr) {
            return 1;
      }
      auto extension = path.extension().string();
      if(extension.compare(".bmp") == 0) {
            auto fileInfo = bmp::readHeader(file);
            if(fileInfo == nullptr || (int)fileInfo->signature != 0x4D42) { // 0x424D == BM
                  fmt::print("file: {} format of the image is not recognized\n", dir);
                  return 1;
            }
            fmt::print("message: {}\n", bmp::decodeMessage(file, fileInfo));
      } else if(extension.compare(".ppm") == 0) {
            auto fileInfo = ppm::readHeader(file);
            if(fileInfo == nullptr) {
                  fmt::print("file: {} format of the image is not recognized\n", dir);
                  return 1;
            }
            fmt::print("message: {}\n", ppm::decodeMessage(file, fileInfo));
      }
      return 0;
}

auto check(std::string dir, std::string message) -> int {
      namespace fs = std::filesystem;

      auto path = fs::path(dir);
      if(!checkFile(path)) {
            return 1;
      }
      auto file = openFile(dir);
      if(file == nullptr) {
            return 1;
      }
      auto extension = path.extension().string();
      if(extension.compare(".bmp") == 0) {
            auto fileInfo = bmp::readHeader(file);
            if(fileInfo == nullptr || (int)fileInfo->signature != 0x4D42) { // 0x424D == BM
                  fmt::print("file: {} format of the image is not recognized\n", dir);
                  return 1;
            }
            auto width = int(fileInfo->width);
            auto height = int(std::abs((int)fileInfo->height));
            auto rowSize = int((int)fileInfo->bitsPerPixel / 8 * width);
            auto arraySize = height * rowSize;

            if(message.size() + 1 > arraySize / 7) {
                  fmt::print("message is too long to fit into the image\n");
                  return 1;
            }
            fmt::print("message is good for encoding");
      } else if(extension.compare(".ppm") == 0) {
            auto fileInfo = ppm::readHeader(file);
            if(fileInfo == nullptr) {
                  fmt::print("file: {} format of the image is not recognized\n", dir);
                  return 1;
            }
            auto arraySize = fileInfo->width * fileInfo->height;
            if(message.size() + 1 > arraySize / 7) {
                  fmt::print("message is too long to fit into the image\n");
                  return 1;
            }
            fmt::print("message is good for encoding");
      }
      return 0;
}

auto help() -> void {
      fmt::print("manual: \n\n");
      fmt::print("supported formats: \n");
      fmt::print("\t{} \n", fmt::join(SUPPORTED_EXTENSIONS,", "));
      fmt::print("flags: \n");
      fmt::print("\t-i, -info:\t\"file\" \n");
      fmt::print("\t-e, -encode:\t\"file\" \"message\"\n");
      fmt::print("\t-d, -decode:\t\"file\"\n");
      fmt::print("\t-c, -check:\t\"file\" \"message\"\n");
      fmt::print("\t-h, -help\n");
      }

auto checkFile(std::filesystem::path path) -> bool {
      namespace fs = std::filesystem;

      if(!fs::exists(path)) {
            fmt::print("file: {} does not exist\n", path.string());
            return false;
      }
      if(!fs::is_regular_file(path)) {
            fmt::print("file: {} is not a regular file\n", path.string());
            return false;
      }
      auto extension = path.extension().string();
      if(std::ranges::find(SUPPORTED_EXTENSIONS, extension) == SUPPORTED_EXTENSIONS.end()) {
            fmt::print("extension: {} is not supported\n", extension);
            return false;
      }
      return true;
      }

auto openFile(std::string dir) -> std::unique_ptr<std::fstream> {
      auto file = std::make_unique<std::fstream>(dir, std::ios::out | std::ios::in | std::ios::binary);
      if(!(*file)) {
            fmt::print("file: {} can not be open\n", dir);
            return nullptr;
      }
      return file;
}


auto main(int argc, char* argv[]) -> int {
      auto flag = std::string();
      if(argc >= 2) {
            flag = argv[1];
      }

      if(argc == 3 && (flag.compare("-i") == 0 || flag.compare("-info") == 0)) { 
            info(argv[2]); 
      }
      else if(argc == 4 && (flag.compare("-e") == 0 || flag.compare("-encode") == 0)) { 
            encode(argv[2], argv[3]); 
      }
      else if(argc == 3 && (flag.compare("-d") == 0 || flag.compare("-decode") == 0)) { 
            decode(argv[2]); 
      }
      else if(argc == 4 && (flag.compare("-c") == 0 || flag.compare("-check") == 0)) { 
            check(argv[2], argv[3]); 
      }
      else if(argc == 2 && (flag.compare("-h") == 0 || flag.compare("-help") == 0)) { 
            help(); 
      }
      else { 
            fmt::print("incorrect usage\n");
            help(); 
      }
      return 0;
}