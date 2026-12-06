#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace ot {

struct Vec3 {
  double x = 0, y = 0, z = 0;
  double distanceTo(const Vec3& o) const {
    double dx = x - o.x, dy = y - o.y, dz = z - o.z;
    return std::sqrt(dx*dx + dy*dy + dz*dz);
  }
};

struct Mesh {
  std::string name;
  std::vector<Vec3> vertices;
  std::vector<std::array<int,3>> faces;
  Vec3 boundsMin, boundsMax;
};

struct RadianceField {
  std::string modelVersion;
  double quality = 0; // 0..1
  int voxelCount = 0;
};

struct MeshAndRadianceField {
  Mesh mesh;
  RadianceField field;
};

struct USDScene {
  std::string path;
  std::string usdaText;
  std::vector<std::string> prims;
};

struct SimReadyCatalog {
  std::vector<std::string> assets;
  std::string catalogPath;
};

struct TelemetrySample {
  std::string assetId;
  double timestamp = 0;
  double temperature = 0; // C
  double vibration = 0;   // mm/s
  double speed = 0;       // m/s
  double current = 0;     // A
  bool faultFlag = false;
  std::string raw;
};

struct TwinState {
  std::string sceneId;
  std::map<std::string, TelemetrySample> assets; // latest per asset
  std::map<std::string, Vec3> positions;
  double simTime = 0;
};

struct SafetyReport {
  bool passed = true;
  std::vector<std::string> violations;
  double minClearance = 999;
  double riskScore = 0; // 0..1
};

struct SimulationResult {
  bool success = false;
  double dt = 0;
  TwinState state;
  SafetyReport safety;
};

struct FaultRecord {
  std::string assetId;
  std::string faultCode;
  std::string description;
  double timestamp = 0;
  std::string severity; // LOW / MEDIUM / HIGH / CRITICAL
};

struct FaultHistory {
  std::vector<FaultRecord> records;
};

struct RCReport {
  std::string incidentId;
  std::string assetId;
  std::string rootCause;
  std::string evidence;
  double confidence = 0;
  std::vector<std::string> dependencies;
};

struct ActionCandidate {
  std::string id;
  std::string description;
  std::string type; // OT_ACTION or CODE_BRANCH
  double riskScore = 0;
  double expectedBenefit = 0;
  int priority = 0; // 1 = best
  std::string branchName;
  std::string plcCommand;
  std::string plcTarget;
};

struct ComplianceResult {
  bool compliant = false;
  std::vector<std::string> violations;
  std::string standardProfile;
};

struct ExecutionReceipt {
  bool success = false;
  std::string receiptId;
  std::string target;
  std::string status; // COMMITTED / DISPATCHED / REJECTED / ROLLED_BACK
  std::string message;
};

enum class TaskType { Navigation, FaultTraining, LiveIncidentRCA };

inline const char* toString(TaskType t) {
  switch (t) {
    case TaskType::Navigation: return "Navigation";
    case TaskType::FaultTraining: return "FaultTraining";
    case TaskType::LiveIncidentRCA: return "LiveIncident/RCA";
  }
  return "Unknown";
}

} // namespace ot
