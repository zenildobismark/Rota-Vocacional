#include "utils/Validation.h"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <regex>

namespace rota {

std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(ws) - b + 1);
}

std::string normalizeEmail(const std::string& s) {
    std::string r = trim(s);
    std::transform(r.begin(), r.end(), r.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return r;
}

std::size_t utf8Length(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) ++n;
    return n;
}

bool isValidEmail(const std::string& email) {
    static const std::regex re(R"(^[A-Za-z0-9._%+\-]+@[A-Za-z0-9\-]+(\.[A-Za-z0-9\-]+)*\.[A-Za-z]{2,}$)");
    return email.size() <= 190 && std::regex_match(email, re);
}

bool isStrongPassword(const std::string& p) {
    std::size_t len = utf8Length(p);
    if (len < 8 || p.size() > 72) return false;   // 72 bytes: limite prudente de entrada
    bool letter = false, digit = false;
    for (unsigned char c : p) {
        if (std::isalpha(c)) letter = true;
        if (std::isdigit(c)) digit = true;
    }
    return letter && digit;
}

bool isValidDate(const std::string& d) {
    static const std::regex re(R"(^\d{4}-\d{2}-\d{2}$)");
    if (!std::regex_match(d, re)) return false;
    int y = std::stoi(d.substr(0, 4)), m = std::stoi(d.substr(5, 2)), day = std::stoi(d.substr(8, 2));
    if (y < 1900 || m < 1 || m > 12 || day < 1) return false;
    static const int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = dim[m - 1] + ((m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) ? 1 : 0);
    if (day > maxDay) return false;
    std::time_t t = std::time(nullptr);
    std::tm* now = std::gmtime(&t);
    int cur = (now->tm_year + 1900) * 10000 + (now->tm_mon + 1) * 100 + now->tm_mday;
    return y * 10000 + m * 100 + day <= cur;
}
} // namespace rota
