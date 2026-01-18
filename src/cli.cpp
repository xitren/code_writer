#include "code_writer/cli.hpp"

#include <cstdlib>
#include <string_view>

namespace code_writer::cli {

static bool is_flag(std::string_view s, std::string_view f1, std::string_view f2 = {}) {
  return s == f1 || (!f2.empty() && s == f2);
}

std::string usage(std::string_view exe) {
  std::string u;
  u += "Usage:\n";
  u += "  ";
  u += exe;
  u += " --repo <path> --from <commit> --to <commit> [--dry-run] [--no-plan]\n";
  u += "\n";
  u += "Options:\n";
  u += "  --repo <path>                 Path to git working tree\n";
  u += "  --from <commit>               Base commit (e.g. HEAD~1)\n";
  u += "  --to <commit>                 Target commit (e.g. HEAD)\n";
  u += "  --stepwise                     Apply changes commit-by-commit between from..to\n";
  u += "  --dry-run                      Do not send keyboard input\n";
  u += "  --no-plan                      Do not print plan\n";
  u += "  --style <fast|realistic|cinematic> Execution style (default: realistic)\n";
  u += "  --assume-foreground            Assume VS Code window is focused (default)\n";
  u += "  --focus-best-effort            Try to focus VS Code using keyboard (Alt+Tab)\n";
  u += "  --delay-ms <n>                 Default delay between actions (ms)\n";
  u += "  --jitter-ms <n>                Adds +/- jitter to delays in realistic mode\n";
  u += "  --paste-chunk-lines <n>         Split big pastes into N-lines chunks (realistic)\n";
  u += "  --seed <n>                      Random seed (0 => auto)\n";
  return u;
}

std::optional<Args> parse_args(int argc, char** argv) {
  Args a;
  const std::string_view exe = (argc > 0 && argv && argv[0]) ? argv[0] : "code_writer";

  for (int i = 1; i < argc; ++i) {
    const std::string_view cur = argv[i] ? argv[i] : "";
    if (is_flag(cur, "-h", "--help")) {
      return std::nullopt;
    }
    if (cur == "--repo" && i + 1 < argc) {
      a.repo = argv[++i];
      continue;
    }
    if (cur == "--from" && i + 1 < argc) {
      a.from = argv[++i];
      continue;
    }
    if (cur == "--to" && i + 1 < argc) {
      a.to = argv[++i];
      continue;
    }
    if (cur == "--stepwise") {
      a.stepwise = true;
      continue;
    }
    if (cur == "--dry-run") {
      a.dry_run = true;
      continue;
    }
    if (cur == "--no-plan") {
      a.print_plan = false;
      continue;
    }
    if (cur == "--assume-foreground") {
      a.assume_vscode_foreground = true;
      continue;
    }
    if (cur == "--focus-best-effort") {
      a.assume_vscode_foreground = false;
      continue;
    }
    if (cur == "--delay-ms" && i + 1 < argc) {
      a.default_delay_ms = static_cast<unsigned>(std::strtoul(argv[++i], nullptr, 10));
      continue;
    }
    if (cur == "--jitter-ms" && i + 1 < argc) {
      a.delay_jitter_ms = static_cast<unsigned>(std::strtoul(argv[++i], nullptr, 10));
      continue;
    }
    if (cur == "--paste-chunk-lines" && i + 1 < argc) {
      a.paste_chunk_lines = static_cast<unsigned>(std::strtoul(argv[++i], nullptr, 10));
      continue;
    }
    if (cur == "--seed" && i + 1 < argc) {
      a.seed = static_cast<unsigned>(std::strtoul(argv[++i], nullptr, 10));
      continue;
    }
    if (cur == "--style" && i + 1 < argc) {
      a.style = argv[++i];
      continue;
    }

    // Unknown arg -> treat as usage request
    return std::nullopt;
  }

  if (a.repo.empty() || a.from.empty() || a.to.empty()) return std::nullopt;
  return a;
}

}  // namespace code_writer::cli

