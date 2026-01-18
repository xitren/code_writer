#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace code_writer::plan {

enum class ActionKind : std::uint8_t {
  FocusVsCode,
  OpenFileQuickOpen,   // Ctrl+P -> type path -> Enter
  NewFile,             // Ctrl+N
  SaveAs,              // Ctrl+Shift+S -> type path -> Enter
  SelectAll,           // Ctrl+A
  DeleteSelection,     // Backspace
  PasteClipboard,      // Ctrl+V
  TypeText,            // literal typing
  Save,                // Ctrl+S
  CloseFile,           // Ctrl+W
  CommandPalette,      // Ctrl+Shift+P
  RunCommand           // type command in palette -> Enter
};

struct Action {
  ActionKind kind{};
  std::string text{};            // path / payload / command
  std::uint32_t delay_ms{120};   // post-action delay to look human
};

struct Plan {
  std::string repo_path{};
  std::string from_commit{};
  std::string to_commit{};
  std::vector<Action> actions{};
};

std::string to_string(ActionKind k);
std::string to_pretty_text(const Plan& p);

}  // namespace code_writer::plan

