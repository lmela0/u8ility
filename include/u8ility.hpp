/**
 * @file u8ility.hpp
 * @brief A header-only, zero-allocation C++20 library for UTF-8 handling
 * @author lmela0
 * @version 0.2.0
 * @date 2021
 *
 * This library provides lightweight wrappers to iterate and manipulate UTF-8
 * characters without heap allocations, using C++20's constexpr features
 */

#ifndef U8ILITY_HPP
#define U8ILITY_HPP

#include <cstdint>
#include <cstring>
#include <iostream>
#include <iterator>

#include <string>
#include <string_view>

/**
 * @namespace u8
 * @brief Main namespace for the u8ility library
 */
namespace u8 {

// Forward declaration
class mchar;

/**
 * @namespace u8::detail
 * @brief Internal implementation details not intended for direct use but
 * documented because they are accessible elsewhere
 */
namespace detail {
constexpr char REPLACEMENT_CHARACTER[] = "\xEF\xBF\xBD"; // U+FFFD in UTF-8

/**
 * @brief Determines the length of a UTF-8 sequence based on the leading byte
 * @param c The first byte of the sequence
 * @return The length of the sequence (1-4), or 0 if invalid
 */
constexpr uint8_t sequence_length(uint8_t c) {
  if ((c & 0x80) == 0x00)
    return 1; // ASCII
  if ((c & 0xE0) == 0xC0)
    return 2;
  if ((c & 0xF0) == 0xE0)
    return 3;
  if ((c & 0xF8) == 0xF0)
    return 4;
  return 0; // Invalid
}

/**
 * @brief Constexpr replacement to copy bytes
 */
constexpr void copy_bytes(char *dest, const char *src, size_t count) {
  for (size_t i = 0; i < count; ++i)
    dest[i] = src[i];
}

/**
 * @brief Constexpr replacement to compare byte sequences
 */
constexpr bool compare_bytes(const char *a, const char *b, size_t count) {
  for (size_t i = 0; i < count; ++i)
    if (a[i] != b[i])
      return false;
  return true;
}
} // namespace detail

/**
 * @class mchar
 * @brief A lightweight, buffer-based wrapper for a single UTF-8 character
 *
 * This class stores a UTF-8 character in a fixed-size buffer (5 bytes)
 * It doesn't require heap allocation, it's TriviallyCopyable and supports
 * constexpr
 */
class mchar {
  /** @brief Internal buffer for the UTF-8 bytes + null terminator */
  char m_data[5] = {0};
  /** @brief Actual length of the UTF-8 sequence (1-4) */
  uint8_t m_len = 0;

public:
  /** @brief Access the internal buffer */
  char data(int idx) const {
    if (idx < 0 || idx >= m_len)
      return '\0';
    return m_data[idx];
  }

  /** @brief Default Ctor creates an empty/invalid char */
  constexpr mchar() = default;

  /**
   * @brief Builds an mchar from a single ASCII character
   * @param c The ASCII character
   */
  constexpr mchar(char c) {
    m_data[0] = c;
    m_len = 1;
  }

  /**
   * @brief Builds an mchar from a C-string (const char*)
   * @details Parses only the FIRST UTF-8 character found in the string
   * @param ptr Pointer to the start of a UTF-8 string
   */
  constexpr mchar(const char *ptr) {
    if (!ptr)
      return;
    m_len = detail::sequence_length(static_cast<uint8_t>(ptr[0]));
    if (m_len > 0) {
      detail::copy_bytes(m_data, ptr, m_len);
      m_data[m_len] = 0;
    }
  }

  /**
   * @brief Builds an mchar from a std::string_view
   * @param sv The string view containing the character
   */
  constexpr mchar(std::string_view sv) {
    if (sv.empty())
      return;
    m_len = detail::sequence_length(static_cast<uint8_t>(sv[0]));
    if (m_len > 0 && sv.length() >= m_len) {
      detail::copy_bytes(m_data, sv.data(), m_len);
      m_data[m_len] = 0;
    } else {
      m_len = 0;
    }
  }

#if defined(__cpp_char8_t)
  /**
   * @brief C++20 Ctor for char8_t literal (i.e -> u8'a')
   */
  constexpr mchar(char8_t c) : mchar(static_cast<char>(c)) {}

