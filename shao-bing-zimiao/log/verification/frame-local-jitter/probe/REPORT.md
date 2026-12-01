# Frame-local envelope probe (read-only production)

Recommendation: keep production geometry unchanged. The tested cheap alternatives do not justify a blanket fix. This probe does not establish the cause of the user video jitter.

Reproduce: `python3 log/verification/frame-local-jitter/probe/probe.py`; `python3 log/verification/frame-local-jitter/probe/runtime.py`. All writes stay within this probe directory.

## Method
Real `docs/digit_3.png`, padded32 pixels; HSV white field `min(V-75,90-S)`. Independent frames use known17degree rotation, scales0.2/0.35/0.7 (~71/125/250px digit heights), uniform subpixel XY shifts±0.5px;80 samples per scale/regime. Regimes: translation phase alone; RGB noise sigma4; threshold75±8; blur sigma0.3–1.2; one injected1px-radius white boundary spot. No temporal state. Ground truth is the original digit threshold envelope sampled from4x bilinear scalar field, transformed analytically. This includes original raster/reference uncertainty; it is not physical corner truth. All boxes are cyclically aligned to truth. Corner jitter is RMS error after subtracting per-regime mean bias, not successive-frame jump.

Baseline: closed3x3 white mask, largest external component, minAreaRect. Alternatives: opening3x3 before contour; approxPolyDP epsilon1; threshold subpixel crossing interpolation along the4 cardinal edges from each dense contour site, then unchanged minAreaRect. Subpixel candidate only uses valid original threshold crossings; morphology-created boundary portions can be missing, which is a known failure risk. No PCA orientation.

## Main results
At125px digit height: pure phase jitter0.142→0.071px (baseline→subpixel), noise0.153→0.101px, threshold0.134→0.070px. However blur jitter remains0.259→0.259px and mean corner bias grows0.196→0.418px. Injected spike jitter worsens0.254→0.308px. At250px the subpixel bias is0.266px versus baseline0.208px even for phase-only shifts. Opening3x3 often adds shrink bias without clear stability improvement. Epsilon1 contour approximation is particularly unstable on the asymmetric curved glyph. See results.json for complete numbers and runtime.json for measured scope/timings.

Six older raw-frame component crops reproduce much larger perturbation sensitivity (baseline0.50–5.22px); subpixel improvements are typically small (~0.06–0.24px), opening can get worse or better. These are unlabelled components, including background and possible component switches, so they do not constitute target accuracy evidence.

All54 current live raw frames have no qualifying white foreground (V>=75,S<=90); they cannot provide a target jitter validation.

## Runtime and limitations
Runtime measures Python/OpenCV crop geometry only; C++ production overhead is unmeasured. Subpixel interpolation requires dense boundary points and HSV scalar field availability, while current production geometry uses compressed contour points. It is frame-local and introduces no intentional temporal latency, but extra work is still required. Ground truth for changing blur/threshold intentionally stays fixed to expose estimator bias. Blur changes the visible threshold boundary itself; more stable quantization cannot recover a physically fixed silhouette without a calibrated edge model. All production files remain untouched.
