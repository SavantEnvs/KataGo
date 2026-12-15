// Opening book (.katabook) JSON-lines loader.
#include <cstdint>
#include <sstream>
#include <string>
#include "common.h"
#include "../../cpp/book/book.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  katagoInitOnce();
  std::string s((const char*)data, size);
  std::istringstream in(s);
  try {
    Book* book = Book::loadFromStream(in, 1);
    delete book;
  } catch(const std::exception&) {}
  return 0;
}
