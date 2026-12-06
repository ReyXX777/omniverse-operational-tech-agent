#pragma once
#include "common/Types.h"
#include "common/Config.h"
namespace ot {
// Class-diagram: OperatorAgent
class OperatorAgent {
 public:
  explicit OperatorAgent(const Config& cfg) : cfg_(cfg) {}
  std::string incidentId() const { return incidentId_; }
  void setIncidentId(const std::string& id) { incidentId_ = id; }
  RCReport diagnoseRootCause(const std::vector<TelemetrySample>& telemetry, const TwinState& twinState, const FaultHistory& history);
  ActionCandidate proposeAction(const RCReport& rca, const ComplianceResult& industryRules);
  std::vector<ActionCandidate> rankCandidates(const RCReport& rca);
  bool requestHumanApproval(const ActionCandidate& candidate, double riskScore);
 private:
  Config cfg_;
  std::string incidentId_ = "INC-0001";
};
} // namespace ot
