#pragma once
#include "common/Config.h"
#include "common/Types.h"
namespace ot {
class Orchestrator {
 public:
  explicit Orchestrator(const Config& cfg) : cfg_(cfg) {}
  int run(TaskType task); // flowchart entry point
 private:
  int runLiveIncident();  // sequence 01..21
  int runNavigationOrTraining(TaskType task);
  Config cfg_;
};
} // namespace ot
