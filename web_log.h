#pragma once
#include <Arduino.h>

#define LOG_BUFFER_SIZE 4096

class WebLog : public Print {
public:
  WebLog();

  size_t write(uint8_t c) override;
  void clear();
  String get() const;

private:
  char buffer[LOG_BUFFER_SIZE];
  size_t head;
  size_t count;
};
