#include "utils/Jwt.h"
#include "utils/Crypto.h"
#include <nlohmann/json.hpp>

namespace rota {
using json = nlohmann::json;

std::string JwtService::issue(long long userId, long long now) const {
    json header = {{"alg", "HS256"}, {"typ", "JWT"}};
    json payload = {{"sub", std::to_string(userId)},
                    {"jti", crypto::randomHex(16)},
                    {"iat", now},
                    {"exp", now + static_cast<long long>(ttlMinutes_) * 60}};
    std::string signingInput = crypto::base64UrlEncode(header.dump()) + "." + crypto::base64UrlEncode(payload.dump());
    return signingInput + "." + crypto::base64UrlEncode(crypto::hmacSha256(secret_, signingInput));
}

std::optional<JwtClaims> JwtService::verify(const std::string& token, long long now) const {
    auto d1 = token.find('.');
    if (d1 == std::string::npos) return std::nullopt;
    auto d2 = token.find('.', d1 + 1);
    if (d2 == std::string::npos || token.find('.', d2 + 1) != std::string::npos) return std::nullopt;

    std::string signingInput = token.substr(0, d2);
    std::string sigRaw;
    if (!crypto::base64UrlDecode(token.substr(d2 + 1), sigRaw)) return std::nullopt;
    if (!crypto::constantTimeEquals(sigRaw, crypto::hmacSha256(secret_, signingInput))) return std::nullopt;

    std::string headerRaw, payloadRaw;
    if (!crypto::base64UrlDecode(token.substr(0, d1), headerRaw) ||
        !crypto::base64UrlDecode(token.substr(d1 + 1, d2 - d1 - 1), payloadRaw))
        return std::nullopt;

    json header = json::parse(headerRaw, nullptr, false);
    json payload = json::parse(payloadRaw, nullptr, false);
    if (header.is_discarded() || payload.is_discarded() || !header.is_object() || !payload.is_object()) return std::nullopt;
    if (header.value("alg", "") != "HS256") return std::nullopt;   // evita ataques "alg: none"

    try {
        JwtClaims c;
        c.userId = std::stoll(payload.at("sub").get<std::string>());
        c.jti = payload.at("jti").get<std::string>();
        c.iat = payload.at("iat").get<long long>();
        c.exp = payload.at("exp").get<long long>();
        if (c.exp <= now) return std::nullopt;
        return c;
    } catch (...) {
        return std::nullopt;
    }
}
} // namespace rota
