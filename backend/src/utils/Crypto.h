// Primitivas de seguranca baseadas em libsodium:
// hash de senha (Argon2id), SHA-256, HMAC-SHA256, tokens aleatorios e Base64URL.
#pragma once
#include <string>

namespace rota::crypto {
void init();                                                  // chama sodium_init (obrigatorio uma vez)
std::string hashPassword(const std::string& password);        // Argon2id, string autocontida com salt
bool verifyPassword(const std::string& hash, const std::string& password);
std::string randomHex(std::size_t bytes);                     // token aleatorio criptograficamente seguro
std::string sha256Hex(const std::string& data);
std::string hmacSha256(const std::string& key, const std::string& data); // bytes brutos (32)
std::string base64UrlEncode(const std::string& bytes);
bool base64UrlDecode(const std::string& text, std::string& out);
bool constantTimeEquals(const std::string& a, const std::string& b);
} // namespace rota::crypto
