#pragma once

#include "code_writer/plan.hpp"

#include <cstdint>
#include <string>

namespace code_writer::vscode {

enum class Style : std::uint8_t { Fast, Realistic, Cinematic };

struct ExecOptions {
  bool dry_run{false};
  std::uint32_t default_delay_ms{140};
  std::uint32_t delay_jitter_ms{60};      // adds +/- jitter to delays in Realistic mode
  std::uint32_t slow_typing_delay_ms{6};  // per-char base delay for "human typing"
  std::uint32_t slow_typing_jitter_ms{4};
  std::uint32_t paste_chunk_lines{32};    // split big pastes to look like gradual writing
  std::uint32_t paste_chunk_pause_ms{90};
  std::uint32_t paste_chunk_pause_jitter_ms{120};
  std::uint32_t save_every_chunks{6};     // 0 disables mid-save
  double typo_probability{0.02};          // realistic typing mistakes (only for small text)
  std::uint32_t seed{0};                  // 0 => auto-seed
  Style style{Style::Realistic};
  bool assume_vscode_foreground{true};    // if false, we try minimal keyboard focusing (best-effort)
};

class VsCodeExecutor {
 public:
  explicit VsCodeExecutor(ExecOptions opt);
  bool execute(const plan::Plan& p);

 private:
  ExecOptions opt_;
};

}  // namespace code_writer::vscode

