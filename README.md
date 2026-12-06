# Industrial OT Digital Twin — C++ (Libraries / Renderers)


- **Sequence ** — `src/orchestration/Orchestrator.cpp` logs `[01] … [21]` in the exact order.
- **Flow** — `Orchestrator::run()` follows: Ingest → Clean → Data-Quality? → Neural 3D Reconstruction → Assemble OpenUSD / SimReady → Sync Twin → Task Type (Navigation / Fault Training / Live Incident-RCA) → RCA → Industry Rule Engine → Validate in Twin → Validation? → Fix Iterations < Max? → Human / Safety Sign-off? → Apply Fix → Update Cloud → Drift? → Continue Monitoring? → Stop.
- **Class** — one header + cpp per class, with the exact public members from the diagram (see `docs/ARCHITECTURE.md`).

## Tech stack — C++ (using C++ libraries / renderers)

| Layer | C++ choice in this repo |
|---|---|
| Language / build | C++17, CMake 3.16+, STL only — no external dependency to install |
| 3D / USD | `Neural3DReconstructor::exportOpenUSD()` writes real `.usda` (OpenUSD ASCII). Drop-in point for `pxr::usd` / `UsdStage` — see `include/rendering/Renderer.h` |
| Renderer | `IRenderer` abstraction. `ConsoleRenderer` + `SoftwareRenderer` (writes a `.ppm` top-down twin view, no GPU needed). Drop-in point for OpenGL / Vulkan / USD Hydra / Omniverse RTX — implement `IRenderer` |
| Digital Twin / Cloud | `DigitalTwinEngine::syncWithAzureDigitalTwins()` + `CloudStateStore` — file-backed JSONL audit store today, REST-ready adapter interface for Azure Digital Twins / Omniverse Nucleus |
| OT / PLC | `ExecutionAndBranchController::dispatchPhysicalCommand()` — guarded OT command with interlock check + receipt + rollback |
| Git / CI | `createFixBranch()` — branch-name + patch-file generator. Hook to `libgit2` / `git` CLI in production |

> This repo is intentionally dependency free so it builds anywhere. The interfaces are placed exactly where the C++ libraries plug in — you do not need to restructure to add OpenUSD / Omniverse / Azure SDKs.

## Quick start

```bash
# Linux / macOS
./scripts/build.sh
./scripts/run.sh
# or manually:
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/ot_twin --scenario live-rca --auto-approve
```

```powershell
# Windows (PowerShell)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\build\Release\ot_twin.exe --scenario live-rca --auto-approve
```

## Run modes

```bash
./build/ot_twin --scenario live-rca      # Live Incident / RCA (default, sequence 1-21)
./build/ot_twin --scenario navigation    # Navigation task branch
./build/ot_twin --scenario fault-training # Fault-training task branch
./build/ot_twin --scenario live-rca --auto-approve --max-retries 3
./build/ot_twin --scenario live-rca --telemetry data/telemetry_sample.csv
./build/ot_twin --help
```

Interactive mode (no `--auto-approve`): the agent pauses at Human Approval and asks `Approve rollout? [y/N]`.

## What a run does

1. Ingests `data/telemetry_sample.csv` + `data/cad_sample.json` (captures, CAD, PLC/Azure telemetry)
2. Cleans / quarantines bad samples, validates data quality (with retry)
3. Reconstructs factory floor mesh → exports `data/output/factory.usda` + `data/output/twin_topview.ppm`
4. Syncs twin, runs RCA on the fault, checks industry rules, validates candidate fixes in the twin (physics + clearance + interlocks)
5. On pass + approval: creates fix branch `fix/<incident>-<ts>` + patch file, dispatches guarded OT command, persists twin delta + RCA audit to `data/output/`
6. On retries exhausted / rejected: records unresolved incident, escalates, holds system in safe state

## Outputs

```
data/output/
  factory.usda          # OpenUSD scene (open in usdview / Omniverse)
  twin_topview.ppm      # SoftwareRenderer top-down view
  twin_delta.json       # Last twin delta
  audit.jsonl           # RCA + execution receipts (append-only)
  fix_<incident>.patch  # Generated fix-branch patch
```

## Project layout

```
include/  headers — one per class-diagram box
src/      implementations
app/      main.cpp — CLI
tests/    smoke_test.cpp
data/     sample telemetry + CAD
config/   factory_config.json
docs/     ARCHITECTURE.md — diagram → code mapping
scripts/  build.sh / run.sh
```

## Safety note

No real PLC is ever driven by this demo. `dispatchPhysicalCommand()` is a guarded simulation: it refuses to dispatch unless validation passed AND human approval was given AND the interlock check passed. Wire it to a real OT gateway only behind the same three gates.
