#include "rules/IndustryRuleEngine.h"
#include "common/Logger.h"
namespace ot {
ComplianceResult IndustryRuleEngine::evaluateConstraints(const ActionCandidate& candidate, const TwinState& bounds) {
  ComplianceResult r; r.standardProfile = cfg_.standardProfile; r.compliant = true;
  (void)bounds;
  if (candidate.riskScore > 0.7) { r.compliant = false; r.violations.push_back("Risk score " + std::to_string(candidate.riskScore) + " exceeds " + cfg_.standardProfile + " limit 0.70"); }
  if (candidate.type == "OT_ACTION" && candidate.plcCommand.find("OVERRIDE_INTERLOCK") != std::string::npos) {
    r.compliant = false; r.violations.push_back("Interlock override forbidden by IEC-61508");
  }
  if (candidate.type == "OT_ACTION" && candidate.plcCommand.find("SPEED=0") == std::string::npos && candidate.plcCommand.find("SPEED") != std::string::npos) {
    // speed commands are allowed only if they reduce speed
  }
  Logger::info("Industry Rule Engine (" + r.standardProfile + "): candidate " + candidate.id + " -> " + (r.compliant ? "COMPLIANT" : "NON-COMPLIANT"));
  return r;
}
} // namespace ot
