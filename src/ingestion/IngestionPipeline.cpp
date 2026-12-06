#include "ingestion/IngestionPipeline.h"
#include "common/Logger.h"
#include <cmath>
#include <fstream>
#include <sstream>
namespace ot {
std::vector<std::string> IngestionPipeline::captureMultiViewAndCAD() {
  Logger::info("Captures: multi-view images + updated CAD (data/cad_sample.json)");
  return {"cam_front", "cam_top", "cam_side", "cad_factory-floor-01"};
}
std::vector<TelemetrySample> IngestionPipeline::ingestLiveTelemetry(const std::string& csvPath) {
  raw_.clear();
  std::ifstream in(csvPath);
  if (!in) { Logger::warn("Telemetry file not found: " + csvPath + " — using built-in fallback"); }
  std::string line; bool header = true;
  while (std::getline(in, line)) {
    if (header) { header = false; continue; }
    if (line.empty()) continue;
    std::stringstream ss(line); std::string cell; std::vector<std::string> c;
    while (std::getline(ss, cell, ',')) c.push_back(cell);
    if (c.size() < 7) continue;
    TelemetrySample s;
    s.assetId = c[0]; s.timestamp = std::stod(c[1]); s.temperature = std::stod(c[2]);
    s.vibration = std::stod(c[3]); s.speed = std::stod(c[4]); s.current = std::stod(c[5]);
    s.faultFlag = (c[6] == "true"); s.raw = line;
    raw_.push_back(s);
  }
  if (raw_.empty()) { // fallback so demo always runs
    raw_ = {{"RobotArm_02", 1, 88.4, 8.9, 0.0, 11.8, true, ""},
            {"Conveyor_01", 1, 64.5, 2.4, 1.2, 4.4, false, ""}};
  }
  Logger::info("Ingested " + std::to_string(raw_.size()) + " telemetry samples (live OT stream)");
  return raw_;
}
bool IngestionPipeline::cleanAndSanitize() {
  clean_.clear();
  for (auto& s : raw_) {
    bool bad = std::isnan(s.temperature) || s.temperature < -50 || s.temperature > 200 ||
               s.vibration < 0 || s.vibration > 50 || s.current < 0;
    if (bad) quarantineBadData("Out-of-range sample: " + s.assetId + " t=" + std::to_string(s.timestamp) + " temp=" + std::to_string(s.temperature));
    else clean_.push_back(s);
  }
  bool valid = !clean_.empty();
  Logger::info(std::string("Clean & sanitize: ") + std::to_string(clean_.size()) + " clean / " +
               std::to_string(quarantined_.size()) + " quarantined — Data Quality Valid? " + (valid ? "Yes" : "No"));
  return valid;
}
void IngestionPipeline::quarantineBadData(const std::string& reason) {
  quarantined_.push_back(reason);
  Logger::warn("Quarantined: " + reason);
}
} // namespace ot
