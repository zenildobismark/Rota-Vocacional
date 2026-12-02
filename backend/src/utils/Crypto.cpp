#include "utils/Crypto.h"
#include <sodium.h>
#include <stdexcept>
#include <vector>

namespace rota::crypto {

void init() {
    if (sodium_init() < 0) throw std::runtime_error("Falha ao inicializar a libsodium.");
}

std::string hashPassword(const std::string& password) {
    char out[crypto_pwhash_STRBYTES];
    if (crypto_pwhash_str(out, password.c_str(), password.size(), crypto_pwhash_OPSLIMIT_INTERACTIVE,
                          crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0)
        throw std::runtime_error("Memória insuficiente para calcular o hash de senha.");
    return std::string(out);
}

bool verifyPassword(const std::string& hash, const std::string& password) {
    return crypto_pwhash_str_verify(hash.c_str(), password.c_str(), password.size()) == 0;
}

std::string randomHex(std::size_t bytes) {
    std::vector<unsigned char> buf(bytes);
    randombytes_buf(buf.data(), buf.size());
    std::string hex(bytes * 2 + 1, '\0');
    sodium_bin2hex(hex.data(), hex.size(), buf.data(), buf.size());
    hex.resize(bytes * 2);
    return hex;
}

std::string sha256Hex(const std::string& data) {
    unsigned char h[crypto_hash_sha256_BYTES];
    crypto_hash_sha256(h, reinterpret_cast<const unsigned char*>(data.data()), data.size());
    std::string hex(sizeof(h) * 2 + 1, '\0');
    sodium_bin2hex(hex.data(), hex.size(), h, sizeof(h));
    hex.resize(sizeof(h) * 2);
    return hex;
}

std::string hmacSha256(const std::string& key, const std::string& data) {
    crypto_auth_hmacsha256_state st;
    crypto_auth_hmacsha256_init(&st, reinterpret_cast<const unsigned char*>(key.data()), key.size());
    crypto_auth_hmacsha256_update(&st, reinterpret_cast<const unsigned char*>(data.data()), data.size());
    unsigned char out[crypto_auth_hmacsha256_BYTES];
    crypto_auth_hmacsha256_final(&st, out);
    return std::string(reinterpret_cast<char*>(out), sizeof(out));
}

std::string base64UrlEncode(const std::string& bytes) {
    std::vector<char> buf(sodium_base64_ENCODED_LEN(bytes.size(), sodium_base64_VARIANT_URLSAFE_NO_PADDING));
    sodium_bin2base64(buf.data(), buf.size(), reinterpret_cast<const unsigned char*>(bytes.data()), bytes.size(),
                      sodium_base64_VARIANT_URLSAFE_NO_PADDING);
    return std::string(buf.data());
}

bool base64UrlDecode(const std::string& text, std::string& out) {
    std::vector<unsigned char> buf(text.size() + 1);
    std::size_t len = 0;
    if (sodium_base642bin(buf.data(), buf.size(), text.c_str(), text.size(), nullptr, &len, nullptr,
                          sodium_base64_VARIANT_URLSAFE_NO_PADDING) != 0)
        return false;
    out.assign(reinterpret_cast<char*>(buf.data()), len);
    return true;
}

bool constantTimeEquals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    return sodium_memcmp(a.data(), b.data(), a.size()) == 0;
}
} // namespace rota::crypto