  /**
   * @brief C++20 Ctor for char8_t string literal (e.g., u8"😊")
   */
  constexpr mchar(const char8_t *ptr) {
    if (!ptr)
      return;
    m_len = detail::sequence_length(static_cast<uint8_t>(ptr[0]));
    if (m_len > 0) {
      for (size_t i = 0; i < m_len; ++i)
        m_data[i] = static_cast<char>(ptr[i]);
      m_data[m_len] = 0;
    }
  }

  /**
   * @brief C++20 Ctor for std::u8string_view
   */
  constexpr mchar(std::u8string_view sv) {
    if (sv.empty())
      return;
    m_len = detail::sequence_length(static_cast<uint8_t>(sv[0]));
    if (m_len > 0 && sv.length() >= m_len) {
      for (size_t i = 0; i < m_len; ++i)
        m_data[i] = static_cast<char>(sv[i]);
      m_data[m_len] = 0;
    } else {
      m_len = 0;
    }
  }
#endif

  /**
   * @brief Ctor for char32_t (UTF-32)
   */
  constexpr mchar(char32_t c) {
    *this = from_codepoint(static_cast<uint32_t>(c));
  }

  /**
   * @brief Ctor for UTF-32 string - takes first codepoint
   */
  constexpr mchar(const char32_t *ptr) {
    if (ptr) {
      *this = from_codepoint(static_cast<uint32_t>(*ptr));
    }
  }

  /**
   * @brief Ctor for char16_t (UTF-16)
   * @note A single char16_t cannot represent a surrogate pair.
   * If 'c' is a surrogate, it will be treated as invalid (URC).
   */
  constexpr mchar(char16_t c) {
    *this = from_codepoint(static_cast<uint32_t>(c));
  }

  /**
   * @brief Ctor for UTF-16 string - handles surrogate pairs
   */
  constexpr mchar(const char16_t *ptr) {
    if (!ptr)
      return;
    uint32_t cp = static_cast<uint16_t>(ptr[0]);

    if (cp >= 0xD800 && cp <= 0xDBFF) {
      // high surrogate
      uint32_t low = static_cast<uint16_t>(ptr[1]);
      // check for low surrogate
      if (low >= 0xDC00 && low <= 0xDFFF) {
        // cp is high surrogate
        // low is low surrogate
        // build offset following standard composing value in cp
        cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
      }
    }
    // any value of cp is already handled by from_codepoint
    *this = from_codepoint(cp);
  }

  /**
   * @brief Encodes a Unicode codepoint into a UTF-8 mchar
   * @param cp The Unicode codepoint (e.g., 0x1F600)
   * @return An mchar containing the UTF-8 representation
   */
  static constexpr mchar from_codepoint(uint32_t cp) {
    mchar c;
    if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
      // invalid codepoint: return URC (U+FFFD)
      detail::copy_bytes(c.m_data, detail::REPLACEMENT_CHARACTER, 3);
      c.m_len = 3;
      c.m_data[3] = 0;
      return c;
    }

    if (cp < 0x80) {
      c.m_len = 1;
      c.m_data[0] = static_cast<char>(cp);
    } else if (cp < 0x800) {
      c.m_len = 2;
      c.m_data[0] = static_cast<char>(0xC0 | (cp >> 6));
      c.m_data[1] = static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
      c.m_len = 3;
      c.m_data[0] = static_cast<char>(0xE0 | (cp >> 12));
      c.m_data[1] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
      c.m_data[2] = static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x110000) {
      c.m_len = 4;
      c.m_data[0] = static_cast<char>(0xF0 | (cp >> 18));
      c.m_data[1] = static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
      c.m_data[2] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
      c.m_data[3] = static_cast<char>(0x80 | (cp & 0x3F));
    }
    return c;
  }

  /**
   * @brief Returns a C-string pointer to the internal buffer
   * @return const char* (null-terminated)
   */
  constexpr const char *c_str() const { return m_data; }

  /**
   * @brief Returns a std::string_view of the character
   */
  constexpr std::string_view view() const {
    return std::string_view(m_data, m_len);
  }

  /**
   * @brief Returns the length of the UTF-8 sequence in bytes
   */
  constexpr size_t length() const { return m_len; }

  /**
   * @brief Checks if the character contains a valid sequence
   */
  constexpr bool is_valid() const { return m_len > 0; }

