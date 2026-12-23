#include "encryption.hpp"
#include <utility>

namespace {
int hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
}

std::string encrypt(const std::string& msg, const std::string& key) {
    if (key.empty()) return msg;
    
    std::string out = msg;
    for (size_t i = 0; i < out.length(); i++) {
        out[i] ^= key[i % key.length()];
    }
    return out;
}

std::string decrypt(const std::string& msg, const std::string& key) {
    return encrypt(msg, key);
}

std::string encode_hex(const std::string& bytes) {
    static const char digits[] = "0123456789abcdef";
    std::string hex;
    hex.reserve(bytes.size() * 2);
    for (unsigned char byte : bytes) {
        hex.push_back(digits[byte >> 4]);
        hex.push_back(digits[byte & 0x0f]);
    }
    return hex;
}

bool decode_hex(const std::string& hex, std::string& bytes) {
    if (hex.size() % 2 != 0) return false;

    std::string decoded;
    decoded.reserve(hex.size() / 2);
    for (size_t i = 0; i < hex.size(); i += 2) {
        int high = hex_value(hex[i]);
        int low = hex_value(hex[i + 1]);
        if (high < 0 || low < 0) return false;
        decoded.push_back(static_cast<char>((high << 4) | low));
    }

    bytes = std::move(decoded);
    return true;
}
