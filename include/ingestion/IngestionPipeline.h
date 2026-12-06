#pragma once
#include "common/Types.h"
#include "common/Config.h"
namespace ot {
// Class-diagram: IngestionPipeline
class IngestionPipeline {
 public:
  explicit IngestionPipeline(const Config& cfg) : cfg_(cfg) {}
  std::string datasetVersion() const { return datasetVersion_; }
  void setDatasetVersion(const std::string& v) { datasetVersion_ = v; }
  // Captures, CAD & PLC/Azure telemetry
  std::vector<std::string> captureMultiViewAndCAD();
  // Live OT telemetry stream (in demo: parsed from CSV file)
  std::vector<TelemetrySample> ingestLiveTelemetry(const std::string& csvPath);
  bool cleanAndSanitize(); // true = data quality valid
  void quarantineBadData(const std::string& reason);
  const std::vector<TelemetrySample>& cleanSamples() const { return clean_; }
  const std::vector<std::string>& quarantined() const { return quarantined_; }
 private:
  Config cfg_;
  std::string datasetVersion_ = "vX";
  std::vector<TelemetrySample> raw_;
  std::vector<TelemetrySample> clean_;
  std::vector<std::string> quarantined_;
};
} // namespace ot
