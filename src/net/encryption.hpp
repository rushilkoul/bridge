#pragma once
#include <string>

std::string encrypt(const std::string& msg, const std::string& key);
std::string decrypt(const std::string& msg, const std::string& key);
std::string encode_hex(const std::string& bytes);
bool decode_hex(const std::string& hex, std::string& bytes);
