# Actual production Detector integration benchmark

The installed updated `libarmor_detector.so` produces identical detections with candidate caps 1 and 3 on all six offline test scenes. Cap 3 reduces measured Detector time for the multi-candidate scenes. The single-candidate path has a small timing difference (+0.041 ms median, +0.008 ms P95); both settings perform the same four-patch inference there.

| Offline 1440×1080 scene | Classifier candidates / accepted | Cap 1 median / P95 ms | Cap 3 median / P95 ms | Change median / P95 |
|---|---:|---:|---:|---:|
| digits0_noise0 | 0 / 0 | 2.432 / 4.186 | 2.368 / 3.968 | -2.6% / -5.2% |
| digits1_noise0 | 1 / 1 | 2.320 / 2.956 | 2.361 / 2.963 | +1.8% / +0.3% |
| digits3_noise0 | 3 / 3 | 2.699 / 3.529 | 2.561 / 3.353 | -5.1% / -5.0% |
| digits1_noise8 | 9 / 1 | 3.424 / 4.478 | 3.186 / 4.109 | -7.0% / -8.2% |
| digits3_noise16 | 19 / 3 | 5.016 / 6.786 | 4.722 / 6.308 | -5.9% / -7.0% |
| digits8_noise0 | 8 / 8 | 3.860 / 5.076 | 3.697 / 4.552 | -4.2% / -10.3% |

This covers the actual `Detector::detect` pipeline: preprocess, connected components, contours, deskew classifier, and filtering. It excludes the camera, PnP, template registration, tracking/selection, ROS image transport and display. These are offline test scenes, not camera-to-output measurements.

The executable links the freshly built installed shared library with source headers and production compile flags. It constructs two independent Detectors, with actual `NumberClassifier(model, label, .85, {"negative"}, 1 or 3)` constructors. OpenCV 4.5.4 system libraries, CPU backend defaults, 16 threads, no OpenCL. No template matcher is installed in either Detector.

Each method received 10 warmup frames per scene, then 100 timed samples. Method order is randomized within each paired sample (seed 170012). Scenes use the repository digit fixture, resized to 110×178, at several rotations; geometric hollow rectangles supply 8/16 noise components. Accepted outputs and debug records are compared after each pair. Priority nice 10; live autoaim remained running throughout under the original launch PID 10653 / detector container PID 10691. Root confirmed its restart to activate the compiled code occurred after this benchmark completed; the environment snapshot records the replacement PIDs. This benchmark agent performed no process control or production edits.

Equivalence passed for all six scenes across 5,600 accepted/debug confidence comparisons and 6,400 accepted corner-point comparisons. Maximum confidence difference, corner distance and chosen-patch pixel difference are all **0**. Accepted counts, labels, quarter turns, pose validity, debug classifications and rejection reasons also match exactly. All accepted outputs have fresh valid corner flags. Both caps immediately return zero accepted/debug candidates after a populated scene is followed by an empty scene.

The multi-candidate Detector improvement is approximately 4–7% for the tested medians and 5–10% for P95. This is smaller than the classifier-only improvement because full-frame preprocessing/connected components occupy most of these test-scene runtimes. No idle-system or live-camera latency guarantee is implied.

Reproduce from the repository root:

```bash
source scripts/env_auto_aim.bash
export LD_LIBRARY_PATH="/usr/lib/x86_64-linux-gnu:$LD_LIBRARY_PATH"
python3 log/verification/same-frame-batch/benchmark/build_detector.py
nice -n 10 log/verification/same-frame-batch/benchmark/detector_benchmark /home/z/桌面/shaobing/shao-bing-zimiao 100
```

Artifacts: `detector_benchmark.cpp`, `build_detector.py`, `detector-run1.jsonl`, `detector_samples.csv`, `detector_summary.json`, `detector_environment.json`. The environment artifact records the exact installed library hash, source hashes, runtime library resolution and the post-benchmark process snapshot.
