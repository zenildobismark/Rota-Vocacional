// Testes de seguranca e validacao: JWT, hash de senha e regras de entrada.
#include "test_framework.h"
#include "utils/Crypto.h"
#include "utils/Jwt.h"
#include "utils/Validation.h"

using namespace rota;

TEST(senha_hash_argon2_verifica_e_nao_guarda_texto_puro) {
    std::string h = crypto::hashPassword("Senha123");
    CHECK(h.find("Senha123") == std::string::npos);
    CHECK(h.rfind("$argon2", 0) == 0);
    CHECK(crypto::verifyPassword(h, "Senha123"));
    CHECK(!crypto::verifyPassword(h, "senha123"));
    CHECK(crypto::hashPassword("Senha123") != h);       // sal diferente a cada hash
}

TEST(jwt_emite_e_valida) {
    JwtService jwt("uma-chave-secreta-com-mais-de-32-caracteres!", 60);
    std::string t = jwt.issue(42, 1000);
    auto c = jwt.verify(t, 1010);
    CHECK(c.has_value());
    CHECK(c->userId == 42);
    CHECK(c->jti.size() == 32);
    CHECK(c->exp == 1000 + 3600);
}

TEST(jwt_expirado_e_rejeitado) {
    JwtService jwt("uma-chave-secreta-com-mais-de-32-caracteres!", 1);
    std::string t = jwt.issue(7, 1000);
    CHECK(jwt.verify(t, 1059).has_value());
    CHECK(!jwt.verify(t, 1060).has_value());
}

TEST(jwt_adulterado_ou_outra_chave_e_rejeitado) {
    JwtService jwt("uma-chave-secreta-com-mais-de-32-caracteres!", 60);
    JwtService outro("outra-chave-secreta-com-mais-de-32-caracteres", 60);
    std::string t = jwt.issue(1, 1000);
    CHECK(!outro.verify(t, 1001).has_value());
    // troca um caractere do payload
    std::string adulterado = t;
    std::size_t p = adulterado.find('.') + 3;
    adulterado[p] = adulterado[p] == 'A' ? 'B' : 'A';
    CHECK(!jwt.verify(adulterado, 1001).has_value());
    CHECK(!jwt.verify("lixo", 1001).has_value());
    CHECK(!jwt.verify("a.b.c", 1001).has_value());
}

TEST(jwt_alg_none_e_rejeitado) {
    JwtService jwt("uma-chave-secreta-com-mais-de-32-caracteres!", 60);
    std::string h = crypto::base64UrlEncode(R"({"alg":"none","typ":"JWT"})");
    std::string p = crypto::base64UrlEncode(R"({"sub":"1","jti":"abc","iat":1,"exp":99999999999})");
    CHECK(!jwt.verify(h + "." + p + ".", 10).has_value());
}

TEST(base64url_ida_e_volta) {
    std::string raw("ol\xC3\xA1 mundo\x00\xFF", 12), back;
    CHECK(crypto::base64UrlDecode(crypto::base64UrlEncode(raw), back));
    CHECK(back == raw);
}

TEST(sha256_valor_conhecido) {
    CHECK(crypto::sha256Hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

TEST(validacao_email) {
    CHECK(isValidEmail("ana.silva@exemplo.com.br"));
    CHECK(!isValidEmail("ana@"));
    CHECK(!isValidEmail("ana@exemplo"));
    CHECK(!isValidEmail("ana silva@exemplo.com"));
    CHECK(normalizeEmail("  Ana@Exemplo.COM ") == "ana@exemplo.com");
}

TEST(validacao_senha) {
    CHECK(isStrongPassword("abcdefg1"));
    CHECK(!isStrongPassword("abc123"));        // curta
    CHECK(!isStrongPassword("abcdefgh"));      // sem numero
    CHECK(!isStrongPassword("12345678"));      // sem letra
}

TEST(validacao_data) {
    CHECK(isValidDate("2000-02-29"));
    CHECK(!isValidDate("2001-02-29"));
    CHECK(!isValidDate("2000-13-01"));
    CHECK(!isValidDate("2999-01-01"));         // futuro
    CHECK(!isValidDate("01/01/2000"));
}

TEST(validacao_tamanho_utf8_conta_caracteres) {
    CHECK(utf8Length("João") == 4);
    CHECK(utf8Length("") == 0);
}
