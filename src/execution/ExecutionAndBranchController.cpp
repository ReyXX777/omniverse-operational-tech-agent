#include "execution/ExecutionAndBranchController.h"
#include "common/Logger.h"
#include <fstream>
#include <chrono>
namespace ot {
std::string ExecutionAndBranchController::createFixBranch(const std::string& baseBranch) {
  auto ts = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
  activeBranch_ = "fix/INC-0001-" + std::to_string(ts);
  // Patch file that the branch would contain (demo: written to output dir)
  std::ofstream out(cfg_.outputDir + "/fix_INC-0001.patch");
  out << "# Fix branch: " << activeBranch_ << " (base: " << baseBranch << ")\n"
      << "# Thermal derating: RobotArm_02 SPEED cap 0.2 when temp > 80C\n"
      << "# Vibration alarm: threshold " << cfg_.vibrationLimit << " mm/s\n"
      << "# CI: run twin validation before merge\n";
  Logger::info("Created fix branch: " + activeBranch_ + " (base " + baseBranch + ") + patch file");
  return activeBranch_;
}
ExecutionReceipt ExecutionAndBranchController::dispatchPhysicalCommand(const std::string& plcTarget, const std::string& cmd) {
  ExecutionReceipt r; r.target = plcTarget; r.receiptId = "RCPT-" + plcTarget + "-001";
  // Guarded OT command: three gates — validation passed, human approved, no interlock override
  if (!validationPassed_) { r.success = false; r.status = "REJECTED"; r.message = "Validation not passed — refusing OT dispatch"; Logger::error(r.message); return r; }
  if (!approved_) { r.success = false; r.status = "REJECTED"; r.message = "Human approval missing — refusing OT dispatch"; Logger::error(r.message); return r; }
  if (cmd.find("OVERRIDE_INTERLOCK") != std::string::npos) { r.success = false; r.status = "REJECTED"; r.message = "Interlock override refused"; Logger::error(r.message); return r; }
  r.success = true; r.status = "DISPATCHED"; r.message = "Guarded OT command dispatched to " + plcTarget + ": " + cmd + " (actuator receipt simulated)";
  Logger::info(r.message);
  return r;
}
bool ExecutionAndBranchController::rollback(const std::string& targetState) {
  Logger::warn("Rollback to safe state: " + targetState + " — active branch restored to " + cfg_.baseBranch);
  activeBranch_ = cfg_.baseBranch;
  return true;
}
} // namespace ot
