# Same-frame LeNet candidate batching benchmark

Recommendation: **default maximum 3 candidates per forward (12 orientation patches), flush partial groups immediately in the current frame.** Keep the existing OpenCV thread configuration. A startup value of 1 remains a useful fallback.

The 400-sample repeat on the actual i7-1360P favors cap 3 over serial 4 for both median and P95 at every tested workload of 2 or more candidates. One candidate uses exactly the same four-patch forward for all caps, with small timing noise. Cap 2 is slightly faster at 8 and 16 candidates, but its 3-candidate median/ P95 regressed against serial in both default-thread runs; cap 3 materially improves that common small workload.

## Primary result: OpenCV 16 threads, milliseconds per candidate workload (one frame)

| Candidates | serial 4 median / P95 | cap 2 (batch 8) median / P95 | cap 3 (batch 12) median / P95 | cap 3 change vs serial, median / P95 |
|---:|---:|---:|---:|---:|
| 1 | 0.124 / 0.169 | 0.125 / 0.167 | 0.124 / 0.164 | -0.5% / -2.9% |
| 2 | 0.235 / 0.313 | 0.182 / 0.252 | 0.185 / 0.250 | -21.6% / -20.0% |
| 3 | 0.335 / 0.454 | 0.344 / 0.490 | 0.244 / 0.345 | -27.1% / -24.0% |
| 8 | 0.934 / 1.307 | 0.752 / 1.040 | 0.791 / 1.039 | -15.3% / -20.5% |
| 16 | 1.844 / 2.561 | 1.421 / 1.923 | 1.486 / 1.990 | -19.4% / -22.3% |
| 64 | 7.664 / 8.909 | 6.064 / 7.170 | 5.706 / 6.951 | -25.5% / -22.0% |

## Method and limits

- Actual repository `lenet.onnx` and `label.txt`; Release C++17 (`-O3 -DNDEBUG`), system OpenCV 4.5.4 libraries explicitly linked and loaded from `/usr/lib/x86_64-linux-gnu`. Backend OPENCV, target CPU, OpenCL disabled only inside the benchmark.
- 51 fixture candidates: 17 rotations each of repository `docs/digit_3.png` and the two existing native digit crops used in the older deskew benchmark. White foreground threshold and closing match Detector defaults. Each workload cycles through these masks; this is a classifier microbenchmark, not live camera timing.
- Timed path copies current deskew arithmetic: candidate geometry check, four 20x28 warps padded to 28x28, blob construction, setInput, forward, cloned outputs and winning label/orientation decode. It excludes detector candidate extraction, `Armor` string formatting/corner-result assignment, PnP, DDS and display. All patches in a call belong to candidates already available in one frame; there is no camera-frame accumulation or temporal smoothing.
- One persistent network per candidate cap 1/2/3. Group sizes shrink for remainders (no padding). Cap 2 at 3 candidates alternates network batch 8 and 4; cap 3 at 8/16/64 also exercises remainder shape changes.
- 30 warmup frames for every method/workload; deterministic randomized method order for each paired frame, identical candidate offsets. Default 16 threads: 200 samples then 400 samples per workload/method. Sensitivity: 1 thread 400 samples. No process-wide settings were changed in production.
- Live autoaim was running throughout (`ros2 launch` PID 10653, component container PID 10691, approximately 219–257% CPU in snapshots); never stopped. Benchmarks ran at nice 10 with existing CPU affinity. Root may have performed short builds concurrently. Treat all numbers as concurrent-load measurements; no end-to-end latency guarantee.
- The 1 thread run showed generally small median changes, ranging from -3.4% to +1.4% for cap 3 versus serial 4. Default 16 threads is therefore the relevant result for existing production settings; these findings do not justify a global thread-setting change.

## Equivalence

Across each run, 115,056 raw float values were compared against serial 4 across 17 mixed candidate offsets per workload. Maximum raw output difference **0**; maximum confidence difference **0**; label and winning orientation mismatches **0**. Thus the requested 1e-5 bound passed for the tested inputs and every dynamic remainder shape.

## Reproduce

```bash
python3 log/verification/same-frame-batch/benchmark/build.py
LD_LIBRARY_PATH=/usr/lib/x86_64-linux-gnu nice -n 10 log/verification/same-frame-batch/benchmark/benchmark /home/z/桌面/shaobing/shao-bing-zimiao 16 400
```

Artifacts: `benchmark.cpp`, `build.py`, `threads16-run1.jsonl`, `threads16-run2.jsonl`, `threads1-run1.jsonl`, `summary.json`, `environment.json` (CPU/process snapshot, dynamic library resolution, model and source artifact hashes). All writes were restricted to this benchmark directory.
