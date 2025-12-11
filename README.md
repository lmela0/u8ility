# u8ility

A lightweight, **header-only**, **zero-allocation** C++20 library for easy UTF-8 string iteration and manipulation.

![License](https://img.shields.io/badge/license-MIT-blue.svg)
![Standard](https://img.shields.io/badge/c%2B%2B-20%2F23-green.svg)
![Status](https://img.shields.io/badge/status-active-brightgreen.svg)

## 💡 The Problem
Standard `std::string` is encoding-agnostic and, even if this is  a strength point, iterating over it gives you bytes, not characters.
While C++20 introduced `char8_t` and `std::u8string`, the standard library still lacks ergonomic, lightweight tools to simply **iterate** or **inspect** UTF-8 codepoints without bringing in heavy dependencies (like ICU) or converting everything to `std::u32string` which is a waste of memory.

## ⚡ The Solution: u8ility

**u8ility** is a thin wrapper that provides a "View" over your existing strings. It treats UTF-8 characters as **value types** that live on the stack.

### Key Features
* **Zero Heap Allocation:** Unlike many wrappers that allocate a new object or string for every character split, `u8ility` uses a fixed-size buffer (5 bytes).
* **Header-Only:** Drop `u8ility.hpp` into your project and you're done.
* **Constexpr Ready:** Parse, validate, and manipulate UTF-8 literals at compile-time.
* **Type Safe:** Handles both `char` (legacy) and `char8_t` (C++20) string literals seamlessly.
* **STL Compatible:** Designed to work with range-based for loops and standard algorithms.


## 📦 Installation

### Option A: Single Header (Recommended)
Simply copy `include/u8ility.hpp` into your project's include directory.

### Option B: CMake FetchContent
```cmake
include(FetchContent)
FetchContent_Declare(
  u8ility
  GIT_REPOSITORY "https://github.com/lmela0/u8ility.git"
  GIT_TAG "v0.2.0"
)
FetchContent_MakeAvailable(u8ility)
target_link_libraries(your_target PRIVATE u8ility::u8ility)
```

## 🚀 Usage Examples

1. Simple Iteration

    Iteration over codepoints made natural.

    ```C++
    #include "u8ility.hpp"
    #include <iostream>

    int main() {
        // Works with std::string, const char*, or C++20 u8 string literals
        std::string text = "Hello 🌍! 狗"; 
        
        // Create a non-owning view
        u8::u8_view view(text);

        for (u8::mchar ch : view) {
            std::cout << ch << " (bytes: " << ch.length() << ")\n";
        }
        // Output:
        // H (bytes: 1)
        // ...
        // 🌍 (bytes: 4)
        // ...
        // 狗 (bytes: 3)
    }
    ```

2. Compile-Time Validation (Constexpr)

    Catch invalid UTF-8 or check lengths at compile time.

    ```C++
    constexpr u8::mchar ghost(u8"👻");

    static_assert(ghost.is_valid());
    static_assert(ghost.length() == 4);
    static_assert(ghost.codepoint() == 0x1F47B);
    ```

3. Finding specific characters

    **mchar** is:
    - *comparable*
    - *lightweight*

    ```C++
    u8::u8_view text("Price: 100€");
    u8::mchar target("€");

    for (auto ch : text) {
        if (ch == target) {
            std::cout << "Found Euro symbol! Codepoint: "  << ch.codepoint() << "\n";
        }
    }
    ```

## 🧠 Design Philosophy & Performance
Many UTF-8 libraries for C++ suffer from one of two problems:

  - **Bloat**: They require linking against massive internationalization libraries.

  - **Inefficiency**: Naive wrappers often return std::string objects for individual characters during iteration. This triggers a heap allocation (or at least generic overhead) for every single character.


The **core class of u8ility**, `mchar`, is a POD-like structure holding a raw `char[5]` buffer that's `TriviallyCopyable`.

  - Size: `sizeof(mchar)` is typically 6 bytes (5 data + 1 padding).

  - Allocation: 0 bytes.

  - Cache Friendliness: Iterating via u8_view reads memory sequentially, maximizing CPU cache hits.

## 📝 Changes in v0.2.0
---

### 📍 UTF-16 & UTF-32

*u8ility* now supports **UTF-16** (`char16_t`) and **UTF-32** (`char32_t`) conversions, and has fixed the handling of invalid surrogate codepoints.


1. Robust **Surrogate Handling**\
The `from_codepoint` function now correctly identifies invalid Unicode codepoints (specifically surrogate halves 0xD800-0xDFFF and out-of-range values > 0x10FFFF).\
Instead of creating an invalid UTF-8 sequence, it now reliably returns the standard Unicode Replacement Character ( / U+FFFD).

2. **UTF-32** Support (`char32_t`)\
Added constructors for `char32_t` and `const char32_t*`.
    * **Single Char**\
      Converts a valid UTF-32 codepoint to UTF-8. Invalid codepoints result in URC.
    * **String**\
      Takes the first codepoint from a UTF-32 string.

3. **UTF-16** Support (`char16_t`)\
Added constructors for `char16_t` and `const char16_t*`.
    * **Single Char**\
      Since a single `char16_t` might be a surrogate half (which is invalid in isolation), this constructor converts valid BMP characters but returns URC for surrogates.
    * **String**\
      Correctly handles surrogate pairs. It reads two `char16_t` units if they form a valid surrogate pair (High + Low) and combines them into the correct UTF-8 sequence. Invalid pairs or lone surrogates result in URC.
  
#### ✔ UTF-16/UTF-32 Verification

Provided additional test function
```c++
void utf16_32_test()
```
to verify all scenarios:

  - **Valid Inputs**: ASCII, BMP, and Supplementary Planes (Emoji).
  - **Invalid Inputs**: Lone surrogates (0xD800), invalid surrogate pairs, and out-of-range values

#### 🟢 Results

 All tests passed ✅️ \
Invalid inputs consistently produced the Replacement Character (U+FFFD) -> �

#### 📝 Manual Implementation
Due to missing support for std::c16rtomb and std::c32rtomb on some platforms (i.e. macOS on which I'm writing this at the moment), I implemented the conversions manually. \
This ensures:

- **Portability**: No dependency on platform-specific C++ locale support.
- **Robustness**: Explicit control over surrogate handling.
- **Constexpr**: The implementation remains constexpr-friendly (mostly), adhering to u8ility's design goals.

#### Usage Examples

```C++
// UTF-32
u8::mchar c32(U'🌍'); // valid
// UTF-16
const char16_t* utf16_str = u"\U0001F600"; // Emoji pair
u8::mchar c16(utf16_str); // valid, handles pair
// Error Handling
u8::mchar bad = u8::mchar::from_codepoint(0xD800); // Now returns U+FFFD (�)
```



### 📍 Pipe operator | support
Create **u8_view** instances using the pipe operator, allowing a more modern and readable syntax.

#### 🕹️ Usage syntax
You can now creates views using the pipe syntax:
  ```C++
using u8::as_utf8;
// previously -> u8::u8_view v("text");
for (auto c : "Hello World" | as_utf8) {
    // do stuff
}
```
#### 📝 Note
This implementation is compatible with C++11 and newer, working around the need for C++23's range_adaptor_closure while providing the same user experience.

#### ✔ `as_utf8` verification

```C++
std::cout << std::endl << "## Pipe Operator Test" << std::endl;
  int pipe_count = 0;
  for (auto c : "Hello Pipe! 🚀" | u8::as_utf8) {
      if (pipe_count == 0) std::cout << "Pipe works! First char: " << c << "\n";
      pipe_count++;
  }
```


## 🤝 Contribution & Feedback
This library was born from the desire to have a "standard" way to handle UTF-8 in modern C++, retaining the benefits of std::string and with almost zero overhead.

This is something I actually developed during a C++11 project, and I've now refined and updated it, turning it into what I consider a useful tool for interacting with UTF-8 strings with little overhead.
This activity is definitely more entertaining than what happens in other languages ​​I'm used to working with.

Of course I am actively looking for feedback from the community regarding (a lot of things actually) but especially:

  - Edge case handling in malformed UTF-8 streams.

  - Suggestions for expanding the API (e.g., validations, sanitization) while keeping it zero-allocation.

**Pull requests and Issues are welcome!**

## 📄 License
Distributed under the MIT License. See LICENSE for more information.
