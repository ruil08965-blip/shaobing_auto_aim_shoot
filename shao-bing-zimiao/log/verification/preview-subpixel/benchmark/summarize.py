import csv
import json
import math
import pathlib

scratch = pathlib.Path(__file__).resolve().parent
records = [json.loads(line) for line in (scratch / 'run.jsonl').read_text().splitlines()]
metadata = next(x for x in records if x['type'] == 'metadata')
timings = [x for x in records if x['type'] == 'timing']
environment = json.loads((scratch / 'environment.json').read_text())
motion = json.loads((scratch / 'motion.json').read_text())
with (scratch / 'samples.csv').open() as f:
    samples = list(csv.DictReader(f))

def q(values, p):
    return sorted(values)[min(len(values) - 1, math.ceil(p * len(values)) - 1)]

paired = []
for mode in ['default', 'one']:
    for count in [1, 3]:
        chosen = [r for r in samples if r['thread_mode'] == mode and int(r['armors']) == count]
        pairs = {}
        for r in chosen:
            pairs.setdefault(int(r['round']), {})[r['path']] = float(r['total_ms'])
        differences = [r['old'] - r['current'] for r in pairs.values()]
        paired.append({
            'thread_mode': mode, 'armors': count,
            'paired_total_saving_median_ms': q(differences, .5),
            'paired_total_saving_p05_ms': q(differences, .05),
            'paired_total_saving_p95_ms': q(differences, .95),
            'pairs_current_faster': sum(d > 0 for d in differences),
            'pairs': len(differences),
        })

summary = {
    'metadata': metadata,
    'timings': timings,
    'paired_total_differences': paired,
    'motion': motion,
    'motion_changed_pixels_definition': 'countNonZero(cvtColor(absdiff(BGR_before,BGR_after), COLOR_BGR2GRAY)); channel difference sum is exact across B/G/R',
    'library_unchanged_during_run': environment['start']['library_sha256'] == environment['end']['library_sha256'],
    'scope': 'Synthetic offline preview allocation/copy, letterbox resize, and overlay only. Recognition, PnP, ROS callbacks, encoding, transport, viewer, and sensor latency were not measured.',
}
(scratch / 'summary.json').write_text(json.dumps(summary, ensure_ascii=False, indent=2) + '\n')

lines = [
    '# Preview rendering benchmark', '',
    'Only scratch artifacts in this directory were written. Existing runtime processes were left alone.', '',
    '## Result', '',
    '| OpenCV threads | Armors | Old total median / P95 (ms) | Current total median / P95 (ms) | Median reduction |',
    '|---|---:|---:|---:|---:|',
]
for mode in ['default', 'one']:
    for count in [1, 3]:
        old = next(t for t in timings if t['thread_mode'] == mode and t['armors'] == count and t['path'] == 'old')
        new = next(t for t in timings if t['thread_mode'] == mode and t['armors'] == count and t['path'] == 'current')
        reduction = (1 - new['total_median_ms'] / old['total_median_ms']) * 100
        lines.append(f"| {old['threads']} ({mode}) | {count} | {old['total_median_ms']:.3f} / {old['total_p95_ms']:.3f} | {new['total_median_ms']:.3f} / {new['total_p95_ms']:.3f} | {reduction:.1f}% |")

lines.extend([
    '', '## Stage timings', '',
    'Each cell is median / P95 in milliseconds. Letterbox includes resize, resized-buffer allocation, zeroed 1280×720 canvas allocation, and copy into the letterbox. Current letterbox also includes constructing PreviewTransform. Old clone includes the 1440×1080 BGR allocation and copy. No allocation counter was installed.', '',
    '| Threads | Armors | Path | Original clone | Letterbox | Overlay | Total |',
    '|---:|---:|---|---:|---:|---:|---:|',
])
for t in timings:
    cells = [f"{t[name + '_median_ms']:.3f} / {t[name + '_p95_ms']:.3f}" for name in ['clone', 'letterbox', 'overlay', 'total']]
    lines.append(f"| {t['threads']} | {t['armors']} | {t['path']} | " + ' | '.join(cells) + ' |')

