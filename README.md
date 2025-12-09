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

---

## 📦 Installation

### Option A: Single Header (Recommended)
Simply copy `include/u8ility.hpp` into your project's include directory.

### Option B: CMake FetchContent
```cmake
include(FetchContent)
FetchContent_Declare(
  u8ility
  GIT_REPOSITORY "https://github.com/lmela0/u8ility.git"
  GIT_TAG "v0.1.0"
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