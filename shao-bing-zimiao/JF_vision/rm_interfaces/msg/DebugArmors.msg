# Counts belong to one image, not an accumulation across frames. Coarse rejection
# categories are mutually exclusive and describe the first failing condition.
std_msgs/Header header
uint32 foreground_components
uint32 rejected_small_area
uint32 rejected_large_area
uint32 rejected_short_side
uint32 rejected_boundary
uint32 rejected_axis_aspect
uint32 rejected_candidate_limit
uint32 rejected_invalid_contour
# Score/type pass before whitelist and geometry checks.
uint32 classified_candidates
# Full detector pass before temporal confirmation/selection.
uint32 filtered_candidates
uint32 selected_candidates
uint32 pose_outputs
bool pose_available
# Per-frame single-target selection outcome; retained predictions are not measurements.
uint8 SELECTION_BYPASSED=0
uint8 SELECTION_SELECTED=1
uint8 SELECTION_CONFIRMING=2
uint8 SELECTION_NO_CANDIDATES=3
uint8 SELECTION_INVALID_CANDIDATES=4
uint8 SELECTION_ASSOCIATION_REJECTED=5
uint8 SELECTION_AMBIGUOUS=6
uint8 SELECTION_INVALID_CONTEXT=7
uint8 selection_status
bool selection_prediction_used
bool selection_resumed
bool selection_lock_retained
float64 selection_age
uint32 selection_valid_candidates
uint32 selection_association_rejections
DebugArmor[] data
