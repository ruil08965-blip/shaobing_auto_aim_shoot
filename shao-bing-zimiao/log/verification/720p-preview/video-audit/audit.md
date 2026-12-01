# Phone video audit

Source: `/home/z/文档/xwechat_files/wxid_hbvqectknpod22_1e37/msg/video/2026-11/63bcfcf5db5d442dca092363ae79749d.mp4`

OpenCV reports 720×1280, 30 fps, 583 frames, 19.433 s. This is a phone video of a laptop screen, including perspective, display moire and refresh ghosting. Pixel sizes below refer only to photographed preview pixels; they cannot be passed to original camera intrinsics or converted to physical range.

| Phone time / frame | Visible result | Approximate glyph size in phone pixels |
|---|---|---|
| 3.000 / 90 | Green measured track T123; UNKNOWN pose label | 114×187 |
| 3.200 / 96 | Green box | ~110×180 |
| 3.233 / 97 | Green box gone; short dashed predicted remnant | ~106×175 |
| 4.000 /120 | Clear central 3, no box | 86×140 |
| 5.000 /150 | No box | 63×101 |
| 6.000 /180 | No box | 55×87 |
| 7.000 /210 | No box | 46×73 |
| 7.267 /218 | Green reacquisition T124 | ~45×71 |
| 8.000 /240 | Green box | ~41×65 |
| 10.500 /315 | Green box | ~34×54 |
| 10.900 /327 | Only predicted remnant | ~31×49 |
| 12.000 /360 | No box | 28×44 |
| 14.000 /420 | No box | 27×44 |
| 14.367 /431 | Reacquisition T130; refresh ghost makes bbox unreliable | ~32×52 |
| 15.000 /450 | Green box | ~38×60 |
| 16.000 /480 | Green box | ~43×69 |
| 16.400 /492 | Green gone; predicted remnant | ~50×73 |
| 17.000 /510 | No box | 54×87 |
| 18.000 /540 | No box | large glyph; crop changes |
| 18.200–18.900 /546–567 | Green reacquisition | large glyph |
| 19.000 /570 | No box; glyph reaches/crosses image left edge | large; clipped |

The central disappearance interval on departure (3.23–7.27 s) and its return counterpart (~16.4–18.2 s) are genuine visible scale bands. The far interval 10.9–14.37 s is a separate small-scale loss. The terminal19 s disappearance is at the image boundary and can match the connected-component border-touch rejection.

At rejected central scales the displayed detector latency is often ~50–100 ms; far-loss samples include145.13 ms at13 s. Accepted samples usually show ~7–17 ms. These latencies are measured from source message stamp before final pose/publication, not a direct camera FPS measurement.

Current code draws only confirmed measured tracks (green), then predicted coasts (dashed orange), after classifier+registration. Candidate geometry/classification/gate scores are not overlaid. Consequently the video cannot uniquely distinguish foreground/classifier/template gates. Pure pose rejection does not erase the green digit box: drawResults runs on tracked image detections before pose extraction. Repeated failed registration is a plausible joint cause of scale bands and slowdown: classification accepts only confidence≥0.7, then matching tries nearby semantic seed plus up to four cyclic seeds; matching requires ECC≥0.80, IoU≥0.65, precision/recall≥0.80, contour p90≤max(2 px,0.03×short edge), extrema and quadrant support. A failure returns nullopt without the rejected gate being reported. Tracker confirmation (2 observations,≥0.04 s) explains short acquisition delay, not a stationary multi-second band by itself.

Artifacts: `contact_1s.png`, `preview_contact_00.png`, `preview_contact_01.png`, `transitions_00.png` through03 show observations. `digit_screen_measurements.csv` contains approximate HSV-screen-mask measurements; green text contaminates accepted bounds and refresh ghosting creates occasional outliers. `frame_*.png` are original decoded phone frames; `glyph_patch_f*_pad10.png` are padded crops for qualitative offline probes.
