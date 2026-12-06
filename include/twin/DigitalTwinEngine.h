#pragma once
#include "common/Types.h"
#include "common/Config.h"
namespace ot {
// Class-diagram: DigitalTwinEngine
class DigitalTwinEngine {
 public:
  explicit DigitalTwinEngine(const Config& cfg) : cfg_(cfg) {}
  std::string sceneId() const { return cfg_.sceneId; }
  void loadScene(const USDScene& usd, const SimReadyCatalog& cat);
  void syncWithAzureDigitalTwins(const TwinState& state); // Azure Twin sync (adapter seam)
  SimulationResult stepPhysicsAndSensors(double dt);
  SafetyReport checkCollisionsAndClearance(const ActionCandidate& plan);
  void applyTelemetry(const std::vector<TelemetrySample>& samples);
  const TwinState& state() const { return state_; }
 private:
  Config cfg_;
  TwinState state_;
  USDScene scene_;
};
} // namespace ot
