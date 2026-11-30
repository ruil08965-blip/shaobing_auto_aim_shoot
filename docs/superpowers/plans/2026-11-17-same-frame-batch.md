# Same-frame low-latency classification implementation plan

> **For agentic workers:** Use superpowers:executing-plans; implement in the user's existing dirty workspace without resetting or committing unrelated changes.

**Goal:** Batch small digit candidates from one image without waiting for another image or introducing temporal smoothing.

**Architecture:** The detector builds frame-local candidates, classifies bounded chunks of at most three candidates (four orientations each), then applies the existing filters, semantic corner rules, association and PnP. A single-candidate API remains available. Existing latest-only queues and lightweight historical association are retained.

**Tech Stack:** ROS 2 Humble, C++17, system OpenCV 4.5.4 DNN, existing LeNet model and GoogleTest.

**Spec:** User-approved discussion in this chat: current frame immediately; same-frame small-image batching; historical state only assists association; low latency takes precedence over smoothing.

## Global constraints

- No waiting for two/three camera frames, image averaging, old/predicted green boxes or temporal corner smoothing.
- Original 1440x1080 acquisition; 1280x720 preview capped at75FPS; detection uncapped.
- Preserve 0.85 confidence,64 coarse candidates, up to three independently confirmed outputs and BL/TL/TR/BR semantics.
- Preserve original coordinates, optional registration/compatibility mode, diagnostics and current-frame PnP measurements.
- Bound candidate batch size to1..3, flush incomplete batches synchronously and retain no frame data between calls.
- Back up task files; build in existing cache paths; no broad dependency/environment changes or git cleanup.

## Review focus

- Invalid candidates must not shift model output rows onto another candidate.
- A remainder of one/two candidates must run now, even on the first or only frame.
- A subsequent empty/moving frame must not return stale corners.
- ROI origins, deskew directions, ignored labels and optional registration must retain their old meaning.
- Batch throughput must not be presented as physical end-to-end latency or jitter removal.

## Task1: frame-local classifier and detector integration

Files: `number_classifier.hpp/.cpp`, `armor_detector.cpp`, `armor_detector_node.cpp`, detector YAML, `test_detector.cpp`.

- [x] Add tests for batched/serial agreement across1/2/3 limits, remainders, invalid inputs, origins and both deskew modes; observe missing API failure.
- [x] Add `classifyBatch(std::vector<Armor>&, const std::vector<cv::Point>&)` and a constructor argument selecting1..3 candidates. Share implementation with the existing single-candidate API.
- [x] Integrate frame-local detection preparation and batched classification; retain per-candidate processing order/counters.
- [x] Add a read-only startup `classifier_batch_size` parameter with bounds1..3.
- [x] Prove current-frame movement/empty-frame behavior, semantic corners and three-target output through detector and existing selector tests.
- [x] Build armor_detector/rm_bringup and run the detector package suite. Compare bounded batch sizes with the actual model on this machine; choose a measured non-regressing default.

## Task2: documentation and activation

Files: root `README.md`, `read.md`, `CHANGELOG.md`; evidence under `log/verification/same-frame-batch/`.

- [x] Document same-frame batching, chosen size, no accumulation/smoothing and unchanged startup commands.
- [x] Review exact changes against the backup, not the unrelated dirty git baseline.
- [x] If an autoaim launch is running, restart that exact launch with its observed arguments after the build; preserve a single viewer and verify parameters/timing without moving hardware.
- [x] Record measured boundaries: computation timing is not exposure-to-display latency, and recognition/jitter effects still require real-scene comparison.

## Execution record

- Backup and exact pre-task hashes: `log/verification/same-frame-batch/backup.json`.
- RED: new API/constructor absent in recorded `red-build.log`; warning-only test issue corrected before recording the missing-feature failure.
- GREEN: both packages built; all13 detector CTest targets and134 GTests passed (`build.log`, `tests.log`).
- Independent source review: no critical/important findings. Exact task patch is regenerated from the backup.
- Microbenchmark and actual installed Detector benchmark use paired measurements and show identical outputs; reports are in `benchmark/`.
- Original single launch restarted with identical arguments; current detector parameters read back separately. Camera-dependent live check unavailable because SDK and USB enumeration find no camera (`live-check.log`, `live-launch.log`); this is recorded as unavailable, not passing.
- No geometric denoising or temporal smoothing was introduced; this change reduces same-frame classification overhead and does not claim jitter removal.
