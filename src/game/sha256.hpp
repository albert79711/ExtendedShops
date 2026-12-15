// ExtendedShops - SHA-256 of bytes and files through Windows' own BCrypt, for checking a download against the hash
// GitHub lists for it (plugin/auto_update.cpp). Hashes are written as 64 lower-case hex digits.
#pragma once

#include <cstddef>
#include <string>

namespace extshops {

// Fed piece by piece while a file is downloaded; hex() ends it.
class Sha256 {
public:
    Sha256();
    ~Sha256();
    Sha256(const Sha256&) = delete;
    Sha256& operator=(const Sha256&) = delete;
    bool ready() const { return hash_ != nullptr; }
    void add(const void* data, size_t size);
    std::string hex(); // "" when Windows refused the hash

private:
    void* algorithm_ = nullptr;
    void* hash_ = nullptr;
};

std::string sha256_of_file(const std::wstring& path); // "" when the file cannot be read

// "sha256:ABC..." or "abc..." as 64 lower-case hex digits, "" when it is no SHA-256.
std::string sha256_from_text(const std::string& text);

} // namespace extshops
