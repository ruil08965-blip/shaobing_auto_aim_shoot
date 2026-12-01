Approved: publish Armors before visualization; move all debug image rendering/resize/encoding to latest-only worker; add low-rate stage timing.
Keep exposure, thresholds, calibration, semantic corners, three-track selection and 3D prediction unchanged.
Capture timing must label SDK wait/pixel conversion separately; current ROS image stamp is not exposure start.
Worker owns one in-flight and one replaceable pending job, stops/joins before publishers or node are destroyed.
Use immutable frame/geometry/pose snapshots; do not access detector or estimator from the worker.
Verify queue replacement/shutdown, timing arithmetic, existing detector suite and bounded no-camera ROS smoke including compressed preview.
