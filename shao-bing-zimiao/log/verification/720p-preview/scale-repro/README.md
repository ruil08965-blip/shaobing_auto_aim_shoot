# Read-only scale discontinuity investigation

No repository files or thresholds changed. Scratch standalone C++17 executable compiles the original NumberClassifier and an instrumented COPY of DigitTemplateMatcher. Every early return is marked with the original matcher source line; calculations and decisions are otherwise unchanged. System OpenCV 4.5.4 was forced using `source scripts/env_auto_aim.bash` and `PKG_CONFIG_PATH=/usr/lib/x86_64-linux-gnu/pkgconfig`. `ldd` confirmed only `/lib/x86_64-linux-gnu/libopencv_*.so.4.5d` libraries.

## Controls

- Clean `docs/digit_3.png`, RGB preprocessing equivalent to product (HSV white75/90 + close3x3), bilinear resize heights24..600 step4 upright: all145 match. At height24 component198px is below frontend min_area200; all higher scales frontend pass. Class3 score1.0, turn0 throughout. Known truth maxcorner error≤2.6021px.
- Same fixture turned90° counterclockwise, heights20..600 step4: all146 match, class3 score1.0 turn3; heights20/24 fail frontend minarea. Maxcorner error≤2.60204px.
- Real native-camera crop `log/live_digit_trial/final_sample/raw_latest.png`, original dominant glyph bbox628,268,272,458, padded20: all170 heights24..700 step4 first envelope seed match, class3 turn0.
- Real native-camera `before_focus_final_sample/raw_latest.png`, glyph bbox582,74,268,462, padded20: all170 same range match, class3 turn0.
- Both real native crops repeated with original, unchanged 1440x1080 K/D and frame dimensions: all170 each match. These resize/recenter an existing image into a synthetic frame, not a physical distortion simulation.

## Reproduced susceptibility on phone recording only

Phone recording patch f0120 (known rejected view at4s), no camera model: all170 heights24..700 class3 turn0. Envelope matching passes24..76, rejects80, passes84, rejects88+ in coarse step4. Dense60..115:

| padded crop height | component size | result | first rejecting gate | ECC | IoU | contourp90 / tolerance |
| --- | --- | --- | --- | --- | --- | --- |
|76|42x69|pass|none|.946705|.860067|1.9203 /2px|
|77|43x70|reject|contourp90 line402|.941277|.852298|2.02249 /2px|
|78|44x71|pass|none|.948493|.858082|1.9309 /2px|
|79|44x72|reject|contourp90 line402|.945650|.852496|2.02161 /2px|
|84|46x76|pass|none|.948508|.866245|1.88868 /2px|
|85|46x77|reject|contourp90 line402|.942975|.858413|2.14115 /2px|
|100|56x90|reject|contourp90 line402|.944288|.860415|2.61397 /2px|
|500|~280x450|reject|foreground ROI visibility line360|.952988|not reached|overshoot2.25928px >2px|

At h100 correct seed precision.985879 and recall.871151 pass independent gates. Wrong three cyclic orientations then reject ECC line323. Median per-candidate matcher cost in dense sweep: passing5.104ms (19 scales), rejecting54.914ms (37 scales), because all4 attempts run on failure. Timing excluded classifier. This explains a mechanism consistent with long rejected-frame latency and smaller-size reacquisition, but DOES NOT prove it is the raw-camera root cause.

Phone recording patch f0240 (known accepted view at8s) fails all170 scales in this reconstructed screen-pixel pipeline, with ECC/precision/visibility gates. Its pixels are visibly corrupted by screen perspective/moire/overlays. Therefore phone-patch measurements must not be used as calibrated or exact reproduction evidence. No original raw failure frame is available.

## Gate map and state audit

- matcher323: min_ecc<.80.
- matcher360: projected reference foreground extends >2px beyond tight component ROI.
- matcher379: independent IoU/precision/recall gates.
- matcher402: bidirectional contourp90 >max(2px,.03*shortedge).
- matcher418: per-extremity p90 gate.
- matcher431: per-quadrant support.
- detector geometry: component minarea200/minside8, maxarea.6frame, aspect≤5, border exclusion, top64 candidates, registrationtop8 eligible class3 candidates.
- classifier winner is maximum nonignored label over4 turns, registration only runs when winner3 and score≥.7; controls show no class/turn discontinuity.
- search: prediction union2x bounds, minimum16px margin, full refresh every.25s. Shrinking centered target remains inside previous-size union; not an intrinsic absolute-scale branch.
- tracker only outputs fresh matched observations after min2 observations AND.04s; ratio1.8, normalized corner gate.35, loss.25s. It can amplify intermittent rejection but has no fixed absolute-size gap.

## Files and columns

`fixture_*` CSV corner errors compare against exact resized fixture reference corners (half-pixel resize mapping), fixed BL/TL/TR/BR.

Real-crop and phone CSV corner errors are blank because their true semantic corners are unknown. `crop_box_guess` means a deliberately coarse full-crop rectangle seed, NOT geometric truth. Use `envelope` rows to assess production-like minAreaRect attempts. `height` is padded crop resize height, not target component height. New dense CSV adds actual component dimensions. `frontend` reports component geometry filters separately from matching (matcher probes run even when frontend fails, diagnostically). Classification threshold and class3 registration eligibility must also be applied when interpreting acceptance. `accept` means matcher return, not confirmed tracker output/PnP.

## Rebuild example

```bash
cd /home/z/桌面/shaobing/shao-bing-zimiao
source scripts/env_auto_aim.bash
export PKG_CONFIG_PATH=/usr/lib/x86_64-linux-gnu/pkgconfig
c++ -std=c++17 -O2 /tmp/720p-scale/sweep.cpp /tmp/720p-scale/matcher_debug.cpp \
 JF_vision/rm_auto_aim/armor_detector/src/number_classifier.cpp \
 -I JF_vision/rm_auto_aim/armor_detector/include -I JF_vision/rm_utils/include \
 $(pkg-config --cflags --libs opencv4) -lfmt -ltbb -o /tmp/720p-scale/sweep_k
/tmp/720p-scale/sweep_k IMAGE START_HEIGHT END_HEIGHT STEP ROTATION INTERPOLATION USE_ORIGINAL_KD
```

No ROS process or shared CMake/colcon build was run. Scratch binaries remain in `/tmp/720p-scale`.
