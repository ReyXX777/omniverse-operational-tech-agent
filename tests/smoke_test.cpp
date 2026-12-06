#include "common/Config.h"
#include "ingestion/IngestionPipeline.h"
#include "reconstruction/Neural3DReconstructor.h"
#include "twin/DigitalTwinEngine.h"
#include "agent/OperatorAgent.h"
#include "rules/IndustryRuleEngine.h"
#include "execution/ExecutionAndBranchController.h"
#include "cloud/CloudStateStore.h"
#include <cassert>
#include <iostream>
int main() {
  ot::Config cfg; cfg.outputDir = "data/output"; cfg.autoApprove = true;
  ot::IngestionPipeline ing(cfg);
  auto raw = ing.ingestLiveTelemetry("data/telemetry_sample.csv");
  assert(!raw.empty());
  assert(ing.cleanAndSanitize());
  assert(!ing.cleanSamples().empty());
  ot::Neural3DReconstructor rec(cfg);
  auto scene = rec.reconstructScene(ing.cleanSamples());
  assert(!scene.mesh.vertices.empty());
  auto usd = rec.exportOpenUSD(scene);
  assert(!usd.prims.empty());
  auto cat = rec.buildSimReadyAssets(usd);
  assert(!cat.assets.empty());
  ot::DigitalTwinEngine twin(cfg);
  twin.loadScene(usd, cat); twin.applyTelemetry(ing.cleanSamples());
  auto safety = twin.checkCollisionsAndClearance(ot::ActionCandidate{});
  (void)safety;
  ot::CloudStateStore cloud(cfg);
  auto hist = cloud.fetchHistoricalFaults("RobotArm_02");
  assert(!hist.records.empty());
  ot::OperatorAgent agent(cfg);
  auto rca = agent.diagnoseRootCause(ing.cleanSamples(), twin.state(), hist);
  assert(!rca.rootCause.empty());
  auto cands = agent.rankCandidates(rca);
  assert(cands.size() == 3);
  ot::IndustryRuleEngine rules(cfg);
  auto comp = rules.evaluateConstraints(cands[0], twin.state());
  (void)comp;
  ot::ExecutionAndBranchController exec(cfg);
  exec.setApproved(true); exec.setValidationPassed(true);
  auto receipt = exec.dispatchPhysicalCommand("RobotArm_02", "SET RobotArm_02 SPEED=0.2 HOLD");
  assert(receipt.success);
  std::cout << "SMOKE TEST PASSED\n";
  return 0;
}
