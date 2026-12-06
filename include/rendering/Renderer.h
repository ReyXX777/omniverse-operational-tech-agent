#pragma once
#include "common/Types.h"
#include "common/Config.h"
namespace ot {
// Renderer seam — implement IRenderer with OpenGL / Vulkan / USD Hydra / Omniverse RTX.
// Demo provides ConsoleRenderer + SoftwareRenderer (PPM, no GPU).
class IRenderer {
 public:
  virtual ~IRenderer() = default;
  virtual void render(const USDScene& scene, const TwinState& state) = 0;
};
class ConsoleRenderer : public IRenderer {
 public:
  void render(const USDScene& scene, const TwinState& state) override;
};
class SoftwareRenderer : public IRenderer {
 public:
  explicit SoftwareRenderer(const Config& cfg) : cfg_(cfg) {}
  void render(const USDScene& scene, const TwinState& state) override;
 private:
  Config cfg_;
};
struct UsdExporter {
  static std::string toUsda(const MeshAndRadianceField& scene);
  static bool writeFile(const std::string& path, const std::string& usda);
};
} // namespace ot