lines.extend([
    '', '## Method', '',
    '- Actual installed `Detector::drawResults` is linked from `install/armor_detector/lib/libarmor_detector.so`; no copy or reimplementation of the old overlay is used.',
    '- Old path: `original.clone()` → `Detector::drawResults(full, armors)` → current `letterboxPreview(full, {1280,720})`.',
    '- Current path: `PreviewTransform(original.size(), {1280,720})` → current `letterboxPreview(original, {1280,720})` → current `drawPreviewResults`.',
    '- Deterministic 1440×1080 CV_8UC3 background; one or three Armor values with original float corners and center. Benchmark coordinates have a 0.125 native-pixel offset. There is no recognition, model inference, detection, PnP or ROS node initialization.',
    '- 40 warmups per path per condition; 500 paired measured rounds per condition. Old/current execution order is randomized independently each round (MT19937 seed 170017). All output allocations and rendering are timed; Mat destruction after producing the result is excluded. Timer is `std::chrono::steady_clock`.',
    '- System OpenCV headers/runtime 4.5.4, optimized CPU code enabled, OpenCL disabled. Initial default was 16 OpenCV threads; a separate one-thread sweep uses this benchmark process only. Compiler and exact command are captured in `build_provenance.json` and `compile_command.json`.',
    '- Input/content mapping: 1440×1080 → 960×720 with horizontal offset 160. Original clone avoided by the current path is 4,665,600 bytes per preview (analytical buffer size; not a measured peak-memory result).',
    '', '## Subpixel evidence', '',
    'The same three synthetic Armor values are translated by +0.25 original pixel in both x and y, equivalent to 1/6 preview pixel. Background is unchanged. All old integer-rounded corner and center points remain unchanged, and the actual old output is byte-identical (absolute channel-difference sum 0). Current output responds to the fractional movement (absolute channel-difference sum 254,752; 5,459 pixels with nonzero grayscale difference).', '',
    '`before_after.png` contains all four full native-size 1280×720 previews: old/current columns, 0/+0.25 px rows. `before_after_zoom.png` shows a crop enlarged 3× using nearest-neighbor so existing pixel differences can be inspected. Four unlabelled source preview PNGs are also retained. Fonts, thicknesses, labels, line rasterization and circle rasterization come directly from the actual old and current renderers. The montage captions are outside the preview panels.', '',
    'This fixture establishes responsiveness to one fractional motion, not a general jitter-removal guarantee. Text anchor positions still use the renderer\'s ordinary `putText` interface. Current and old visual styles differ, so this is a comparison of the full current and old preview paths rather than an isolated benchmark of the subpixel argument alone.', '',
    '## Limits and reproducibility', '',
    f"- Run UTC: {environment['start']['utc']} to {environment['end']['utc']}. CPU: {environment['cpu_models'][0]}; {environment['cpu_count']} logical CPUs. CPU affinity was unrestricted across the available 16 CPUs. Load averages start/end: `{environment['start']['loadavg']}` / `{environment['end']['loadavg']}`.",
    '- Existing runtime load was retained; the parent was permitted to compile concurrently. There was no CPU isolation, frequency lock or control of other processes. The installed detector library SHA-256 stayed unchanged during the recorded run. These are observations on this machine, not hard real-time bounds.',
    '- One fixed synthetic background and warmed memory/allocator are used. Results do not characterize cold starts, real scene distributions, all target counts or long-run scheduling tails. Stage quantiles do not sum to total quantiles.',
    '- The measured saving is preview work only. No conclusion is made about detector speed, end-to-end latency, camera delay, frame freshness, KF behavior or overall jitter removal. Recognition/PnP data paths are not exercised by this benchmark.',
    '- Reproduce from repository root after sourcing `scripts/env_auto_aim.bash`: run `python3 log/verification/preview-subpixel/benchmark/build.py`, then `python3 log/verification/preview-subpixel/benchmark/run.py`, then `python3 log/verification/preview-subpixel/benchmark/summarize.py`.',
    '- Raw samples: `samples.csv`; machine-readable timing: `run.jsonl` and `summary.json`; exact linkage/environment: `environment.json`; header/source snapshots used at compilation: `snapshot_*`.',
])
(scratch / 'REPORT.md').write_text('\n'.join(lines) + '\n')
print(scratch / 'REPORT.md')
