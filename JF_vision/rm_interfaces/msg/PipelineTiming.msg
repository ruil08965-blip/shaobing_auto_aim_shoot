# Low-rate summaries; P95 uses at most the latest 256 observations in the window.
# The header is the most recent image header, not a new exposure timestamp.
std_msgs/Header header
uint8 CAMERA=1
uint8 DETECTOR=2
uint8 PREVIEW=3
uint8 stage
uint32 sample_count
float64 window_seconds
string[] labels
float64[] mean_ms
float64[] p95_ms
float64[] max_ms
# Lifetime count of pending preview frames replaced by newer frames; zero otherwise.
uint64 replaced_frames
