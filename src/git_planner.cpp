#include "code_writer/git_planner.hpp"

#include <array>
#include <cstdio>
#include <sstream>
#include <stdexcept>

namespace code_writer::git {

static std::string trim_crlf(std::string s) {
  while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
  return s;
}

static std::string run_capture(const std::string& cmd, const std::string& cwd) {
#if defined(_WIN32)
  const std::string full = "cd /d \"" + cwd + "\" && " + cmd + " 2>NUL";
  FILE* pipe = _popen(full.c_str(), "r");
#else
  (void)cwd;
  FILE* pipe = popen(cmd.c_str(), "r");
#endif
  if (!pipe) throw std::runtime_error("failed to run command: " + cmd);
  std::string out;
  std::array<char, 4096> buf{};
  while (true) {
    const auto n = std::fread(buf.data(), 1, buf.size(), pipe);
    if (n == 0) break;
    out.append(buf.data(), n);
  }
#if defined(_WIN32)
  _pclose(pipe);
#else
  pclose(pipe);
#endif
  return out;
}

GitPlanner::GitPlanner(bool prefer_code_cli) : prefer_code_cli_(prefer_code_cli) {}

std::vector<std::string> GitPlanner::rev_list_between_(const DiffRequest& req) {
  // List commits in chronological order (oldest -> newest), excluding from, including to:
  //   git rev-list --reverse <from>..<to>
  const std::string cmd = "git rev-list --reverse " + req.from_commit + ".." + req.to_commit;
  const auto out = run_capture(cmd, req.repo_path);
  std::vector<std::string> commits;
  std::istringstream iss(out);
  std::string line;
  while (std::getline(iss, line)) {
    line = trim_crlf(line);
    if (!line.empty()) commits.push_back(line);
  }
  return commits;
}

std::vector<FileChange> GitPlanner::compute_name_status_(const DiffRequest& req) {
  // Example lines:
  //   A\tpath
  //   M\tpath
  //   D\tpath
  //   R100\told\tnew
  const std::string cmd =
      "git diff --name-status --find-renames " + req.from_commit + " " + req.to_commit;
  const auto out = run_capture(cmd, req.repo_path);

  std::vector<FileChange> res;
  std::istringstream iss(out);
  std::string line;
  while (std::getline(iss, line)) {
    line = trim_crlf(line);
    if (line.empty()) continue;

    // Split by tab
    std::vector<std::string> parts;
    std::string cur;
    for (char c : line) {
      if (c == '\t') {
        parts.push_back(cur);
        cur.clear();
      } else {
        cur.push_back(c);
      }
    }
    parts.push_back(cur);
    if (parts.empty()) continue;

    const auto& status = parts[0];
    if (status == "A" && parts.size() >= 2) {
      res.push_back(FileChange{FileChange::Kind::Added, {}, parts[1]});
    } else if (status == "M" && parts.size() >= 2) {
      res.push_back(FileChange{FileChange::Kind::Modified, {}, parts[1]});
    } else if (status == "D" && parts.size() >= 2) {
      res.push_back(FileChange{FileChange::Kind::Deleted, parts[1], {}});
    } else if (!status.empty() && status[0] == 'R' && parts.size() >= 3) {
      res.push_back(FileChange{FileChange::Kind::Renamed, parts[1], parts[2]});
    } else {
      // Unknown status; ignore for MVP.
    }
  }

  return res;
}

std::string GitPlanner::git_show_file_(const DiffRequest& req, const std::string& path_at_to) {
  // Use -- to separate path; quote path for safety.
  const std::string cmd = "git show " + req.to_commit + ":\"" + path_at_to + "\"";
  return run_capture(cmd, req.repo_path);
}

plan::Plan GitPlanner::build_plan_stepwise_(const DiffRequest& req) {
  plan::Plan p;
  p.repo_path = req.repo_path;
  p.from_commit = req.from_commit;
  p.to_commit = req.to_commit;

  p.actions.push_back(plan::Action{plan::ActionKind::FocusVsCode, {}, 600});

  const auto commits = rev_list_between_(req);
  std::string prev = req.from_commit;

  for (const auto& cur : commits) {
    // Add a small visible beat between commits (especially nice for screen recording).
    p.actions.push_back(plan::Action{plan::ActionKind::CommandPalette, {}, 160});
    p.actions.push_back(plan::Action{plan::ActionKind::RunCommand, "View: Toggle Terminal", 200});
    p.actions.push_back(plan::Action{plan::ActionKind::TypeText, "git show -s --oneline " + cur, 40});
    p.actions.push_back(plan::Action{plan::ActionKind::TypeText, "\n", 420});
    p.actions.push_back(plan::Action{plan::ActionKind::TypeText, "git diff --stat " + prev + " " + cur, 40});
    p.actions.push_back(plan::Action{plan::ActionKind::TypeText, "\n", 520});
    p.actions.push_back(plan::Action{plan::ActionKind::CommandPalette, {}, 160});
    p.actions.push_back(plan::Action{plan::ActionKind::RunCommand, "View: Toggle Terminal", 200});

    // Apply only this commit's delta.
    DiffRequest step{req.repo_path, prev, cur, false};
    const auto changes = compute_name_status_(step);
    for (const auto& ch : changes) {
      switch (ch.kind) {
        case FileChange::Kind::Added: {
          const auto content = git_show_file_(DiffRequest{req.repo_path, prev, cur, false}, ch.path_b);
          p.actions.push_back(plan::Action{plan::ActionKind::NewFile, {}, 200});
          p.actions.push_back(plan::Action{plan::ActionKind::SaveAs, ch.path_b, 250});
          p.actions.push_back(plan::Action{plan::ActionKind::PasteClipboard, content, 180});
          p.actions.push_back(plan::Action{plan::ActionKind::Save, {}, 160});
          break;
        }
        case FileChange::Kind::Modified: {
          const auto content = git_show_file_(DiffRequest{req.repo_path, prev, cur, false}, ch.path_b);
          p.actions.push_back(plan::Action{plan::ActionKind::OpenFileQuickOpen, ch.path_b, 220});
          p.actions.push_back(plan::Action{plan::ActionKind::SelectAll, {}, 80});
          p.actions.push_back(plan::Action{plan::ActionKind::DeleteSelection, {}, 80});
          p.actions.push_back(plan::Action{plan::ActionKind::PasteClipboard, content, 180});
          p.actions.push_back(plan::Action{plan::ActionKind::Save, {}, 160});
          break;
        }
        case FileChange::Kind::Renamed: {
          const auto content = git_show_file_(DiffRequest{req.repo_path, prev, cur, false}, ch.path_b);
          p.actions.push_back(plan::Action{plan::ActionKind::NewFile, {}, 200});
          p.actions.push_back(plan::Action{plan::ActionKind::SaveAs, ch.path_b, 250});
          p.actions.push_back(plan::Action{plan::ActionKind::PasteClipboard, content, 180});
          p.actions.push_back(plan::Action{plan::ActionKind::Save, {}, 160});
          break;
        }
        case FileChange::Kind::Deleted: {
          p.actions.push_back(plan::Action{plan::ActionKind::CommandPalette, {}, 200});
          p.actions.push_back(plan::Action{plan::ActionKind::RunCommand, "File: Delete File", 220});
          break;
        }
      }
    }

    prev = cur;
  }

  return p;
}

plan::Plan GitPlanner::build_plan(const DiffRequest& req) {
  if (req.stepwise) return build_plan_stepwise_(req);

  plan::Plan p;
  p.repo_path = req.repo_path;
  p.from_commit = req.from_commit;
  p.to_commit = req.to_commit;

  // Minimal "focus" step (keyboard-only focusing is best-effort in executor).
  p.actions.push_back(plan::Action{plan::ActionKind::FocusVsCode, {}, 600});

  const auto changes = compute_name_status_(req);
  for (const auto& ch : changes) {
    switch (ch.kind) {
      case FileChange::Kind::Added: {
        const auto content = git_show_file_(req, ch.path_b);
        // Create new file and Save As to path, paste content, save.
        p.actions.push_back(plan::Action{plan::ActionKind::NewFile, {}, 200});
        p.actions.push_back(plan::Action{plan::ActionKind::SaveAs, ch.path_b, 250});
        p.actions.push_back(plan::Action{plan::ActionKind::PasteClipboard, content, 180});
        p.actions.push_back(plan::Action{plan::ActionKind::Save, {}, 160});
        break;
      }
      case FileChange::Kind::Modified: {
        const auto content = git_show_file_(req, ch.path_b);
        // Open file, replace all, paste, save.
        p.actions.push_back(plan::Action{plan::ActionKind::OpenFileQuickOpen, ch.path_b, 220});
        p.actions.push_back(plan::Action{plan::ActionKind::SelectAll, {}, 80});
        p.actions.push_back(plan::Action{plan::ActionKind::DeleteSelection, {}, 80});
        p.actions.push_back(plan::Action{plan::ActionKind::PasteClipboard, content, 180});
        p.actions.push_back(plan::Action{plan::ActionKind::Save, {}, 160});
        break;
      }
      case FileChange::Kind::Renamed: {
        // MVP: treat as create new (new name) and leave old intact.
        const auto content = git_show_file_(req, ch.path_b);
        p.actions.push_back(
            plan::Action{plan::ActionKind::NewFile, {}, 200});
        p.actions.push_back(plan::Action{plan::ActionKind::SaveAs, ch.path_b, 250});
        p.actions.push_back(plan::Action{plan::ActionKind::PasteClipboard, content, 180});
        p.actions.push_back(plan::Action{plan::ActionKind::Save, {}, 160});
        break;
      }
      case FileChange::Kind::Deleted: {
        // Keep in plan as a comment-like action: open palette and run delete command manually.
        // This is intentionally conservative, because VS Code delete confirmations vary.
        p.actions.push_back(plan::Action{
            plan::ActionKind::CommandPalette, {}, 200});
        p.actions.push_back(
            plan::Action{plan::ActionKind::RunCommand, "File: Delete File", 220});
        // We don't target which file here for MVP.
        (void)ch;
        break;
      }
    }
  }

  return p;
}

}  // namespace code_writer::git

