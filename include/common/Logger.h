#pragma once
#include <string>
namespace ot {
class Logger {
 public:
  static void info(const std::string& msg);
  static void warn(const std::string& msg);
  static void error(const std::string& msg);
  static void step(int n, const std::string& msg); // sequence-diagram numbering [01]..[21]
  static void alt(const std::string& label);
};
} // namespace ot
