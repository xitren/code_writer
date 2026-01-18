#include "code_writer/win/clipboard.hpp"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

namespace code_writer::win {

bool set_clipboard_text_utf16(const std::wstring& text) {
  if (!::OpenClipboard(nullptr)) return false;
  struct CloseGuard {
    ~CloseGuard() { ::CloseClipboard(); }
  } guard{};

  if (!::EmptyClipboard()) return false;

  const auto bytes = static_cast<SIZE_T>((text.size() + 1) * sizeof(wchar_t));
  HGLOBAL hmem = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
  if (!hmem) return false;

  void* ptr = ::GlobalLock(hmem);
  if (!ptr) {
    ::GlobalFree(hmem);
    return false;
  }

  ::CopyMemory(ptr, text.c_str(), bytes);
  ::GlobalUnlock(hmem);

  if (!::SetClipboardData(CF_UNICODETEXT, hmem)) {
    ::GlobalFree(hmem);
    return false;
  }

  // Clipboard owns hmem after SetClipboardData success.
  return true;
}

}  // namespace code_writer::win

