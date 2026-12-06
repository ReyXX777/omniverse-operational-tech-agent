#include "common/Logger.h"
#include <cstdio>
namespace ot {
static void print(const char* tag, const std::string& m) { std::printf("%s %s\n", tag, m.c_str()); std::fflush(stdout); }
void Logger::info(const std::string& m) { print("[INFO]", m); }
void Logger::warn(const std::string& m) { print("[WARN]", m); }
void Logger::error(const std::string& m) { print("[ERROR]", m); }
void Logger::step(int n, const std::string& m) {
  char buf[16]; std::snprintf(buf, sizeof(buf), "[%02d]", n);
  print(buf, m);
}
void Logger::alt(const std::string& l) { print("[ALT]", l); }
} // namespace ot
