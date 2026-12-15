// SGF game records: Sgf::parse (tree parser), property accessors, CompactSgf and move replay.
#include <cstdint>
#include <string>
#include <vector>
#include "common.h"
#include "../../cpp/dataio/sgf.h"
#include "../../cpp/game/boardhistory.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  katagoInitOnce();
  std::string s((const char*)data, size);
  try {
    std::unique_ptr<Sgf> sgf = Sgf::parse(s);
    XYSize sz = sgf->getXYSize();
    (void)sgf->getKomiOrDefault(7.5f);
    (void)sgf->hasRules();
    try { (void)sgf->getRulesOrFail(); } catch(const std::exception&) {}
    try { (void)sgf->getHandicapValue(); } catch(const std::exception&) {}
    try { (void)sgf->getRank(P_BLACK); (void)sgf->getRank(P_WHITE); } catch(const std::exception&) {}
    try { (void)sgf->getSgfWinner(); } catch(const std::exception&) {}
    (void)sgf->getPlayerName(P_BLACK);
    (void)sgf->depth();
    (void)sgf->nodeCount();
    (void)sgf->branchCount();
    std::vector<Move> placements, moves;
    sgf->getPlacements(placements, sz.x, sz.y);
    sgf->getMoves(moves, sz.x, sz.y);
  } catch(const std::exception&) {}

  try {
    std::unique_ptr<CompactSgf> c = CompactSgf::parse(s);
    Rules rules = c->getRulesOrFailAllowUnspecified(Rules());
    Board board;
    Player pla;
    BoardHistory hist;
    c->setupInitialBoardAndHist(rules, board, pla, hist, BoardHistoryModes(false, false), true);
    Board board2;
    Player pla2;
    BoardHistory hist2;
    c->setupBoardAndHistTolerant(rules, board2, pla2, hist2, (int64_t)c->moves.size(), false, BoardHistoryModes(false, false));
  } catch(const std::exception&) {}
  return 0;
}
