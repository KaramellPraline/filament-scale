#pragma once
// Minimaler Arduino-Ersatz für native Unit-Tests (nur was Parser/config.h brauchen)
#include <string>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <algorithm>

class String : public std::string {
public:
    String() = default;
    String(const char* s) : std::string(s ? s : "") {}
    String(const std::string& s) : std::string(s) {}
    unsigned int length() const { return (unsigned int)size(); }
    void reserve(unsigned int n) { std::string::reserve(n); }
    const char* c_str() const { return std::string::c_str(); }
    String& operator+=(char c) { push_back(c); return *this; }
    String& operator+=(const char* s) { append(s); return *this; }
    String& operator+=(const String& s) { append(s); return *this; }
};

struct SerialStub {
    void println(const char*) {}
    void println(const String&) {}
    void printf(const char*, ...) {}
};
static SerialStub Serial;

using std::min;
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
