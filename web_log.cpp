#include "web_log.h"

WebLog::WebLog() : head(0), count(0) {}

size_t WebLog::write(uint8_t c) {
  buffer[head] = c;
  head = (head + 1) % LOG_BUFFER_SIZE;
  if (count < LOG_BUFFER_SIZE) count++;
  return 1;
}

void WebLog::clear() {
  head = 0;
  count = 0;
}

String WebLog::get() const {
  String out;
  out.reserve(count);

  size_t idx = (head + LOG_BUFFER_SIZE - count) % LOG_BUFFER_SIZE;
  for (size_t i = 0; i < count; i++) {
    out += buffer[idx];
    idx = (idx + 1) % LOG_BUFFER_SIZE;
  }
  return out;
}
