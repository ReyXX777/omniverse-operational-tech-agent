#pragma once
#include "common/Types.h"
#include "common/Config.h"
namespace ot {
// Class-diagram: ExecutionAndBranchController
class ExecutionAndBranchController {
 public:
  explicit ExecutionAndBranchController(const Config& cfg) : cfg_(cfg) {}
  std::string activeBranch() const { return activeBranch_; }
  std::string createFixBranch(const std::string& baseBranch);
  ExecutionReceipt dispatchPhysicalCommand(const std::string& plcTarget, const std::string& cmd);
  bool rollback(const std::string& targetState);
  void setApproved(bool v) { approved_ = v; }
  void setValidationPassed(bool v) { validationPassed_ = v; }
 private:
  Config cfg_;
  std::string activeBranch_ = "main";
  bool approved_ = false;
  bool validationPassed_ = false;
};
} // namespace ot
