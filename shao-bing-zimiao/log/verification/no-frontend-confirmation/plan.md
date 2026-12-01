# Frontend first-frame admission

User-approved scope: remove two-observation and 40 ms frontend confirmation; retain all single-frame screening strength, association, Kalman, geometry/PnP, rendering and max-three outputs.

- [x] Back up source/config/tests/docs; run existing selector tests.
- [x] Add regression cases for immediate original-coordinate first outputs, three targets, duplicate suppression, lost/invalid-context restart and motion association. Observe failure first.
- [x] Default SingleTargetOptions and active selection YAML to one observation, zero duration; validate zero duration/one observation. Include new-track return values in MultiTargetSelector output. Keep optional non-default temporal settings for compatibility.
- [x] Update existing temporal-specific tests to request that policy explicitly; exercise default policy directly elsewhere.
- [x] Build armor_detector and rm_bringup; run detection package CTest, check active YAML thresholds and protected hashes. Synchronize existing three root documents.

Execution: edit the user-selected dirty VS workspace in place with exact-file backup. Do not create a clean worktree that would omit existing uncommitted features; do not commit unrelated work or launch hardware.