  /**
   * @brief Decodes the UTF-8 sequence back to a Unicode codepoint
   * @return uint32_t Unicode codepoint or 0 if invalid
   */
  constexpr uint32_t codepoint() const {
    if (m_len == 1)
      return static_cast<uint8_t>(m_data[0]);
    if (m_len == 2)
      return ((static_cast<uint8_t>(m_data[0]) & 0x1F) << 6) |
             (static_cast<uint8_t>(m_data[1]) & 0x3F);
    if (m_len == 3)
      return ((static_cast<uint8_t>(m_data[0]) & 0x0F) << 12) |
             ((static_cast<uint8_t>(m_data[1]) & 0x3F) << 6) |
             (static_cast<uint8_t>(m_data[2]) & 0x3F);
    if (m_len == 4)
      return ((static_cast<uint8_t>(m_data[0]) & 0x07) << 18) |
             ((static_cast<uint8_t>(m_data[1]) & 0x3F) << 12) |
             ((static_cast<uint8_t>(m_data[2]) & 0x3F) << 6) |
             (static_cast<uint8_t>(m_data[3]) & 0x3F);
    return 0;
  }

  /**
   * @brief Equality operator
   */
  constexpr bool operator==(const mchar &other) const {
    return m_len == other.m_len &&
           detail::compare_bytes(m_data, other.m_data, m_len);
  }

  /**
   * @brief Stream insertion operator
   */
  friend std::ostream &operator<<(std::ostream &os, const mchar &mc) {
    return os << mc.view();
  }
};

/**
 * @class u8_view
 * @brief A non-owning view over a UTF-8 string that enables iteration by
 * codepoint Thin wrapper around std::string_view.
 * @note Ensure the original string outlives this view
 */
class u8_view {
  std::string_view m_str;

public:
  /** @brief Builds a view from a std::string_view */
  constexpr u8_view(std::string_view s) : m_str(s) {}
  /** @brief Builds a view from a std::string */
  u8_view(const std::string &s) : m_str(s) {}
  /** @brief Builds a view from a C-string */
  constexpr u8_view(const char *s) : m_str(s) {}

  /**
   * @class iterator
   * @brief Forward iterator for u8_view
   *
   * Decodes UTF-8 characters on the fly during dereferencing using mchar
   */
  class iterator {
    const char *m_ptr;

  public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = mchar;
    using difference_type = std::ptrdiff_t;
    using pointer = void;
    using reference = mchar;

    constexpr iterator(const char *ptr) : m_ptr(ptr) {}
    /** @brief Dereferences the iterator to get an mchar value object */
    constexpr mchar operator*() const { return mchar(m_ptr); }

    /** @brief Pre-increment operator. Advances to next UTF-8 char */
    constexpr iterator &operator++() {
      uint8_t len = detail::sequence_length(static_cast<uint8_t>(*m_ptr));
      // Skip invalid byte to avoid infinite loop
      if (len == 0)
        len = 1;
      m_ptr += len;
      return *this;
    }

    /** @brief Post-increment operator */
    constexpr iterator operator++(int) {
      iterator temp = *this;
      ++(*this);
      return temp;
    }
    /** @brief Equality operator */
    constexpr bool operator==(const iterator &other) const {
      return m_ptr == other.m_ptr;
    }
    /** @brief Inequality operator */
    constexpr bool operator!=(const iterator &other) const {
      return m_ptr != other.m_ptr;
    }
  };

  /** @brief Returns an iterator to the beginning of the string */
  constexpr iterator begin() const { return iterator(m_str.data()); }
  /** @brief Returns an iterator to the end of the string */
  constexpr iterator end() const {
    return iterator(m_str.data() + m_str.size());
  }

  /** @brief Returns true if the view is empty */
  constexpr bool empty() const { return m_str.empty(); }
  /** @brief Returns the size in bytes */
  constexpr size_t size_bytes() const { return m_str.size(); }
};

namespace adaptors {
struct as_utf8_t {};
/**
 * @brief Piped adaptor object to convert strings to u8_view
 * Usage: "string" | u8::as_utf8
 */
static constexpr as_utf8_t as_utf8;

/**
 * @brief Pipe operator for as_utf8
 */
template <typename T> constexpr u8_view operator|(T &&lhs, as_utf8_t) {
  return u8_view(std::forward<T>(lhs));
}
} // namespace adaptors

// Expose as_utf8 to u8 namespace
using adaptors::as_utf8;

} // namespace u8

#endif // U8ILITY_HPP