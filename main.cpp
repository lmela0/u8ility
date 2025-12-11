#include "include/u8ility.hpp"
#include <iomanip>
#include <iostream>
#include <ostream>
#include <string>

// local helper to print mchar internal details (demonstration purposes)
void print_mchar(const u8::mchar &c, const std::string &label) {
  std::cout << label << ": ";
  if (c.length() == 0) {
    std::cout << "Empty/Invalid\n";
  } else {
    std::cout << "Len=" << (int)c.length() << " [";
    for (int i = 0; i < c.length(); ++i) {
      std::cout << std::hex << std::setw(2) << std::setfill('0')
                << (unsigned int)(unsigned char)c.data(i) << " ";
    }
    std::cout << "] CP=" << std::hex << c.codepoint() << std::dec << "\n";
  }
}

void utf16_32_test() {
  std::cout << std::endl << "--- utf-16/utf-32 validation ---" << std::endl;
  std::cout << std::endl
            << "## from_codepoint" << std::endl
            << "-----------------" << std::endl;

  // standard codepoint
  print_mchar(u8::mchar::from_codepoint(0x41), "ASCII A (0x41)");
  print_mchar(u8::mchar::from_codepoint(0x1F600), "Emoji 😀 (0x1F600)");

  // surrogate codepoints -> URC
  print_mchar(u8::mchar::from_codepoint(0xD800), "High Surrogate (0xD800)");
  print_mchar(u8::mchar::from_codepoint(0xDFFF), "Low Surrogate (0xDFFF)");

  // out of range codepoint -> URC
  print_mchar(u8::mchar::from_codepoint(0x110000), "Out of range (0x110000)");

  std::cout << std::endl
            << "## char32_t ctors" << std::endl
            << "-----------------" << std::endl;
  char32_t c32_valid = U'🌍';
  u8::mchar m32_valid(c32_valid);
  print_mchar(m32_valid, "char32_t '🌍'");

  char32_t c32_invalid_surrogate = 0xD800;
  u8::mchar m32_invalid(c32_invalid_surrogate);
  print_mchar(m32_invalid, "char32_t surrogate (0xD800)");

  const char32_t *s32 = U"狗";
  u8::mchar m32_ptr(s32);
  print_mchar(m32_ptr, "const char32_t* \"狗\"");

  std::cout << std::endl
            << "## char16_t ctors" << std::endl
            << "-----------------" << std::endl;
  char16_t c16_ascii = u'A';
  u8::mchar m16_ascii(c16_ascii);
  print_mchar(m16_ascii, "char16_t 'A'");

  // lone surrogate -> URC
  char16_t c16_surrogate = 0xD800;
  u8::mchar m16_lone(c16_surrogate);
  print_mchar(m16_lone, "char16_t lone surrogate (0xD800)");

  // surrogate pair
  const char16_t s16_pair[] = {0xD83D, 0xDE00, 0}; // 😀
  u8::mchar m16_pair(s16_pair);
  print_mchar(m16_pair, "const char16_t* pair (😀)");

  // invalid pair (High + High) -> URC
  const char16_t s16_badpair[] = {0xD83D, 0xD83D, 0};
  u8::mchar m16_bad(s16_badpair);
  print_mchar(m16_bad, "const char16_t* bad pair");
}

void test_pipe_operator() {
  std::cout << std::endl << "--- pipe operator test ---" << std::endl;
  int pipe_count = 0;
  for (auto c : "Hello Pipe! 🚀" | u8::as_utf8) {
    if (pipe_count == 0)
      std::cout << "Pipe works! First char: " << c << "\n";
    pipe_count++;
  }
}

int main() {
  // constexpr build
  constexpr u8::mchar c_static = u8::mchar::from_codepoint(0x1F600); // 😀

  std::cout << "## Compile-time char: " << c_static
            << " (Codepoint = " << c_static.codepoint() << ")\n";
  std::string raw_text = "Hello 🌍! Chinese test: 狗";

  // zero-allocation
  u8::u8_view utf8_text(raw_text);
  std::cout << std::endl << "## Iterate through string:\n";
  int count = 0;
  for (u8::mchar ch : utf8_text) {
    std::cout << " [" << std::setw(2) << std::setfill('0') << count++ << "] "
              << ch << "  (Bytes: " << (int)ch.length()
              << ", Codepoint: " << ch.codepoint() << ")\n";
  }
  // look for char in string
  u8::mchar dog("狗");
  for (u8::mchar ch : utf8_text) {
    if (ch == dog) {
      std::cout << std::endl << "--> Dog found!" << std::endl;
    }
  }
  std::cout << std::endl << "## Stats" << std::endl;
  std::cout << "sizeof(mchar): " << sizeof(u8::mchar) << " bytes\n";
  std::cout << "sizeof(u8_view): " << sizeof(u8::u8_view) << " bytes\n";

  utf16_32_test();

  test_pipe_operator();

  return 0;
}