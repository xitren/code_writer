#include "code_writer/vscode_executor.hpp"

#include "code_writer/win/clipboard.hpp"
#include "code_writer/win/keyboard.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <random>
#include <string_view>
#include <vector>

#if defined(_WIN32)
#  define WIN32_LEAN_AND_MEAN
#  include <Windows.h>
#endif

namespace code_writer::vscode {

static std::wstring to_wstring_utf16(const std::string& s) {
#if defined(_WIN32)
  if (s.empty()) return {};
  const int needed = ::MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
  if (needed <= 0) return {};
  // needed includes the null terminator.
  std::wstring w(static_cast<std::size_t>(needed), L'\0');
  ::MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), needed);
  if (!w.empty() && w.back() == L'\0') w.pop_back();
  return w;
#else
  return std::wstring(s.begin(), s.end());
#endif
}

VsCodeExecutor::VsCodeExecutor(ExecOptions opt) : opt_(opt) {}

static void maybe_sleep(std::uint32_t ms, bool dry_run) {
  if (dry_run) return;
  code_writer::win::Keyboard::sleep_ms(ms);
}

static std::uint32_t auto_seed_() {
  const auto now = std::chrono::high_resolution_clock::now().time_since_epoch();
  return static_cast<std::uint32_t>(now.count());
}

static std::uint32_t jittered_delay_(std::uint32_t base_ms,
                                    std::uint32_t jitter_ms,
                                    std::mt19937& rng) {
  if (jitter_ms == 0) return base_ms;
  std::uniform_int_distribution<int> d(-static_cast<int>(jitter_ms), static_cast<int>(jitter_ms));
  const int v = static_cast<int>(base_ms) + d(rng);
  return static_cast<std::uint32_t>(std::max(0, v));
}

static bool chance_(double p, std::mt19937& rng) {
  if (p <= 0.0) return false;
  if (p >= 1.0) return true;
  std::uniform_real_distribution<double> d(0.0, 1.0);
  return d(rng) < p;
}

static void type_human_(code_writer::win::Keyboard& kb,
                        const std::wstring& text,
                        std::uint32_t per_char_ms,
                        std::uint32_t per_char_jitter_ms,
                        double typo_probability,
                        std::mt19937& rng) {
  // Simple "human" typing: per-char delay + rare typo+backspace for ASCII letters.
  for (wchar_t ch : text) {
    if (ch != L'\n' && chance_(typo_probability, rng) && ch < 128 && std::isalpha(static_cast<unsigned char>(ch))) {
      const wchar_t wrong = (ch == L'a' || ch == L'A') ? L's' : L'a';
      kb.type_text_utf16(std::wstring(1, wrong));
      maybe_sleep(jittered_delay_(per_char_ms, per_char_jitter_ms, rng), false);
      kb.tap(VK_BACK);
      maybe_sleep(jittered_delay_(per_char_ms, per_char_jitter_ms, rng), false);
    }

    kb.type_text_utf16(std::wstring(1, ch));
    std::uint32_t d = jittered_delay_(per_char_ms, per_char_jitter_ms, rng);
    if (ch == L'\n') d = std::max<std::uint32_t>(d, 10);
    maybe_sleep(d, false);
  }
}

static std::vector<std::string_view> split_lines_views_(std::string_view s) {
  std::vector<std::string_view> out;
  while (!s.empty()) {
    const auto pos = s.find('\n');
    if (pos == std::string_view::npos) {
      out.push_back(s);
      break;
    }
    out.push_back(s.substr(0, pos + 1));
    s.remove_prefix(pos + 1);
  }
  if (out.empty()) out.push_back({});
  return out;
}

static void paste_chunked_(code_writer::win::Keyboard& kb,
                           const std::string& text_utf8,
                           const ExecOptions& opt,
                           std::mt19937& rng) {
  if (opt.paste_chunk_lines == 0) {
    (void)code_writer::win::set_clipboard_text_utf16(to_wstring_utf16(text_utf8));
    maybe_sleep(30, false);
    kb.chord({VK_CONTROL}, 'V');
    return;
  }

  const auto lines = split_lines_views_(text_utf8);
  std::size_t idx = 0;
  std::uint32_t chunks_done = 0;
  while (idx < lines.size()) {
    std::string chunk;
    chunk.reserve(4096);
    const std::size_t end = std::min(lines.size(), idx + static_cast<std::size_t>(opt.paste_chunk_lines));
    for (std::size_t i = idx; i < end; ++i) chunk.append(lines[i]);
    idx = end;

    (void)code_writer::win::set_clipboard_text_utf16(to_wstring_utf16(chunk));
    maybe_sleep(20, false);
    kb.chord({VK_CONTROL}, 'V');
    ++chunks_done;

    // Occasional "thinking"/render pause for big files.
    const auto pause = jittered_delay_(opt.paste_chunk_pause_ms, opt.paste_chunk_pause_jitter_ms, rng);
    maybe_sleep(pause, false);

    if (opt.save_every_chunks != 0 && (chunks_done % opt.save_every_chunks) == 0) {
      kb.chord({VK_CONTROL}, 'S');
      maybe_sleep(jittered_delay_(180, 120, rng), false);
    }
  }
}

