#pragma once
#include <string>
#include <utility>

int calcParityBits(int m);
std::string encodeHamming(const std::string& data, int blockLen);
std::string introduceError(std::string code, int pos);
std::pair<std::string, int> correctHamming(std::string code);
