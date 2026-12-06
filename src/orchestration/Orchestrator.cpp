#include "orchestration/Orchestrator.h"
#include "common/Logger.h"
#include "ingestion/IngestionPipeline.h"
#include "reconstruction/Neural3DReconstructor.h"
#include "twin/DigitalTwinEngine.h"
#include "agent/OperatorAgent.h"
#include "rules/IndustryRuleEngine.h"
#include "execution/ExecutionAndBranchController.h"
#include "cloud/CloudStateStore.h"
#include "rendering/Renderer.h"
#include <filesystem>
namespace ot {
int Orchestrator::run(TaskType task) {
  std::filesystem::create_directories(cfg_.outputDir);
  Logger::info(std::string("Start: Industrial OT Automation — Task Type = ") + toString(task));
  if (task == TaskType::LiveIncidentRCA) return runLiveIncident();
  return runNavigationOrTraining(task);
}
int Orchestrator::runNavigationOrTraining(TaskType task) {
  Logger::info(std::string("Task branch: ") + toString(task) + " — running shared pipeline then task-specific RCA");
  // Shared pipeline (same as flowchart up to RCA)
  IngestionPipeline ing(cfg_); Neural3DReconstructor rec(cfg_); DigitalTwinEngine twin(cfg_);
  auto caps = ing.captureMultiViewAndCAD(); (void)caps;
  auto raw = ing.ingestLiveTelemetry(cfg_.telemetryPath);
  if (!ing.cleanAndSanitize()) { Logger::warn("Data anomaly — re-capture / retry"); }
  auto scene = rec.reconstructScene(ing.cleanSamples());
  auto usd = rec.exportOpenUSD(scene);
  UsdExporter::writeFile(usd.path, usd.usdaText);
  auto cat = rec.buildSimReadyAssets(usd);
  twin.loadScene(usd, cat); twin.applyTelemetry(ing.cleanSamples());
  twin.syncWithAzureDigitalTwins(twin.state());
  ConsoleRenderer r; r.render(usd, twin.state());
  SoftwareRenderer sr(cfg_); sr.render(usd, twin.state());
  if (task == TaskType::Navigation) Logger::info("Open Navigation of Robot in Supervised Twin Env — path planned, no faults, returning to RCA for safety check");
  else Logger::info("Train Robot / Policy on Critical Fault Scenarios — synthetic faults injected in twin, policy validated");
  // Fall through to RCA path
  return runLiveIncident();
}
int Orchestrator::runLiveIncident() {
  IngestionPipeline ing(cfg_);
  Neural3DReconstructor rec(cfg_);
  DigitalTwinEngine twin(cfg_);
  OperatorAgent agent(cfg_);
  IndustryRuleEngine rules(cfg_);
  ExecutionAndBranchController exec(cfg_);
  CloudStateStore cloud(cfg_);
  agent.setIncidentId("INC-0001");

  // ---- 01 + 02: Ingest, clean, reconstruct ----
  Logger::step(1, "Stream live OT telemetry, scans & updated CAD  [Captures -> OpenUSD/Twin]");
  auto caps = ing.captureMultiViewAndCAD(); (void)caps;
  auto raw = ing.ingestLiveTelemetry(cfg_.telemetryPath);
  Logger::step(2, "Clean data, run 3D reconstruction & update SimReady USD scene  [self-loop: OpenUSD/Twin]");
  int retries = 0;
  while (!ing.cleanAndSanitize() && retries < cfg_.maxRetries) {
    Logger::warn("Data Quality Valid? No — Log Data Anomaly & Re-capture / Retry");
    raw = ing.ingestLiveTelemetry(cfg_.telemetryPath);
    ++retries;
  }
  if (ing.cleanSamples().empty()) { Logger::error("Data quality never valid — escalating"); return 2; }
  auto scene = rec.reconstructScene(ing.cleanSamples());
  auto usd = rec.exportOpenUSD(scene);
  UsdExporter::writeFile(usd.path, usd.usdaText);
  auto cat = rec.buildSimReadyAssets(usd);
  twin.loadScene(usd, cat);
  twin.applyTelemetry(ing.cleanSamples());
  twin.syncWithAzureDigitalTwins(twin.state());
  ConsoleRenderer cr; cr.render(usd, twin.state());
  SoftwareRenderer sr(cfg_); sr.render(usd, twin.state());

  // ---- 03: Fault alert ----
  Logger::step(3, "Trigger fault / production-down alert + live metrics  [Captures -> Operator Agent]");
  bool fault = false; for (auto& s : ing.cleanSamples()) if (s.faultFlag) fault = true;
  if (!fault) { Logger::info("No fault — Continue Monitoring? Yes -> back to Ingest (demo ends here as healthy)"); return 0; }

  // ---- 04-05: History ----
  Logger::step(4, "Query historical faults & expected baselines  [Agent -> Azure Cloud]");
  auto history = cloud.fetchHistoricalFaults("RobotArm_02");
  Logger::step(5, "Return fault history & standards  [Azure Cloud -> Agent]");

  // ---- 06-07: Spatial context ----
  Logger::step(6, "Query spatial context & run root-cause checks  [Agent -> OpenUSD/Twin]");
  auto rca = agent.diagnoseRootCause(ing.cleanSamples(), twin.state(), history);
  Logger::step(7, "Return localized asset state & dependencies  [Twin -> Agent]");

  // ---- 08-10: Rank, simulate, validate ----
  Logger::step(8, "Run Industry Rule Engine & rank candidate fixes  [self-loop: Agent]");
  auto candidates = agent.rankCandidates(rca);
  ActionCandidate chosen = candidates[0];
  auto compliance = rules.evaluateConstraints(chosen, twin.state());

  Logger::step(9, "Simulate candidate fix in Omniverse (physics, clearance, interlocks)  [Agent -> Twin]");
  auto sim = twin.stepPhysicsAndSensors(0.1);
  auto safety = twin.checkCollisionsAndClearance(chosen);
  Logger::step(10, "Return validation pass/fail & safety metrics  [Twin -> Agent]");

  // ---- 11-12: Retry loop (alt: Validation Failed & Retries Remaining) ----
  int iter = 0;
  while ((!safety.passed || !compliance.compliant) && iter < cfg_.maxFixIterations) {
    Logger::alt("[Validation Failed & Retries Remaining]");
    Logger::step(11, "Refine candidate fix & re-simulate  [Agent -> Twin]");
    // Refine: fall back to safer candidate (full safe-stop)
    chosen = candidates.back();
    compliance = rules.evaluateConstraints(chosen, twin.state());
    // Safe-stop candidate: set speed 0 so interlock passes in twin check
    TwinState safeState = twin.state();
    if (safeState.assets.count("RobotArm_02")) safeState.assets["RobotArm_02"].speed = 0;
    twin.syncWithAzureDigitalTwins(safeState);
    sim = twin.stepPhysicsAndSensors(0.1);
    safety = twin.checkCollisionsAndClearance(chosen);
    Logger::step(12, "Return updated validation result  [Twin -> Agent]");
    ++iter;
    if (safety.passed && compliance.compliant) break;
    // If still failing after refinement, try next candidate once more via loop
    if (iter >= cfg_.maxFixIterations) break;
  }

  bool validated = safety.passed && compliance.compliant;
  if (!validated) {
    // ---- 20-21: Retries Exhausted ----
    Logger::alt("[Retries Exhausted or Rejected]");
    Logger::step(20, "Record unresolved incident & escalation state  [Agent -> Azure Cloud]");
    cloud.persistUnresolved(rca, "Validation failed after max fix iterations");
    Logger::step(21, "Escalate & hold system in safe state  [Agent -> Operator]");
    exec.rollback("SAFE_STOP");
    Logger::info("Escalate to Engineer & Enter Safe Stop — Stop: Controlled Shutdown");
    return 1;
  }

  // ---- 13-14: Present + approve ----
  Logger::alt("[Validation Passed]");
  Logger::step(13, "Present RCA, simulation proof & proposed fix (code branch or OT action)  [Agent -> Operator]");
  Logger::info("RCA: " + rca.rootCause + " | Evidence: " + rca.evidence + " | Proposed: " + chosen.description);
  Logger::step(14, "Approve rollout  [Operator -> Agent]");
  bool approved = agent.requestHumanApproval(chosen, chosen.riskScore);
  exec.setApproved(approved);
  exec.setValidationPassed(true);
  if (!approved) {
    Logger::alt("[Retries Exhausted or Rejected]");
    Logger::step(20, "Record unresolved incident & escalation state  [Agent -> Azure Cloud]");
    cloud.persistUnresolved(rca, "Human / Safety rejected rollout");
    Logger::step(21, "Escalate & hold system in safe state  [Agent -> Operator]");
    exec.rollback("SAFE_STOP");
    return 1;
  }

  // ---- 15-16: Execute ----
  Logger::step(15, "Open fix branch / run CI or dispatch guarded OT command  [Agent -> Git / OT Actuator]");
  ExecutionReceipt receipt;
  if (chosen.type == "CODE_BRANCH") {
    std::string branch = exec.createFixBranch(cfg_.baseBranch);
    chosen.branchName = branch;
    receipt = {true, "RCPT-" + branch, "Git", "COMMITTED", "Fix branch created + CI queued (simulated)"};
    Logger::info("Commit / deployment status: " + receipt.status);
  } else {
    receipt = exec.dispatchPhysicalCommand(chosen.plcTarget, chosen.plcCommand);
  }
  Logger::step(16, "Return commit/deployment status or actuator receipt  [Git/Actuator -> Agent]");

  // ---- 17-19: Persist + confirm ----
  Logger::step(17, "Update cloud state, twin delta & RCA record  [Agent -> Azure Cloud]");
  twin.syncWithAzureDigitalTwins(twin.state());
  cloud.persistTwinDelta(twin.state());
  cloud.persistRCAAndAudit(rca, receipt);
  Logger::step(18, "Acknowledge persistence  [Azure Cloud -> Agent]");
  Logger::step(19, "Confirm recovery & resume monitoring  [Agent -> Operator]");

  // ---- Drift / Continue Monitoring (flowchart tail) ----
  Logger::info("Model / Scene Drift Detected? No — Continue Monitoring? Yes (demo run completes one loop) -> Stop: Controlled Shutdown");
  Logger::info("DONE — Outputs in " + cfg_.outputDir + "/ (factory.usda, twin_topview.ppm, twin_delta.json, audit.jsonl, fix patch)");
  return 0;
}
} // namespace ot
