// Start/hint/book position JSON lines (Sgf::PositionSample::ofJsonLine), round-tripped and replayed.
#include <cstdint>
#include <string>
#include "common.h"
#include "../../cpp/dataio/sgf.h"
#include "../../cpp/game/boardhistory.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  katagoInitOnce();
  std::string s((const char*)data, size);
  try {
    Sgf::PositionSample p = Sgf::PositionSample::ofJsonLine(s);
    (void)Sgf::PositionSample::toJsonLine(p);
    std::string err;
    (void)p.hasValidWeights(err);
    Rules rules;
    int encorePhase = 0;
    if(p.tryGetRulesAndEncorePhase(Rules::getTrompTaylorish(), rules, encorePhase, err)) {
      Player pla;
      BoardHistory hist;
      (void)p.tryGetCurrentBoardHistory(rules, pla, hist, BoardHistoryModes(false, false));
    }
    (void)p.getColorFlipped();
  } catch(const std::exception&) {}
  return 0;
}
