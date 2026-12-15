// Runs one of KataGo's stdin command loops (MainCmds::gtp / MainCmds::analysis) in-process over
// the fuzz input, exactly as the katago binary does with stdin redirected.
// The model (cpp/tests/models/b1c6nbt.bin.gz, a 9 KB real net) and the example configs are read from
// the source tree next to this binary (<tree>/mayhem/bin/<harness>). Every run loads them afresh, so no
// engine state is carried between inputs; the overrides keep the search tiny, single-threaded,
// deterministic and log nothing to disk. The loop initializes and frees ScoreValue's tables itself.
#pragma once
#include <climits>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <unistd.h>
#include "common.h"
#include "../../cpp/main.h"

static inline std::string katagoTreeDir() {
  static std::string dir;
  if(dir.empty()) {
    char buf[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    std::string exe = n > 0 ? std::string(buf, (size_t)n) : std::string("./x");
    std::string d = exe.substr(0, exe.find_last_of('/'));   // .../mayhem/bin
    d = d.substr(0, d.find_last_of('/'));                    // .../mayhem
    d = d.substr(0, d.find_last_of('/'));                    // tree root
    dir = d.empty() ? std::string("/") : d;
  }
  return dir;
}

static inline int runKatagoLoop(const std::string& sub, const std::string& cfgName, const std::string& overrides, const std::string& input) {
  std::string root = katagoTreeDir();
  std::vector<std::string> args = {
    sub,
    "-config", root + "/cpp/configs/" + cfgName,
    "-model", root + "/cpp/tests/models/b1c6nbt.bin.gz",
    "-override-config", overrides,
  };
  std::istringstream in(input);
  std::ostringstream out;
  std::streambuf* oldIn = std::cin.rdbuf(in.rdbuf());
  std::streambuf* oldOut = std::cout.rdbuf(out.rdbuf());
  std::cin.clear();
  int ret = 0;
  try {
    ret = sub == "gtp" ? MainCmds::gtp(args) : MainCmds::analysis(args);
  } catch(...) {
    // The loop's own teardown (ScoreValue::freeTables) was skipped; undo it so the next run starts clean.
    ScoreValue::freeTables();
    std::cin.rdbuf(oldIn);
    std::cout.rdbuf(oldOut);
    std::cin.clear();
    throw;
  }
  std::cin.rdbuf(oldIn);
  std::cout.rdbuf(oldOut);
  std::cin.clear();
  return ret;
}
