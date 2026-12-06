#pragma once
#include "common/Types.h"
#include "common/Config.h"
namespace ot {
// Class-diagram: CloudStateStore
class CloudStateStore {
 public:
  explicit CloudStateStore(const Config& cfg) : cfg_(cfg) {}
  void persistTwinDelta(const TwinState& delta);
  void persistRCAAndAudit(const RCReport& report, const ExecutionReceipt& receipt);
  FaultHistory fetchHistoricalFaults(const std::string& assetId);
  void persistUnresolved(const RCReport& report, const std::string& reason);
 private:
  Config cfg_;
};
} // namespace ot
