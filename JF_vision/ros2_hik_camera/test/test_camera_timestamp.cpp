// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

#include "hik_camera/camera_timestamp.hpp"

TEST(CameraTimestamp, SubtractsHalfExposureAndAppliesSignedOffset)
{
  hik_camera::CameraTimestampTracker tracker;
  const int64_t now_ns = 10000000000LL;  // 10.0 s
  // 3000 us exposure -> midpoint is -1.5 ms = -1,500,000 ns
  EXPECT_EQ(tracker.computeStampNs(now_ns, 3000.0, 0.0), now_ns - 1500000LL);

  // Next frame 5 ms later with -2.0 ms readout offset -> now + 5ms - 1.5ms - 2.0ms = now + 1.5ms
  EXPECT_EQ(tracker.computeStampNs(now_ns + 5000000LL, 3000.0, -2.0), now_ns + 1500000LL);
}

TEST(CameraTimestamp, StaysStrictlyMonotonicWhenExposureIncreasesMidStream)
{
  hik_camera::CameraTimestampTracker tracker;
  const int64_t first = tracker.computeStampNs(10000000000LL, 1000.0, 0.0);
  // 2 ms later, user dynamically increases exposure from 1000 us to 10000 us (-5 ms midpoint).
  // Raw adjusted stamp would go backward by 2.5 ms; monotonic guard clamps to first + 1 ns.
  const int64_t second = tracker.computeStampNs(10002000000LL, 10000.0, 0.0);
  EXPECT_EQ(second, first + 1);
  // Once wall time catches up, normal midpoint timestamping resumes.
  const int64_t third = tracker.computeStampNs(10020000000LL, 10000.0, 0.0);
  EXPECT_EQ(third, 10015000000LL);
}

TEST(CameraTimestamp, HandlesNonFiniteAndTinyTimestampsSafely)
{
  hik_camera::CameraTimestampTracker tracker;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const int64_t first = tracker.computeStampNs(5000LL, nan, nan);
  EXPECT_EQ(first, 5000LL);

  tracker.reset();
  const int64_t clamped = tracker.computeStampNs(100LL, 10000.0, -50.0);
  EXPECT_EQ(clamped, 1LL);
}
