// Config files: ConfigParser from a stream (includes disabled, so nothing outside the input is read),
// the typed getters on every key, search-parameter loading (Setup::loadSingleParams) and the
// -override-config comma-separated parser.
#include <cstdint>
#include <sstream>
#include <string>
#include "common.h"
#include "../../cpp/core/config_parser.h"
#include "../../cpp/program/setup.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  katagoInitOnce();
  std::string s((const char*)data, size);
  try {
    std::istringstream in(s);
    ConfigParser cfg(in, false, true, false);
    for(const std::string& key : cfg.unusedKeys()) {
      try { (void)cfg.getString(key); } catch(const std::exception&) {}
      try { (void)cfg.getInt(key); } catch(const std::exception&) {}
      try { (void)cfg.getInt64(key); } catch(const std::exception&) {}
      try { (void)cfg.getDouble(key); } catch(const std::exception&) {}
      try { (void)cfg.getFloat(key); } catch(const std::exception&) {}
      try { (void)cfg.getBool(key); } catch(const std::exception&) {}
      try { (void)cfg.getStrings(key); } catch(const std::exception&) {}
      try { (void)cfg.getInts(key); } catch(const std::exception&) {}
      try { (void)cfg.getDoubles(key); } catch(const std::exception&) {}
      try { (void)cfg.getBools(key); } catch(const std::exception&) {}
    }
    (void)cfg.getContents();
    try { (void)Setup::loadSingleParams(cfg, Setup::SETUP_FOR_GTP, false); } catch(const std::exception&) {}
  } catch(const std::exception&) {}
  try {
    (void)ConfigParser::parseCommaSeparated(s);
  } catch(const std::exception&) {}
  return 0;
}
