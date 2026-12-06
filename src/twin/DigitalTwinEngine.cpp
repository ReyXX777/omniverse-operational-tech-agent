#include "twin/DigitalTwinEngine.h"
#include "common/Logger.h"
namespace ot {
void DigitalTwinEngine::loadScene(const USDScene& usd, const SimReadyCatalog& cat) {
  scene_ = usd; state_.sceneId = cfg_.sceneId;
  state_.positions = {{"Conveyor_01",{0,0,0}}, {"RobotArm_02",{3,2,0}}, {"PLC_01",{-2,2,0}}, {"Obstacle_01",{3,3,0}}};
  Logger::info("Twin loaded: scene=" + state_.sceneId + ", SimReady assets=" + std::to_string(cat.assets.size()));
}
void DigitalTwinEngine::syncWithAzureDigitalTwins(const TwinState& state) {
  // Production: Azure Digital Twins REST / SDK call goes here (DTDL twin patch).
  // Demo: local mirror of the twin state.
  state_ = state; state_.sceneId = cfg_.sceneId;
  Logger::info("Synced Omniverse Twin & Azure Digital Twins (scene=" + state_.sceneId + ")");
}
void DigitalTwinEngine::applyTelemetry(const std::vector<TelemetrySample>& samples) {
  for (auto& s : samples) state_.assets[s.assetId] = s;
}
SimulationResult DigitalTwinEngine::stepPhysicsAndSensors(double dt) {
  SimulationResult r; r.dt = dt; state_.simTime += dt;
  // Simple physics: robot arm drifts toward obstacle if it is commanded to move while faulted.
  auto it = state_.assets.find("RobotArm_02");
  if (it != state_.assets.end() && it->second.speed > 0) {
    state_.positions["RobotArm_02"].y += it->second.speed * dt * 0.1;
  }
  r.state = state_; r.safety = checkCollisionsAndClearance(ActionCandidate{});
  r.success = r.safety.passed;
  return r;
}
SafetyReport DigitalTwinEngine::checkCollisionsAndClearance(const ActionCandidate& plan) {
  SafetyReport rep; rep.passed = true;
  Vec3 arm = state_.positions.count("RobotArm_02") ? state_.positions.at("RobotArm_02") : Vec3{3,2,0};
  Vec3 obs = state_.positions.count("Obstacle_01") ? state_.positions.at("Obstacle_01") : Vec3{3,3,0};
  rep.minClearance = arm.distanceTo(obs);
  if (rep.minClearance < cfg_.minClearanceM) {
    rep.passed = false; rep.violations.push_back("Clearance breach: RobotArm_02 -> Obstacle_01 = " + std::to_string(rep.minClearance) + " m < " + std::to_string(cfg_.minClearanceM) + " m");
  }
  // Interlock: never move a faulted asset at full speed
  auto it = state_.assets.find("RobotArm_02");
  if (it != state_.assets.end() && it->second.faultFlag && it->second.speed > 0.01) {
    rep.passed = false; rep.violations.push_back("Interlock: faulted RobotArm_02 commanded to move");
  }
  // Proposed plan check: if plan lowers speed, clearance risk drops
  if (!plan.id.empty() && plan.plcCommand.find("SPEED") != std::string::npos) rep.riskScore *= 0.5;
  rep.riskScore = rep.passed ? 0.15 : 0.85;
  if (!plan.id.empty()) Logger::info("Twin check for plan " + plan.id + ": " + (rep.passed ? "PASS" : "FAIL") + ", clearance=" + std::to_string(rep.minClearance));
  return rep;
}
} // namespace ot
