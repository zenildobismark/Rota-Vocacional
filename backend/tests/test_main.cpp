// Mini framework de testes (sem dependencias externas): evita exigir gtest/Catch2 no Windows.
#include "test_framework.h"
#include "utils/Crypto.h"
#include <iostream>

std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}
int& failures() {
    static int f = 0;
    return f;
}

int main() {
    rota::crypto::init();
    int passed = 0, failed = 0;
    for (auto& t : registry()) {
        int before = failures();
        try {
            t.fn();
        } catch (const std::exception& e) {
            std::cout << "  EXCECAO: " << e.what() << "\n";
            ++failures();
        }
        if (failures() == before) { ++passed; std::cout << "[OK]    " << t.name << "\n"; }
        else { ++failed; std::cout << "[FALHA] " << t.name << "\n"; }
    }
    std::cout << "\n" << passed << " teste(s) passaram, " << failed << " falharam.\n";
    return failed == 0 ? 0 : 1;
}
