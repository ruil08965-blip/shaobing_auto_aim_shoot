# Angle rescue and 0.75 threshold

User requested lowering classifier threshold to0.75 and implementing the approved bounded same-frame angle-rescue approach. Aim at first usable image, without delayed frame batching. Runtime scope for this step: moment-based small-patch de-shear and constrained local fragment repair, max2 rescue candidates and one extra inference batch, only after zero primary accepted detections. Keep classifier architecture and current trained model, primary geometry and target-selection behavior. Model retraining needs a separately curated real-camera dataset and is not part of the runtime implementation.

- [x] Back up relevant files and record unaffected hashes.
- [x] Add and observe regression failures for fragment rescue, missing-frame state, bounded batch and baseline equivalence.
- [x] Add classifier rescue API, detector bounded scheduling/local grouping, startup switches and threshold0.75.
- [x] Build and run detector tests, compare primary/rescue performance and outputs on controlled positive/negative fixtures.
- [x] Synchronize three existing root documents and record limits; no hardware auto-launch.
