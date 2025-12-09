#include <iostream>
#include <vector>
#include <iomanip>
#include "include/u8ility.hpp"

int main() {
    // constexpr build
    constexpr u8::mchar c_static = u8::mchar::from_codepoint(0x1F600); // 😀
    
    std::cout << "Compile-time char: " << c_static << " (Codepoint = " << c_static.codepoint() << ")\n";
    std::string raw_text = "Hello 🌍! Chinese test: 狗";

    // zero-allocation
    u8::u8_view utf8_text(raw_text);
    std::cout << "\nIterate through string:\n";
    int count = 0;
    for (u8::mchar ch : utf8_text) {
        std::cout << " [" << std::setw(2) << std::setfill('0') 
                  << count++ << "] " << ch 
                  << "  (Bytes: " << (int)ch.length() 
                  << ", Codepoint: " << ch.codepoint() << ")\n";
    }
    // look for char in string
    u8::mchar dog("狗");
    for (u8::mchar ch : utf8_text) {
        if (ch == dog) {
            std::cout << "\n--> Dog found!\n";
        }
    }
    std::cout << "\n--- Stats ---\n";
    std::cout << "sizeof(mchar): " << sizeof(u8::mchar) << " bytes\n";
    std::cout << "sizeof(u8_view): " << sizeof(u8::u8_view) << " bytes\n";
    
    return 0;
}