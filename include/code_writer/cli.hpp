#pragma once

#include <optional>
#include <string>

namespace code_writer::cli {

struct Args {
  std::string repo{};
  std::string from{};
  std::string to{};
  bool stepwise{false};
  bool dry_run{false};
  bool print_plan{true};
  bool assume_vscode_foreground{true};
  unsigned default_delay_ms{140};
  unsigned delay_jitter_ms{60};
  unsigned paste_chunk_lines{32};
  unsigned seed{0};
  std::string style{"realistic"};  // fast|realistic
};

std::optional<Args> parse_args(int argc, char** argv);
std::string usage(std::string_view exe);

}  // namespace code_writer::cli

