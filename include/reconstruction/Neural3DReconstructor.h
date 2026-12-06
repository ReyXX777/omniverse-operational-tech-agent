#pragma once
#include "common/Types.h"
#include "common/Config.h"
namespace ot {
// Class-diagram: Neural3DReconstructor
class Neural3DReconstructor {
 public:
  explicit Neural3DReconstructor(const Config& cfg) : cfg_(cfg) {}
  std::string modelVersion() const { return cfg_.modelVersion; }
  MeshAndRadianceField reconstructScene(const std::vector<TelemetrySample>& dataset);
  USDScene exportOpenUSD(const MeshAndRadianceField& scene);
  SimReadyCatalog buildSimReadyAssets(const USDScene& usd);
 private:
  Config cfg_;
};
} // namespace ot
