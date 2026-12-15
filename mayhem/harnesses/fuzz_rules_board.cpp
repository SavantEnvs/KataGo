// Small text parsers behind GTP/analysis/config values: rules strings and JSON rules,
// ASCII board diagrams and move-location sequences.
// Input: byte 0 and byte 1 pick the board size (2..COMPILE_MAX_BOARD_LEN, the compile-time
// limit Board's constructor requires); the rest is split at the first NUL into a
// rules/board string and a location-sequence string.
#include <cstdint>
#include <string>
#include "common.h"
#include "../../cpp/game/rules.h"
#include "../../cpp/game/board.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  katagoInitOnce();
  if(size < 2)
    return -1;
  int x = 2 + data[0] % (Board::MAX_LEN - 1);
  int y = 2 + data[1] % (Board::MAX_LEN - 1);
  std::string rest((const char*)data + 2, size - 2);
  std::string a = rest, b;
  size_t nul = rest.find('\0');
  if(nul != std::string::npos) {
    a = rest.substr(0, nul);
    b = rest.substr(nul + 1);
  }
  Rules r;
  if(Rules::tryParseRules(a, r))
    (void)r.toJsonString();
  Rules r2;
  (void)Rules::tryParseRulesWithoutKomi(a, r2, 7.5f);
  try {
    Board board = Board::parseBoard(x, y, a);
    (void)Location::parseSequence(b, board);
    Loc loc;
    (void)Location::tryOfStringAllowNull(b, board, loc);
  } catch(const std::exception&) {}
  return 0;
}
