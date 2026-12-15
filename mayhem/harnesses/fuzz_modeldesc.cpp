// Neural-net model file deserializer (ModelDesc), text and binary-float formats.
// The first input byte selects the format, as the file extension (.bin vs .txt) does in
// ModelDesc::loadFromFileMaybeGZipped.
#include <cstdint>
#include <sstream>
#include <string>
#include "common.h"
#include "../../cpp/neuralnet/desc.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if(size < 1)
    return -1;
  bool binaryFloats = (data[0] & 1) != 0;
  std::string rest((const char*)data + 1, size - 1);
  std::istringstream in(rest);
  try {
    ModelDesc desc(in, "", binaryFloats);
  } catch(const std::exception&) {}
  return 0;
}
