#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace code_writer::win {

struct KeyStroke {
  // Virtual-key codes (VK_*) for standard keys; for letters use 'A'..'Z'
  std::uint16_t vk{};
  bool down{true};
};

class Keyboard {
 public:
  // Sends a chord like Ctrl+P (press modifiers down, press key, release key, release modifiers).
  void chord(const std::vector<std::uint16_t>& modifiers_vk, std::uint16_t key_vk);
  void press(std::uint16_t vk);
  void release(std::uint16_t vk);
  void tap(std::uint16_t vk);

  // Types text by sending Unicode characters (better for symbols/layouts).
  void type_text_utf16(const std::wstring& text);

  // Sleep helper.
  static void sleep_ms(std::uint32_t ms);
};

}  // namespace code_writer::win

