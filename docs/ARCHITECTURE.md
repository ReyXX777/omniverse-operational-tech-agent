# Architecture — Diagram → Code Mapping

## 1. Class diagram → files

| Diagram class | Header | Implementation | Key members (as in diagram) |
|---|---|---|---|
| IngestionPipeline | include/ingestion/IngestionPipeline.h | src/ingestion/IngestionPipeline.cpp | datasetVersion, captureMultiViewAndCAD(), ingestLiveTelemetry(), cleanAndSanitize(), quarantineBadData() |
| Neural3DReconstructor | include/reconstruction/Neural3DReconstructor.h | src/reconstruction/Neural3DReconstructor.cpp | modelVersion, reconstructScene(), exportOpenUSD(), buildSimReadyAssets() |
| DigitalTwinEngine | include/twin/DigitalTwinEngine.h | src/twin/DigitalTwinEngine.cpp | sceneId, syncWithAzureDigitalTwins(), stepPhysicsAndSensors(), checkCollisionsAndClearance() |
| OperatorAgent | include/agent/OperatorAgent.h | src/agent/OperatorAgent.cpp | incidentId, diagnoseRootCause(), proposeAction(), requestHumanApproval() |
| IndustryRuleEngine | include/rules/IndustryRuleEngine.h | src/rules/IndustryRuleEngine.cpp | standardProfile, evaluateConstraints() |
| ExecutionAndBranchController | include/execution/ExecutionAndBranchController.h | src/execution/ExecutionAndBranchController.cpp | activeBranch, createFixBranch(), dispatchPhysicalCommand(), rollback() |
| CloudStateStore | include/cloud/CloudStateStore.h | src/cloud/CloudStateStore.cpp | persistTwinDelta(), persistRCAAndAudit(), fetchHistoricalFaults() |
| Renderer / UsdExporter | include/rendering/Renderer.h | src/rendering/Renderer.cpp | IRenderer, ConsoleRenderer, SoftwareRenderer, UsdExporter |

Associations in the class diagram are preserved as calls:
- Ingestion → Reconstructor: `clean dataset_vX`
- Reconstructor → Twin: `OpenUSD / SimReady assets`
- Ingestion → Agent: `live OT telemetry`
- Twin → Agent: `simulation & collision telemetry`
- Agent → RuleEngine: `Validate candidate`
- RuleEngine → Twin: `simulate validated fix`
- Agent → Execution: `approved fix`
- Execution → Cloud: `execution receipt`
- Cloud → Agent: `historical context` / `RCA & twin updates`

## 2. Sequence diagram (21 steps) → Orchestrator

`Orchestrator::runLiveIncident()` logs each step with its number:

01 Stream live OT telemetry, scans & updated CAD
02 Clean data, run 3D reconstruction & update SimReady USD scene (self-loop on Reconstructor)
03 Trigger fault / production-down alert + live metrics
04 Query historical faults & expected baselines
05 Return fault history & standards
06 Query spatial context & run root-cause checks
07 Return localized asset state & dependencies
08 Run Industry Rule Engine & rank candidate fixes (self-loop on Agent)
09 Simulate candidate fix in Omniverse (physics, clearance, interlocks)
10 Return validation pass/fail & safety metrics
[alt] 11 Refine candidate fix & re-simulate (Validation Failed & Retries Remaining)
12 Return updated validation result
[alt] 13 Present RCA, simulation proof & proposed fix (Validation Passed)
14 Approve rollout
15 Open fix branch / run CI or dispatch guarded OT command
16 Return commit / deployment status or actuator receipt
17 Update cloud state, twin delta & RCA record
18 Acknowledge persistence
19 Confirm recovery & resume monitoring
[alt — Retries Exhausted or Rejected] 20 Record unresolved incident & escalation state
21 Escalate & hold system in safe state

## 3. Flowchart → Orchestrator::run()

Start → Ingest → Clean → Data Quality Valid? (No → Log anomaly & re-capture / Retries Left?) → Neural 3D Reconstruction → Assemble OpenUSD & SimReady → Sync Twin → Task Type? (Navigation / Fault Training / Live Incident-RCA) → RCA → Industry Engine → Validate in Twin → Validation & Safety Passed? (No → Fix Iterations < Max? → back to RCA) → Requires Human / Safety Sign-off? (Rejected → back to RCA, Approved → Apply Fix) → Update Cloud → Model / Scene Drift Detected? (Yes → back to Reconstruction) → Continue Monitoring? (Yes → back to Ingest) → Stop: Controlled Shutdown. Escalation path: Fix Iterations exhausted → Escalate to Engineer & Enter Safe Stop.

## 4. Renderer plug-in point

`IRenderer::render(scene, twinState)` is the seam. Today:
- `ConsoleRenderer` prints an ASCII top-down view.
- `SoftwareRenderer` writes a PPM image (no GPU).
To use a real renderer, implement `IRenderer` with OpenGL / Vulkan / USD Hydra / Omniverse RTX and register it in `Orchestrator`. No other code changes.
To use real OpenUSD, replace `UsdExporter::toUsda()` body with `pxr::UsdStage::CreateNew()` — the text format produced today is valid `.usda` and round-trips.
