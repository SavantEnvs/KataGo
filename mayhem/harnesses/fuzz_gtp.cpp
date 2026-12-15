// GTP text protocol: MainCmds::gtp's command loop over the input as stdin, with the Eigen CPU
// backend and a tiny real model, so play/set_position/rules/time/genmove/analyze/final_score all run.
//
// Commands are allow-listed per line after the same normalization the loop itself applies
// (CommandLoop::processSingleCommandLine). Excluded: loadsgf/printsgf (read/write arbitrary file
// paths), kata-benchmark (long benchmark run), kata-set-param(s) (could lift maxVisits/threads and make
// every later command's cost unbounded; parameter JSON is still reached through kata-set-rules).
#include <cctype>
#include <set>
#include "katago_cmd.h"
#include "../../cpp/core/commandloop.h"

static const std::set<std::string> kAllowed = {
  "protocol_version", "name", "version", "known_command", "list_commands", "quit", "boardsize",
  "clear_board", "komi", "get_komi", "kata-get-rules", "kata-set-rules", "kata-set-rule", "kgs-rules",
  "kata-list-params", "kata-get-param", "kata-get-params", "kata-get-models", "time_settings",
  "kata-list_time_settings", "kgs-time_settings", "kata-time_settings", "time_left", "kata-debug-print-tc",
  "play", "set_position", "undo", "genmove", "genmove_debug", "kata-search", "kata-search_cancellable",
  "kata-search_debug", "genmove_analyze", "lz-genmove_analyze", "kata-genmove_analyze",
  "kata-search_analyze", "kata-search_analyze_cancellable", "lz-analyze", "kata-analyze", "analyze",
  "clear_cache", "showboard", "fixed_handicap", "place_free_handicap", "set_free_handicap", "final_score",
  "final_status_list", "kata-raw-nn", "kata-raw-human-nn", "debug_moves", "cputime", "stop",
};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string raw((const char*)data, size);
  std::istringstream lines(raw);
  std::string line, filtered;
  while(std::getline(lines, line)) {
    std::string norm = CommandLoop::processSingleCommandLine(line);
    std::istringstream toks(norm);
    std::string first, cmd;
    toks >> first;
    cmd = first;
    // An optional numeric GTP id may precede the command.
    if(!first.empty() && std::isdigit((unsigned char)first[0]))
      toks >> cmd;
    if(norm.empty() || kAllowed.count(cmd))
      filtered += norm + "\n";
  }
  try {
    runKatagoLoop("gtp", "gtp_example.cfg",
      "logFile=/dev/null, logDir=, logToStderr=false, maxVisits=2, maxPlayouts=2, numSearchThreads=1, "
      "nnRandomize=false, nnRandSeed=forTesting, searchRandSeed=forTesting, forDeterministicTesting=true",
      filtered);
  } catch(const std::exception&) {}
  return 0;
}
