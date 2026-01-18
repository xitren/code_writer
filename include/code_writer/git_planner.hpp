#pragma once

#include "code_writer/plan.hpp"

#include <string>
#include <vector>

namespace code_writer::git {

struct FileChange {
  enum class Kind { Added, Modified, Deleted, Renamed };
  Kind kind{};
  std::string path_a{};
  std::string path_b{};  // new path for rename
};

struct DiffRequest {
  std::string repo_path{};
  std::string from_commit{};
  std::string to_commit{};
  bool stepwise{false};  // if true: apply changes commit-by-commit between from..to
};

// MVP strategy:
// - For Added/Modified files, we "apply" changes by replacing the whole file content with the
//   file content at to_commit (via git show), then saving in VS Code via keyboard emulation.
// - Deleted files are not handled by default (still included in plan).
class GitPlanner {
 public:
  explicit GitPlanner(bool prefer_code_cli = true);
  plan::Plan build_plan(const DiffRequest& req);

 private:
  bool prefer_code_cli_{true};
  std::vector<FileChange> compute_name_status_(const DiffRequest& req);
  std::string git_show_file_(const DiffRequest& req, const std::string& path_at_to);
  std::vector<std::string> rev_list_between_(const DiffRequest& req);
  plan::Plan build_plan_stepwise_(const DiffRequest& req);
};

}  // namespace code_writer::git

