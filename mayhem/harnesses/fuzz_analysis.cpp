// JSON-lines analysis engine: MainCmds::analysis over the input as stdin (query parsing and
// validation, the clear_cache/terminate/query_version/set_focus actions, AsyncBot search and the
// JSON response writer), with the Eigen CPU backend and a tiny real model.
//
// Upstream runs its request loop through Logger::logThreadUncaught, which on any exception (e.g. a
// query field of the wrong JSON type) sleeps 5 s and rethrows; MainCmds::analysis then unwinds past
// its joinable std::threads and std::terminate()s. Almost every mutated query hits that, so libFuzzer
// could not get past a handful of iterations. build.sh links this harness with
// -Wl,--wrap=<Logger::logThreadUncaught> so that, for the "request loop" only, an escaped
// std::exception ends the loop like EOF (input rejected) and the engine shuts down normally. Real
// memory errors (segfaults, ASan/UBSan reports) are unaffected and still crash.
#include <functional>
#include "katago_cmd.h"
#include "../../cpp/core/logger.h"

#define KATAGO_LTU_SYM "_ZN6Logger17logThreadUncaughtERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEEPS_RKSt8functionIFvvEE"
void realLogThreadUncaught(const std::string& name, Logger* logger, const std::function<void()>& f) __asm__("__real_" KATAGO_LTU_SYM);
void wrapLogThreadUncaught(const std::string& name, Logger* logger, const std::function<void()>& f) __asm__("__wrap_" KATAGO_LTU_SYM);
void wrapLogThreadUncaught(const std::string& name, Logger* logger, const std::function<void()>& f) {
  if(name != "request loop") {
    realLogThreadUncaught(name, logger, f);
    return;
  }
  try {
    f();
  } catch(const std::exception&) {
    // Rejected query: stop reading requests and let MainCmds::analysis shut down cleanly.
  }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string input((const char*)data, size);
  try {
    runKatagoLoop("analysis", "analysis_example.cfg",
      "logFile=/dev/null, logDir=, logToStderr=false, maxVisits=2, maxPlayouts=2, numAnalysisThreads=1, "
      "numSearchThreadsPerAnalysisThread=1, nnRandomize=false, nnRandSeed=forTesting, "
      "searchRandSeed=forTesting, forDeterministicTesting=true",
      input);
  } catch(const std::exception&) {}
  return 0;
}
