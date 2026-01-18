#include "code_writer/plan.hpp"

#include <sstream>

namespace code_writer::plan {

std::string to_string(ActionKind k) {
  switch (k) {
    case ActionKind::FocusVsCode:
      return "FocusVsCode";
    case ActionKind::OpenFileQuickOpen:
      return "OpenFileQuickOpen";
    case ActionKind::NewFile:
      return "NewFile";
    case ActionKind::SaveAs:
      return "SaveAs";
    case ActionKind::SelectAll:
      return "SelectAll";
    case ActionKind::DeleteSelection:
      return "DeleteSelection";
    case ActionKind::PasteClipboard:
      return "PasteClipboard";
    case ActionKind::TypeText:
      return "TypeText";
    case ActionKind::Save:
      return "Save";
    case ActionKind::CloseFile:
      return "CloseFile";
    case ActionKind::CommandPalette:
      return "CommandPalette";
    case ActionKind::RunCommand:
      return "RunCommand";
  }
  return "Unknown";
}

std::string to_pretty_text(const Plan& p) {
  std::ostringstream oss;
  oss << "repo: " << p.repo_path << "\n";
  oss << "from: " << p.from_commit << "\n";
  oss << "to:   " << p.to_commit << "\n";
  oss << "actions: " << p.actions.size() << "\n";
  for (std::size_t i = 0; i < p.actions.size(); ++i) {
    const auto& a = p.actions[i];
    oss << "  - [" << i << "] " << to_string(a.kind);
    if (!a.text.empty()) oss << " :: " << a.text;
    oss << " (delay_ms=" << a.delay_ms << ")\n";
  }
  return oss.str();
}

}  // namespace code_writer::plan

