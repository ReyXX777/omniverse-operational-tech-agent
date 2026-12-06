cmake_minimum_required(VERSION 3.16)
project(IndustrialOTDigitalTwin VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Core library - one module per class in the class diagram
add_library(ot_core
  src/common/Logger.cpp
  src/common/Config.cpp
  src/ingestion/IngestionPipeline.cpp
  src/reconstruction/Neural3DReconstructor.cpp
  src/twin/DigitalTwinEngine.cpp
  src/agent/OperatorAgent.cpp
  src/rules/IndustryRuleEngine.cpp
  src/execution/ExecutionAndBranchController.cpp
  src/cloud/CloudStateStore.cpp
  src/rendering/Renderer.cpp
  src/orchestration/Orchestrator.cpp
)
target_include_directories(ot_core PUBLIC include)

add_executable(ot_twin app/main.cpp)
target_link_libraries(ot_twin PRIVATE ot_core)

# Smoke test (no external test framework needed)
add_executable(ot_smoke_test tests/smoke_test.cpp)
target_link_libraries(ot_smoke_test PRIVATE ot_core)

enable_testing()
add_test(NAME smoke COMMAND ot_smoke_test)
