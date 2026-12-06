#include "common/Config.h"
#include <fstream>
#include <sstream>
namespace ot {
// Minimal JSON-ish parser: reads only the keys we use, so no external JSON lib is needed.
static double numAfter(const std::string& s, const std::string& key, double fallback) {
  auto p = s.find(key); if (p == std::string::npos) return fallback;
  auto c = s.find(':', p); if (c == std::string::npos) return fallback;
  try { return std::stod(s.substr(c + 1)); } catch (...) { return fallback; }
}
static std::string strAfter(const std::string& s, const std::string& key, const std::string& fallback) {
  auto p = s.find(key); if (p == std::string::npos) return fallback;
  auto c = s.find(':', p); if (c == std::string::npos) return fallback;
  auto q1 = s.find('"', c); if (q1 == std::string::npos) return fallback;
  auto q2 = s.find('"', q1 + 1); if (q2 == std::string::npos) return fallback;
  return s.substr(q1 + 1, q2 - q1 - 1);
}
Config Config::loadFromFile(const std::string& path) {
  Config cfg;
  std::ifstream in(path); if (!in) return cfg;
  std::stringstream ss; ss << in.rdbuf(); std::string s = ss.str();
  cfg.datasetVersion = strAfter(s, "datasetVersion", cfg.datasetVersion);
  cfg.modelVersion = strAfter(s, "modelVersion", cfg.modelVersion);
  cfg.sceneId = strAfter(s, "sceneId", cfg.sceneId);
  cfg.standardProfile = strAfter(s, "standardProfile", cfg.standardProfile);
  cfg.outputDir = strAfter(s, "outputDir", cfg.outputDir);
  cfg.baseBranch = strAfter(s, "baseBranch", cfg.baseBranch);
  cfg.maxFixIterations = (int)numAfter(s, "maxFixIterations", cfg.maxFixIterations);
  cfg.maxRetries = (int)numAfter(s, "maxRetries", cfg.maxRetries);
  cfg.tempLimitC = numAfter(s, "tempLimitC", cfg.tempLimitC);
  cfg.vibrationLimit = numAfter(s, "vibrationLimit", cfg.vibrationLimit);
  cfg.speedLimit = numAfter(s, "speedLimit", cfg.speedLimit);
  cfg.minClearanceM = numAfter(s, "minClearanceM", cfg.minClearanceM);
  return cfg;
}
} // namespace ot
