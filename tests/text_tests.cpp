#include "text.hpp"
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}
}

int main() {
    const wchar_t* good[] = {
        L"https://www.youtube.com/shorts/ABC", L"https://youtu.be/ABC",
        L"https://vm.tiktok.com/AbC/", L"https://www.instagram.com/reel/ABC/?igsh=a%20b",
        L"HTTPS://YOUTUBE.COM/watch?v=a&x=b", L"https://www.instagram.com/reels/ABC/"
    };
    const wchar_t* bad[] = {
        L"", L"http://youtube.com/a", L"https://youtube.com.evil.com/a",
        L"https://evilyoutube.com/a", L"https://youtube.com@evil.com/a",
        L"https://evil.com@youtube.com/a", L"https://youtube.com\\@evil.com/a",
        L"https://youtube.com/a b", L"https://youtube.com/a\"", L"https://youtube.com",
        L"https://tiktok.com:444/a", L"file:///C:/test.mp4", L"--exec=calc",
        L"https://youtube.com/a\n--exec=calc"
    };
    for (auto s : good) require(validUrl(s), "valid URL rejected");
    for (auto s : bad) require(!validUrl(s), "invalid URL accepted");
    wchar_t input[100] = L"  https://youtu.be/x  \r\n";
    trim(input);
    require(std::wstring(input) == L"https://youtu.be/x", "trim");
    static wchar_t command[CAP];
    require(arg(command, L"C:\\Users\\Имя\\Мои видео\\"), "path quoting");
    require(std::wstring(command) == L"\"C:\\Users\\Имя\\Мои видео\\\\\"", "path result");
    require(arg(command, L"https://youtu.be/abc?x=1&y=2"), "URL quoting");
    require(std::wstring(command) == L"\"C:\\Users\\Имя\\Мои видео\\\\\" \"https://youtu.be/abc?x=1&y=2\"", "combined result");
    command[0] = 0;
    require(arg(command, L"a\"b") && std::wstring(command) == L"\"a\\\"b\"", "embedded quote");
    command[0] = 0;
    require(arg(command, L"") && std::wstring(command) == L"\"\"", "empty argument");
    command[0] = 0;
    std::wstring huge(CAP, L'a');
    require(!arg(command, huge.c_str()), "oversized command rejected");
    std::cout << "Passed: URL validation, trimming, argument quoting and capacity.\n";
}
