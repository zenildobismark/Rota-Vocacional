#pragma once
#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

struct TestCase { std::string name; std::function<void()> fn; };
std::vector<TestCase>& registry();
int& failures();

struct Registrar {
    Registrar(const std::string& n, std::function<void()> f) { registry().push_back({n, std::move(f)}); }
};

#define TEST(name) \
    static void name(); \
    static Registrar reg_##name(#name, name); \
    static void name()

#define CHECK(cond) \
    do { if (!(cond)) { std::cout << "  falhou: " #cond " (" << __FILE__ << ":" << __LINE__ << ")\n"; ++failures(); } } while (0)

#define CHECK_NEAR(a, b, eps) \
    do { if (std::fabs((a) - (b)) > (eps)) { std::cout << "  falhou: " #a " ~= " #b " -> " << (a) << " vs " << (b) \
         << " (" << __FILE__ << ":" << __LINE__ << ")\n"; ++failures(); } } while (0)
