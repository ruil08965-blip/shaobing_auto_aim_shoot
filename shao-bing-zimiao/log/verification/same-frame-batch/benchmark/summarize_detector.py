import datetime,hashlib,json,pathlib,subprocess
root=pathlib.Path('/home/z/桌面/shaobing/shao-bing-zimiao')
base=root/'log/verification/same-frame-batch/benchmark'
run=[json.loads(line) for line in (base/'detector-run1.jsonl').read_text().splitlines()]
metadata={'recorded_at':datetime.datetime.now().astimezone().isoformat(),
          'production_library':str((root/'install/armor_detector/lib/libarmor_detector.so').resolve()),
          'production_library_sha256':hashlib.sha256((root/'install/armor_detector/lib/libarmor_detector.so').read_bytes()).hexdigest(),
          'system_libraries':subprocess.check_output(['ldd',str(base/'detector_benchmark')],text=True),
          'live_autoaim_snapshot_after_benchmark':subprocess.run(['ps','-p','23652,23685,23689','-o','pid,pcpu,pmem,etimes,cmd'],text=True,stdout=subprocess.PIPE,check=False).stdout,
          'loadavg_after_benchmark':pathlib.Path('/proc/loadavg').read_text().strip(),
          'runtime_capture_boundary':'Timing completed with original launch10653/container10691. Root confirmed restart to launch23652/container23685 occurred after benchmark completion message, for activating compiled code. This agent performed no process control.',
          'priority':'nice 10','production_process_control_performed_by_this_agent':False,
          'source_sha256':{str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in [root/'JF_vision/rm_auto_aim/armor_detector/src/number_classifier.cpp',root/'JF_vision/rm_auto_aim/armor_detector/src/armor_detector.cpp',base/'detector_benchmark.cpp',base/'build_detector.py']}}
(base/'detector_environment.json').write_text(json.dumps(metadata,indent=2,ensure_ascii=False)+'\n')
(base/'detector_summary.json').write_text(json.dumps(run,indent=2)+'\n')
table={}
for item in run:
 if item['type']=='timing':table.setdefault(item['scene'],{})[item['candidate_cap']]=item
lines=['# Actual production Detector integration benchmark','',
 'The installed updated `libarmor_detector.so` produces identical detections with candidate caps 1 and 3 on all six offline test scenes. Cap 3 reduces measured Detector time for the multi-candidate scenes. The single-candidate path has a small timing difference (+0.041 ms median, +0.008 ms P95); both settings perform the same four-patch inference there.','',
 '| Offline 1440×1080 scene | Classifier candidates / accepted | Cap 1 median / P95 ms | Cap 3 median / P95 ms | Change median / P95 |',
 '|---|---:|---:|---:|---:|']
for name,m in table.items():
 a,b=m[1],m[3]
 lines.append(f"| {name} | {a['classified_input_candidates']} / {a['accepted']} | {a['p50_ms']:.3f} / {a['p95_ms']:.3f} | {b['p50_ms']:.3f} / {b['p95_ms']:.3f} | {(b['p50_ms']/a['p50_ms']-1)*100:+.1f}% / {(b['p95_ms']/a['p95_ms']-1)*100:+.1f}% |")
eq=[i for i in run if i['type']=='equivalence']
lines+=['',
 'This covers the actual `Detector::detect` pipeline: preprocess, connected components, contours, deskew classifier, and filtering. It excludes the camera, PnP, template registration, tracking/selection, ROS image transport and display. These are offline test scenes, not camera-to-output measurements.','',
 'The executable links the freshly built installed shared library with source headers and production compile flags. It constructs two independent Detectors, with actual `NumberClassifier(model, label, .85, {"negative"}, 1 or 3)` constructors. OpenCV 4.5.4 system libraries, CPU backend defaults, 16 threads, no OpenCL. No template matcher is installed in either Detector.','',
 'Each method received 10 warmup frames per scene, then 100 timed samples. Method order is randomized within each paired sample (seed 170012). Scenes use the repository digit fixture, resized to 110×178, at several rotations; geometric hollow rectangles supply 8/16 noise components. Accepted outputs and debug records are compared after each pair. Priority nice 10; live autoaim remained running throughout under the original launch PID 10653 / detector container PID 10691. Root confirmed its restart to activate the compiled code occurred after this benchmark completed; the environment snapshot records the replacement PIDs. This benchmark agent performed no process control or production edits.','',
 f"Equivalence passed for all six scenes across {sum(i['confidence_values_compared'] for i in eq):,} accepted/debug confidence comparisons and {sum(i['accepted_corner_points_compared'] for i in eq):,} accepted corner-point comparisons. Maximum confidence difference, corner distance and chosen-patch pixel difference are all **0**. Accepted counts, labels, quarter turns, pose validity, debug classifications and rejection reasons also match exactly. All accepted outputs have fresh valid corner flags. Both caps immediately return zero accepted/debug candidates after a populated scene is followed by an empty scene.",
 '',
 'The multi-candidate Detector improvement is approximately 4–7% for the tested medians and 5–10% for P95. This is smaller than the classifier-only improvement because full-frame preprocessing/connected components occupy most of these test-scene runtimes. No idle-system or live-camera latency guarantee is implied.','',
 'Reproduce from the repository root:','',
 '```bash','source scripts/env_auto_aim.bash','export LD_LIBRARY_PATH="/usr/lib/x86_64-linux-gnu:$LD_LIBRARY_PATH"','python3 log/verification/same-frame-batch/benchmark/build_detector.py','nice -n 10 log/verification/same-frame-batch/benchmark/detector_benchmark /home/z/桌面/shaobing/shao-bing-zimiao 100','```','',
 'Artifacts: `detector_benchmark.cpp`, `build_detector.py`, `detector-run1.jsonl`, `detector_samples.csv`, `detector_summary.json`, `detector_environment.json`. The environment artifact records the exact installed library hash, source hashes, runtime library resolution and the post-benchmark process snapshot.']
(base/'DETECTOR_REPORT.md').write_text('\n'.join(lines)+'\n')
print(base/'DETECTOR_REPORT.md')
print({key:sum(i[key] for i in eq) for key in ['confidence_values_compared','accepted_corner_points_compared']})
print('all comparisons passed:',all(i['pass'] for i in eq))
print('opencv loaded:', '\n'.join(line for line in metadata['system_libraries'].splitlines() if 'libopencv_' in line))
