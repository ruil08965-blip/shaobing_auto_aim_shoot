# Screen recording: frame-local green geometry check

Source: `/home/z/视频/录屏/录屏 2026年11月17日 20时05分53秒.webm`. Read-only source analysis; only scratch files written here. The rendered overlay is evidence of displayed behavior, not detector ground truth.

210 frames sampled at the recording's 30 fps: 21–25 s (120), 36–38 s (60), 48–49 s (30). White numeral separated from green/yellow annotation and nearby light bars. Green long side edges extracted with Hough line segments; white digit centroid/PCA axes and enclosing height provide per-frame translation, rotation and scale normalization. Thus the numbers below are relative to visible digit rather than total screen/card motion. Not a full perspective normalization.

| Segment | Median visible digit height | p95 adjacent-frame relative center step | p95 adjacent-frame relative width step | Width p5–p95 / digit height |
|---|---:|---:|---:|---:|
| 21–25 s | 68 px | 2.1 px (3.2% h) | 4.9 px (7.2% h) | 0.607–0.698 |
| 36–38 s | 458 px | 3.0 px (0.65% h) | 11.1 px (2.42% h) | 0.640–0.670 |
| 48–49 s | 426 px | 4.4 px (1.03% h) | 11.7 px (2.74% h) | 0.597–0.624 |

Numbers are source-screen pixels after digit scale normalization. The center result is perpendicular to numeral's long axis; it is not a 2-D center vector. Width is separation of the green side edges at the white digit centroid. Absolute center biases are not important because numeral 3 is asymmetric. All 210 frames had measurable green side edges with this extraction, so these windows primarily show geometry movement rather than complete overlay disappearance. This does not exclude flicker in other portions of the clip.

The small target is visibly more unstable relative to its own size. Its green width p5–p95 range is ~14% of its median green width, compared with ~4.6% at 36–38 s and ~4.5% at 48–49 s. The small-target metric has more measurement uncertainty: green label overlaps the numeral, only ~68 pixels of height are available, and the white contour is strongly affected by sampling/threshold. Relative angle estimates are especially unreliable there and are intentionally not promoted as a quantitative finding.

The large and nominally steady windows also show green width/angle movement relative to white numeral; so total camera/card translation alone cannot explain all displayed geometry movement. Width changes dominate center changes. The white numeral is strongly blurred/overexposed in close views, and small views provide few edge pixels. Both are compatible with unstable contour/corner estimates or threshold sensitivity. Display-side async result/image association could also create residuals under motion; the recording alone cannot distinguish it from detector geometry variation. No classifier failure can be inferred from labels on this recording.

Limits: compressed, already-annotated 30 fps screen capture; actual detector is around 45–50 fps in HUD, so unseen updates and duplicates are possible. Analysis does not establish raw contour/corner ground truth, detector coordinate accuracy, physical pose, or timing. PCA/height normalization removes translation/rotation/scale to first order, but threshold-dependent white shape and perspective changes remain in the residual. Values are exploratory evidence, not acceptance-test metrics.

Artifacts: `measure_moments.py`, `measure_moments.json`, `step_summary.json`, `debug_moments.jpg`. Earlier scripts/results retained for traceability; use moments variant and this report.
