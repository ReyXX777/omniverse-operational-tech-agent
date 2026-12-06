#pragma once
#include "common/Types.h"
#include "common/Config.h"
namespace ot {
// Class-diagram: IndustryRuleEngine
class IndustryRuleEngine {
 public:
  explicit IndustryRuleEngine(const Config& cfg) : cfg_(cfg) {}
  std::string standardProfile() const { return cfg_.standardProfile; }
  ComplianceResult evaluateConstraints(const ActionCandidate& candidate, const TwinState& expectedBounds);
 private:
  Config cfg_;
};
} // namespace ot
