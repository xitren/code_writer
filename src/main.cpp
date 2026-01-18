#include "code_writer/cli.hpp"
#include "code_writer/git_planner.hpp"
#include "code_writer/plan.hpp"
#include "code_writer/vscode_executor.hpp"

#include <iostream>

int main(int argc, char** argv) {
  const auto parsed = code_writer::cli::parse_args(argc, argv);
  if (!parsed.has_value()) {
    std::cerr << code_writer::cli::usage((argc > 0 && argv && argv[0]) ? argv[0] : "code_writer");
    return 2;
  }
  const auto& args = *parsed;

  code_writer::git::GitPlanner planner;
  const auto plan = planner.build_plan(
      code_writer::git::DiffRequest{args.repo, args.from, args.to, args.stepwise});

  if (args.print_plan) {
    std::cout << code_writer::plan::to_pretty_text(plan) << "\n";
  }

  code_writer::vscode::VsCodeExecutor exec(code_writer::vscode::ExecOptions{
      .dry_run = args.dry_run,
      .default_delay_ms = args.default_delay_ms,
      .delay_jitter_ms = args.delay_jitter_ms,
      .paste_chunk_lines = args.paste_chunk_lines,
      .seed = args.seed,
      .style = (args.style == "fast")        ? code_writer::vscode::Style::Fast
               : (args.style == "cinematic") ? code_writer::vscode::Style::Cinematic
                                             : code_writer::vscode::Style::Realistic,
      .assume_vscode_foreground = args.assume_vscode_foreground,
  });

  const bool ok = exec.execute(plan);
  return ok ? 0 : 1;
}

