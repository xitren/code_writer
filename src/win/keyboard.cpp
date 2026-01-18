#include "code_writer/win/keyboard.hpp"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <chrono>
#include <thread>

namespace code_writer::win {

static void send_vk_(std::uint16_t vk, bool down) {
  INPUT in{};
  in.type = INPUT_KEYBOARD;
  in.ki.wVk = static_cast<WORD>(vk);
  in.ki.dwFlags = down ? 0u : KEYEVENTF_KEYUP;
  (void)::SendInput(1, &in, sizeof(INPUT));
}

void Keyboard::press(std::uint16_t vk) { send_vk_(vk, true); }
void Keyboard::release(std::uint16_t vk) { send_vk_(vk, false); }

void Keyboard::tap(std::uint16_t vk) {
  press(vk);
  sleep_ms(8);
  release(vk);
}

void Keyboard::chord(const std::vector<std::uint16_t>& modifiers_vk, std::uint16_t key_vk) {
  for (auto vk : modifiers_vk) press(vk);
  sleep_ms(5);
  tap(key_vk);
  sleep_ms(5);
  for (auto it = modifiers_vk.rbegin(); it != modifiers_vk.rend(); ++it) release(*it);
}

void Keyboard::type_text_utf16(const std::wstring& text) {
  // Unicode "typing" independent of keyboard layout.
  for (wchar_t ch : text) {
    INPUT in[2]{};
    in[0].type = INPUT_KEYBOARD;
    in[0].ki.dwFlags = KEYEVENTF_UNICODE;
    in[0].ki.wScan = static_cast<WORD>(ch);

    in[1] = in[0];
    in[1].ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;

    (void)::SendInput(2, in, sizeof(INPUT));
    sleep_ms(1);
  }
}

void Keyboard::sleep_ms(std::uint32_t ms) {
  std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

}  // namespace code_writer::win