static void focus_vscode_keyboard_only_best_effort(bool dry_run) {
  // Pure keyboard "focus" is inherently best-effort. MVP: send Alt+Tab once.
  if (dry_run) return;
#if defined(_WIN32)
  code_writer::win::Keyboard kb;
  kb.chord({VK_MENU}, VK_TAB);
  code_writer::win::Keyboard::sleep_ms(250);
#endif
}

static void cinematic_prelude_(code_writer::win::Keyboard& kb,
                               const code_writer::plan::Plan& p,
                               const ExecOptions& opt,
                               std::mt19937& rng) {
  (void)opt;
  // Open integrated terminal and show minimal git context. Best-effort.
  kb.chord({VK_CONTROL}, VK_OEM_3);  // Ctrl+` (VK_OEM_3 is `~ key on US layout)
  maybe_sleep(jittered_delay_(260, 160, rng), false);

  // git status
  type_human_(kb, to_wstring_utf16("git status\n"), 6, 4, 0.0, rng);
  maybe_sleep(jittered_delay_(480, 260, rng), false);

  // git diff --stat from to
  std::string cmd = "git diff --stat " + p.from_commit + " " + p.to_commit + "\n";
  type_human_(kb, to_wstring_utf16(cmd), 6, 4, 0.0, rng);
  maybe_sleep(jittered_delay_(650, 380, rng), false);

  // Hide terminal (leave output in scrollback for "cinema").
  kb.chord({VK_CONTROL}, VK_OEM_3);
  maybe_sleep(jittered_delay_(220, 120, rng), false);
}

static void cinematic_reading_scroll_(code_writer::win::Keyboard& kb, std::mt19937& rng) {
  // "Reading" the file a bit: small scrolls and jumps.
  kb.chord({VK_CONTROL}, VK_HOME);
  maybe_sleep(jittered_delay_(180, 120, rng), false);
  kb.tap(VK_NEXT);  // PageDown
  maybe_sleep(jittered_delay_(260, 180, rng), false);
  kb.tap(VK_NEXT);
  maybe_sleep(jittered_delay_(260, 180, rng), false);
  kb.tap(VK_PRIOR);  // PageUp
  maybe_sleep(jittered_delay_(240, 160, rng), false);
  kb.chord({VK_CONTROL}, VK_HOME);
  maybe_sleep(jittered_delay_(160, 120, rng), false);
}

