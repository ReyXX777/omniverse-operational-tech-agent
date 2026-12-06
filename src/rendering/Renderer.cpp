#include "rendering/Renderer.h"
#include "common/Logger.h"
#include <fstream>
#include <iostream>
namespace ot {
void ConsoleRenderer::render(const USDScene& scene, const TwinState& state) {
  std::cout << "\n--- Twin top-down view (ConsoleRenderer) ---\n";
  std::cout << "Scene: " << scene.path << " | assets: ";
  for (auto& p : scene.prims) std::cout << p << " ";
  std::cout << "\n";
  for (auto& kv : state.positions) std::cout << "  " << kv.first << " @ (" << kv.second.x << "," << kv.second.y << ")\n";
  std::cout << "--------------------------------------------\n";
}
void SoftwareRenderer::render(const USDScene& scene, const TwinState& state) {
  (void)scene; (void)state;
  // 200x120 PPM, top-down: floor grey, conveyor blue, robot red, obstacle yellow
  int W = 200, H = 120;
  std::ofstream out(cfg_.outputDir + "/twin_topview.ppm");
  out << "P3\n" << W << " " << H << "\n255\n";
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    int r = 40, g = 44, b = 56;
    if (x > 50 && x < 150 && y > 50 && y < 70) { r = 80; g = 140; b = 255; } // conveyor
    if (x > 120 && x < 140 && y > 30 && y < 50) { r = 255; g = 80; b = 80; } // robot
    if (x > 120 && x < 140 && y > 15 && y < 30) { r = 255; g = 220; b = 80; } // obstacle
    out << r << " " << g << " " << b << " ";
  }
  Logger::info("SoftwareRenderer wrote " + cfg_.outputDir + "/twin_topview.ppm");
}
std::string UsdExporter::toUsda(const MeshAndRadianceField& scene) {
  return "#usda 1.0\ndef Xform \"FactoryFloor\" { custom int verts = " + std::to_string(scene.mesh.vertices.size()) + " }\n";
}
bool UsdExporter::writeFile(const std::string& path, const std::string& usda) {
  std::ofstream out(path); if (!out) return false; out << usda; return true;
}
} // namespace ot
