#include "auth.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include <sstream>
#include <stdexcept>
#include <vector>

namespace {

using Bytes = std::vector<unsigned char>;

// Deliberately slow, so guessing passwords from a stolen database is expensive.
constexpr int kIterations = 600000;
constexpr std::size_t kSaltBytes = 16;
constexpr std::size_t kHashBytes = 32;
constexpr std::size_t kTokenBytes = 32;
const std::string kScheme = "pbkdf2_sha256";

Bytes random_bytes(std::size_t count) {
    Bytes bytes(count);
    if (RAND_bytes(bytes.data(), static_cast<int>(count)) != 1) {
        throw std::runtime_error("Could not generate random bytes");
    }
    return bytes;
}

std::string to_hex(const Bytes& bytes) {
    static const char digits[] = "0123456789abcdef";
    std::string hex;
    hex.reserve(bytes.size() * 2);
    for (const unsigned char byte : bytes) {
        hex += digits[byte >> 4];
        hex += digits[byte & 0x0F];
    }
    return hex;
}

Bytes from_hex(const std::string& hex) {
    Bytes bytes;
    bytes.reserve(hex.size() / 2);
    for (std::size_t i = 0; i + 1 < hex.size(); i += 2) {
        bytes.push_back(static_cast<unsigned char>(std::stoi(hex.substr(i, 2), nullptr, 16)));
    }
    return bytes;
}

Bytes pbkdf2(const std::string& password, const Bytes& salt, int iterations) {
    Bytes hash(kHashBytes);
    if (PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()), salt.data(),
                          static_cast<int>(salt.size()), iterations, EVP_sha256(),
                          static_cast<int>(hash.size()), hash.data()) != 1) {
        throw std::runtime_error("Could not hash the password");
    }
    return hash;
}

}  // namespace

std::string hash_password(const std::string& password) {
    const Bytes salt = random_bytes(kSaltBytes);
    const Bytes hash = pbkdf2(password, salt, kIterations);
    return kScheme + "$" + std::to_string(kIterations) + "$" + to_hex(salt) + "$" + to_hex(hash);
}

bool verify_password(const std::string& password, const std::string& stored_hash) {
    std::istringstream parts(stored_hash);
    std::string scheme, iterations, salt, expected;
    std::getline(parts, scheme, '$');
    std::getline(parts, iterations, '$');
    std::getline(parts, salt, '$');
    std::getline(parts, expected, '$');
    if (scheme != kScheme) return false;

    const Bytes wanted = from_hex(expected);
    const Bytes actual = pbkdf2(password, from_hex(salt), std::stoi(iterations));
    // CRYPTO_memcmp takes the same time wherever the first difference is.
    return wanted.size() == actual.size() &&
           CRYPTO_memcmp(wanted.data(), actual.data(), actual.size()) == 0;
}

std::string create_token() {
    return to_hex(random_bytes(kTokenBytes));
}

std::string hash_token(const std::string& token) {
    Bytes digest(EVP_MAX_MD_SIZE);
    unsigned int length = 0;
    if (EVP_Digest(token.data(), token.size(), digest.data(), &length, EVP_sha256(), nullptr) != 1) {
        throw std::runtime_error("Could not hash the token");
    }
    digest.resize(length);
    return to_hex(digest);
}
