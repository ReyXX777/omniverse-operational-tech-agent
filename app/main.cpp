#include "common/Config.h"
#include "common/Logger.h"
#include "orchestration/Orchestrator.h"
#include <iostream>
#include <string>
static void help() {
  std::cout << "Industrial OT Digital Twin — C++\n"
            << "Usage: ot_twin [--scenario live-rca|navigation|fault-training] [--auto-approve] [--max-retries N] [--telemetry PATH] [--config PATH]\n"
            << "Examples:\n"
            << "  ot_twin --scenario live-rca --auto-approve\n"
            << "  ot_twin --scenario navigation --auto-approve\n"
            << "  ot_twin --scenario fault-training --auto-approve\n";
}
int main(int argc, char** argv) {
  ot::Config cfg = ot::Config::loadFromFile("config/factory_config.json");
  ot::TaskType task = ot::TaskType::LiveIncidentRCA;
  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    if (a == "--help" || a == "-h") { help(); return 0; }
    else if (a == "--scenario" && i + 1 < argc) {
      std::string v = argv[++i];
      if (v == "navigation") task = ot::TaskType::Navigation;
      else if (v == "fault-training") task = ot::TaskType::FaultTraining;
      else task = ot::TaskType::LiveIncidentRCA;
    }
    else if (a == "--auto-approve") cfg.autoApprove = true;
    else if (a == "--max-retries" && i + 1 < argc) cfg.maxRetries = std::stoi(argv[++i]);
    else if (a == "--telemetry" && i + 1 < argc) cfg.telemetryPath = argv[++i];
    else if (a == "--config" && i + 1 < argc) cfg = ot::Config::loadFromFile(argv[++i]);
    else { std::cout << "Unknown arg: " << a << "\n"; help(); return 2; }
  }
  ot::Orchestrator orch(cfg);
  return orch.run(task);
}
