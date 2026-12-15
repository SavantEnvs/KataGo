// Shared one-time init for KataGo harnesses. The tables built here are read-only afterwards.
#pragma once
#include "../../cpp/core/global.h"
#include "../../cpp/game/board.h"
#include "../../cpp/neuralnet/nninputs.h"

static inline void katagoInitOnce() {
  static bool done = false;
  if(!done) {
    Board::initHash();
    ScoreValue::initTables();
    done = true;
  }
}
