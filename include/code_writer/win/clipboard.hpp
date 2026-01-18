#pragma once

#include <string>

namespace code_writer::win {

// Sets Unicode text to Windows clipboard. Intended for fast "typing" via Ctrl+V.
bool set_clipboard_text_utf16(const std::wstring& text);

}  // namespace code_writer::win

