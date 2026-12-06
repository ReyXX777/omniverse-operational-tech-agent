#include "cloud/CloudStateStore.h"
#include "common/Logger.h"
#include <fstream>
namespace ot {
void CloudStateStore::persistTwinDelta(const TwinState& delta) {
  std::ofstream out(cfg_.outputDir + "/twin_delta.json");
  out << "{\n  \"sceneId\": \"" << delta.sceneId << "\",\n  \"simTime\": " << delta.simTime << ",\n  \"assets\": " << delta.assets.size() << "\n}\n";
  Logger::info("Persisted twin delta -> " + cfg_.outputDir + "/twin_delta.json");
}
void CloudStateStore::persistRCAAndAudit(const RCReport& report, const ExecutionReceipt& receipt) {
  std::ofstream out(cfg_.outputDir + "/audit.jsonl", std::ios::app);
  out << "{\"incidentId\":\"" << report.incidentId << "\",\"assetId\":\"" << report.assetId
      << "\",\"rootCause\":\"" << report.rootCause << "\",\"confidence\":" << report.confidence
      << ",\"receipt\":\"" << receipt.receiptId << "\",\"status\":\"" << receipt.status << "\"}\n";
  Logger::info("Persisted RCA + audit record (audit.jsonl)");
}
FaultHistory CloudStateStore::fetchHistoricalFaults(const std::string& assetId) {
  FaultHistory h;
  h.records = {
    {assetId, "F-THERM-01", "Prior thermal warning", 1001, "MEDIUM"},
    {assetId, "F-VIB-02", "Prior vibration warning", 1002, "MEDIUM"},
  };
  Logger::info("Fetched historical faults for " + assetId + ": " + std::to_string(h.records.size()) + " records + expected baselines");
  return h;
}
void CloudStateStore::persistUnresolved(const RCReport& report, const std::string& reason) {
  std::ofstream out(cfg_.outputDir + "/audit.jsonl", std::ios::app);
  out << "{\"incidentId\":\"" << report.incidentId << "\",\"assetId\":\"" << report.assetId
      << "\",\"status\":\"UNRESOLVED\",\"reason\":\"" << reason << "\"}\n";
  Logger::warn("Recorded unresolved incident & escalation state: " + reason);
}
} // namespace ot
