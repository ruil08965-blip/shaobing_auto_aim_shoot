User request: support at most three measured detection boxes; give a low-latency rotation proposal, do not silently tune camera.
1. Reuse current per-track 2D Kalman/confirmation/recovery in a bounded three-track selector.
2. Unique candidate assignment, bounded lifetimes, fresh coordinates only; leave one-target aiming unchanged.
3. Add selection.max_targets=3; keep 1 for comparison.
4. Verify focused multi-target tests plus existing detector suite; inspect supplied video and current camera/display path.
5. Update the three root docs and report evidence/limits.
