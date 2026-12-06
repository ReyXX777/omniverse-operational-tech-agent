#include "agent/OperatorAgent.h"
#include "common/Logger.h"
#include <iostream>
#include <algorithm>
namespace ot {
RCReport OperatorAgent::diagnoseRootCause(const std::vector<TelemetrySample>& telemetry, const TwinState& twinState, const FaultHistory& history) {
  RCReport r; r.incidentId = incidentId_;
  // Find faulted asset
  std::string asset = "RobotArm_02"; double maxTemp = 0;
  for (auto& s : telemetry) if (s.faultFlag || s.temperature > maxTemp) { asset = s.assetId; maxTemp = std::max(maxTemp, s.temperature); }
  r.assetId = asset;
  auto it = twinState.assets.find(asset);
  double temp = (it != twinState.assets.end()) ? it->second.temperature : maxTemp;
  double vib = (it != twinState.assets.end()) ? it->second.vibration : 0;
  if (temp > cfg_.tempLimitC && vib > cfg_.vibrationLimit) {
    r.rootCause = "Bearing wear / overheating on " + asset + " — temperature + vibration both above limits";
    r.evidence = "temp=" + std::to_string(temp) + "C (> " + std::to_string(cfg_.tempLimitC) + "), vib=" + std::to_string(vib) + " mm/s (> " + std::to_string(cfg_.vibrationLimit) + ")";
    r.confidence = 0.88;
  } else if (temp > cfg_.tempLimitC) {
    r.rootCause = "Thermal overload on " + asset; r.evidence = "temp=" + std::to_string(temp) + "C"; r.confidence = 0.72;
  } else {
    r.rootCause = "Unknown fault on " + asset + " — check PLC interlock & sensor wiring"; r.evidence = "No threshold breach in latest sample"; r.confidence = 0.45;
  }
  r.dependencies = {"PLC_01", "Conveyor_01"};
  if (!history.records.empty()) r.evidence += " | History: " + std::to_string(history.records.size()) + " prior faults for this asset class";
  Logger::info("RCA: " + r.rootCause + " (confidence " + std::to_string(r.confidence) + ")");
  return r;
}
std::vector<ActionCandidate> OperatorAgent::rankCandidates(const RCReport& rca) {
  std::vector<ActionCandidate> c;
  c.push_back({"C1", "Reduce " + rca.assetId + " speed to safe hold + schedule bearing inspection", "OT_ACTION", 0.25, 0.85, 1, "", "SET RobotArm_02 SPEED=0.2 HOLD", "RobotArm_02"});
  c.push_back({"C2", "Open fix branch: add thermal derating + vibration alarm threshold to PLC logic", "CODE_BRANCH", 0.35, 0.80, 2, "", "", "PLC_01"});
  c.push_back({"C3", "Full stop + manual inspection (safe state)", "OT_ACTION", 0.15, 0.60, 3, "", "SET RobotArm_02 SPEED=0 ESTOP_SAFE", "RobotArm_02"});
  return c;
}
ActionCandidate OperatorAgent::proposeAction(const RCReport& rca, const ComplianceResult& rules) {
  (void)rules;
  auto cands = rankCandidates(rca);
  Logger::info("Ranked " + std::to_string(cands.size()) + " candidate fixes; proposing " + cands[0].id + ": " + cands[0].description);
  return cands[0];
}
bool OperatorAgent::requestHumanApproval(const ActionCandidate& candidate, double riskScore) {
  if (cfg_.autoApprove) { Logger::info("Auto-approve ON — approval granted for " + candidate.id); return true; }
  Logger::info("Human / Safety Sign-off required for " + candidate.id + " (risk=" + std::to_string(riskScore) + "): " + candidate.description);
  std::cout << "Approve rollout? [y/N]: ";
  std::string ans; std::getline(std::cin, ans);
  bool ok = (ans == "y" || ans == "Y" || ans == "yes");
  Logger::info(std::string("Human approval: ") + (ok ? "APPROVED" : "REJECTED"));
  return ok;
}
} // namespace ot