bool VsCodeExecutor::execute(const plan::Plan& p) {
  code_writer::win::Keyboard kb;
  std::mt19937 rng(opt_.seed == 0 ? auto_seed_() : opt_.seed);

  if (!opt_.dry_run && opt_.style == Style::Cinematic) {
    // Adds "movie" context; disable by using --style realistic/fast.
    cinematic_prelude_(kb, p, opt_, rng);
  }

  for (const auto& a : p.actions) {
    const auto base_delay = (a.delay_ms == 0) ? opt_.default_delay_ms : a.delay_ms;
    const auto delay = (opt_.style == Style::Realistic)
                           ? jittered_delay_(base_delay, opt_.delay_jitter_ms, rng)
                           : (opt_.style == Style::Cinematic)
                                 ? jittered_delay_(base_delay, std::max(opt_.delay_jitter_ms, 120u), rng)
                           : base_delay;

    if (opt_.dry_run) {
      // No std::cout here to keep library pure; CLI prints plan separately.
      maybe_sleep(delay, true);
      continue;
    }

    switch (a.kind) {
      case plan::ActionKind::FocusVsCode: {
        if (!opt_.assume_vscode_foreground) {
          focus_vscode_keyboard_only_best_effort(opt_.dry_run);
        }
        break;
      }
      case plan::ActionKind::OpenFileQuickOpen: {
        kb.chord({VK_CONTROL}, 'P');
        maybe_sleep(jittered_delay_(90, 40, rng), opt_.dry_run);
        const auto w = to_wstring_utf16(a.text);
        if (opt_.style == Style::Realistic) {
          type_human_(kb, w, opt_.slow_typing_delay_ms, opt_.slow_typing_jitter_ms, opt_.typo_probability, rng);
        } else if (opt_.style == Style::Cinematic) {
          type_human_(kb, w, std::max(opt_.slow_typing_delay_ms, 8u),
                      std::max(opt_.slow_typing_jitter_ms, 8u), opt_.typo_probability, rng);
        } else {
          kb.type_text_utf16(w);
        }
        maybe_sleep(jittered_delay_(70, 40, rng), opt_.dry_run);
        kb.tap(VK_RETURN);
        if (!opt_.dry_run && opt_.style == Style::Cinematic) {
          maybe_sleep(jittered_delay_(260, 180, rng), false);
          cinematic_reading_scroll_(kb, rng);
        }
        break;
      }
      case plan::ActionKind::NewFile: {
        kb.chord({VK_CONTROL}, 'N');
        break;
      }
      case plan::ActionKind::SaveAs: {
        kb.chord({VK_CONTROL, VK_SHIFT}, 'S');
        maybe_sleep(jittered_delay_(160, 80, rng), opt_.dry_run);
        const auto w = to_wstring_utf16(a.text);
        if (opt_.style == Style::Realistic) {
          type_human_(kb, w, opt_.slow_typing_delay_ms, opt_.slow_typing_jitter_ms, opt_.typo_probability, rng);
        } else if (opt_.style == Style::Cinematic) {
          type_human_(kb, w, std::max(opt_.slow_typing_delay_ms, 9u),
                      std::max(opt_.slow_typing_jitter_ms, 9u), opt_.typo_probability, rng);
        } else {
          kb.type_text_utf16(w);
        }
        maybe_sleep(jittered_delay_(70, 40, rng), opt_.dry_run);
        kb.tap(VK_RETURN);
        break;
      }
      case plan::ActionKind::SelectAll: {
        kb.chord({VK_CONTROL}, 'A');
        break;
      }
      case plan::ActionKind::DeleteSelection: {
        kb.tap(VK_BACK);
        break;
      }
      case plan::ActionKind::PasteClipboard: {
        if (opt_.style == Style::Cinematic) {
          // Small payloads look better typed; large ones pasted in chunks.
          const bool small = a.text.size() <= 600;
          if (small) {
            type_human_(kb, to_wstring_utf16(a.text),
                        std::max(opt_.slow_typing_delay_ms, 7u),
                        std::max(opt_.slow_typing_jitter_ms, 7u),
                        opt_.typo_probability, rng);
          } else {
            ExecOptions o = opt_;
            o.paste_chunk_lines = std::max<std::uint32_t>(12, std::min<std::uint32_t>(opt_.paste_chunk_lines, 24));
            o.paste_chunk_pause_ms = std::max<std::uint32_t>(120, opt_.paste_chunk_pause_ms);
            o.paste_chunk_pause_jitter_ms = std::max<std::uint32_t>(180, opt_.paste_chunk_pause_jitter_ms);
            o.save_every_chunks = (opt_.save_every_chunks == 0) ? 5 : opt_.save_every_chunks;
            paste_chunked_(kb, a.text, o, rng);
          }
        } else if (opt_.style == Style::Realistic && a.text.size() > 2000) {
          paste_chunked_(kb, a.text, opt_, rng);
        } else {
          (void)code_writer::win::set_clipboard_text_utf16(to_wstring_utf16(a.text));
          maybe_sleep(30, opt_.dry_run);
          kb.chord({VK_CONTROL}, 'V');
        }
        break;
      }
      case plan::ActionKind::TypeText: {
        const auto w = to_wstring_utf16(a.text);
        if (opt_.style == Style::Realistic) {
          type_human_(kb, w, opt_.slow_typing_delay_ms, opt_.slow_typing_jitter_ms, opt_.typo_probability, rng);
        } else {
          kb.type_text_utf16(w);
        }
        break;
      }
      case plan::ActionKind::Save: {
        kb.chord({VK_CONTROL}, 'S');
        if (!opt_.dry_run && opt_.style == Style::Cinematic && chance_(0.35, rng)) {
          // Sometimes format document (Shift+Alt+F) like a programmer would.
          maybe_sleep(jittered_delay_(220, 180, rng), false);
          kb.chord({VK_SHIFT, VK_MENU}, 'F');
          maybe_sleep(jittered_delay_(420, 300, rng), false);
          kb.chord({VK_CONTROL}, 'S');
        }
        break;
      }
      case plan::ActionKind::CloseFile: {
        kb.chord({VK_CONTROL}, 'W');
        break;
      }
      case plan::ActionKind::CommandPalette: {
        kb.chord({VK_CONTROL, VK_SHIFT}, 'P');
        break;
      }
      case plan::ActionKind::RunCommand: {
        const auto w = to_wstring_utf16(a.text);
        if (opt_.style == Style::Realistic) {
          type_human_(kb, w, opt_.slow_typing_delay_ms, opt_.slow_typing_jitter_ms, opt_.typo_probability, rng);
        } else {
          kb.type_text_utf16(w);
        }
        maybe_sleep(jittered_delay_(80, 60, rng), opt_.dry_run);
        kb.tap(VK_RETURN);
        break;
      }
    }

    maybe_sleep(delay, opt_.dry_run);
  }

  return true;
}

}  // namespace code_writer::vscode

