// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <gtest/gtest.h>

#include <limits>

#include "rm_utils/performance/stage_timings.hpp"
using fyt::performance::StageTimings;
TEST(StageTimings, DelaysReportAndResetsWindowAfterTaking)
{
  StageTimings timings({"detect", "pose"});
  EXPECT_FALSE(timings.ready(10));
  EXPECT_TRUE(timings.add({2, 4}));
  EXPECT_TRUE(timings.add({4, 8}));
  EXPECT_FALSE(timings.ready(11.9));
  EXPECT_TRUE(timings.ready(12));
  const auto report = timings.take(12);
  EXPECT_EQ(report.sample_count, 2U);
  EXPECT_DOUBLE_EQ(report.window_seconds, 2);
  EXPECT_DOUBLE_EQ(report.mean_ms[0], 3);
  EXPECT_DOUBLE_EQ(report.mean_ms[1], 6);
  EXPECT_DOUBLE_EQ(report.p95_ms[0], 4);
  EXPECT_DOUBLE_EQ(report.max_ms[1], 8);
  EXPECT_FALSE(timings.ready(14));
  EXPECT_EQ(timings.take(14).sample_count, 0U);
}
TEST(StageTimings, BoundedPercentileDoesNotDiscardWindowMeanOrMaximum)
{
  StageTimings timings({"stage"});
  EXPECT_FALSE(timings.ready(1));
  for (int i = 0; i < 44; ++i) timings.add({1000});
  for (int i = 1; i <= 256; ++i) timings.add({static_cast<double>(i)});
  const auto report = timings.take(3);
  EXPECT_EQ(report.sample_count, 300U);
  EXPECT_NEAR(report.mean_ms[0], 256.32, 1e-10);
  EXPECT_DOUBLE_EQ(report.p95_ms[0], 244);
  EXPECT_DOUBLE_EQ(report.max_ms[0], 1000);
}
TEST(StageTimings, InvalidSamplesDoNotPartiallyAlterStatistics)
{
  StageTimings timings({"one", "two"});
  timings.ready(0);
  EXPECT_FALSE(timings.add({100}));
  EXPECT_FALSE(timings.add({100, -1}));
  EXPECT_FALSE(timings.add({100, std::numeric_limits<double>::quiet_NaN()}));
  EXPECT_TRUE(timings.add({2, 3}));
  const auto report = timings.take(2);
  EXPECT_EQ(report.sample_count, 1U);
  EXPECT_DOUBLE_EQ(report.mean_ms[0], 2);
  EXPECT_DOUBLE_EQ(report.max_ms[0], 2);
}
TEST(StageTimings, ConstructorRejectsUnboundedOrInvalidConfiguration)
{
  EXPECT_THROW((StageTimings({})), std::invalid_argument);
  EXPECT_THROW((StageTimings(std::vector<std::string>(33, "field"))), std::invalid_argument);
  EXPECT_THROW((StageTimings({"field"}, 0)), std::invalid_argument);
  EXPECT_THROW(
    (StageTimings({"field"}, std::numeric_limits<double>::infinity())), std::invalid_argument);
}
