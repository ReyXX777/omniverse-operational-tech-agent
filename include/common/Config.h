#pragma once
#include <string>
namespace ot {
struct Config {
  std::string datasetVersion = "vX";
  std::string modelVersion = "neural-3d-v1";
  std::string sceneId = "factory-floor-01";
  std::string standardProfile = "ISO-10218 + IEC-61508";
  int maxFixIterations = 3;
  int maxRetries = 3;
  double tempLimitC = 85.0;
  double vibrationLimit = 7.1;
  double speedLimit = 1.5;
  double minClearanceM = 0.35;
  std::string outputDir = "data/output";
  std::string baseBranch = "main";
  bool autoApprove = false;
  std::string telemetryPath = "data/telemetry_sample.csv";
  static Config loadFromFile(const std::string& path);
};
} // namespace ot
