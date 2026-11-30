// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include <gtest/gtest.h>

#include <chrono>
#include <condition_variable>
#include <future>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <vector>

#include "armor_detector/latest_frame_worker.hpp"

using fyt::auto_aim::LatestFrameWorker;
using namespace std::chrono_literals;

namespace
{
struct FirstJobGate
{
  std::mutex mutex;
  std::condition_variable changed;
  bool entered = false;
  bool released = false;
  std::vector<int> completed;

  void handle(int job)
  {
    std::unique_lock<std::mutex> lock(mutex);
    if (job == 0) {
      entered = true;
      changed.notify_all();
      changed.wait(lock, [&] { return released; });
    }
    completed.push_back(job);
    changed.notify_all();
  }
  bool waitEntered()
  {
    std::unique_lock<std::mutex> lock(mutex);
    return changed.wait_for(lock, 1s, [&] { return entered; });
  }
  void release()
  {
    std::lock_guard<std::mutex> lock(mutex);
    released = true;
    changed.notify_all();
  }
  bool waitCompleted(size_t count)
  {
    std::unique_lock<std::mutex> lock(mutex);
    return changed.wait_for(lock, 1s, [&] { return completed.size() >= count; });
  }
};
}  // namespace

TEST(LatestFrameWorker, BusyHandlerDoesNotBlockSubmitAndOnlyNewestPendingJobRuns)
{
  FirstJobGate gate;
  LatestFrameWorker<int> worker([&](int job) { gate.handle(job); }, 120);
  EXPECT_TRUE(worker.submit(0));
  const bool entered = gate.waitEntered();
  EXPECT_TRUE(entered);
  auto producer = std::async(
    std::launch::async, [&] { return worker.submit(1) && worker.submit(2) && worker.submit(3); });
  const auto status = producer.wait_for(100ms);
  EXPECT_EQ(status, std::future_status::ready);
  gate.release();
  EXPECT_TRUE(producer.get());
  EXPECT_TRUE(gate.waitCompleted(2));
  worker.stop();
  EXPECT_EQ(gate.completed, (std::vector<int>{0, 3}));
  EXPECT_EQ(worker.replaced(), 2U);
  EXPECT_EQ(worker.failed(), 0U);
}

TEST(LatestFrameWorker, RateLimitedWaitUsesLatestReplacementWithoutCatchUp)
{
  std::promise<void> first;
  std::promise<int> second;
  std::vector<std::chrono::steady_clock::time_point> times;
  LatestFrameWorker<int> worker(
    [&](int job) {
      times.push_back(std::chrono::steady_clock::now());
      if (job == 0)
        first.set_value();
      else
        second.set_value(job);
    },
    4);
  const auto before = std::chrono::steady_clock::now();
  auto first_done = first.get_future();
  auto second_done = second.get_future();
  EXPECT_TRUE(worker.submit(0));
  EXPECT_EQ(first_done.wait_for(1s), std::future_status::ready);
  EXPECT_TRUE(worker.submit(1));
  EXPECT_EQ(second_done.wait_for(30ms), std::future_status::timeout);
  EXPECT_TRUE(worker.submit(2));
  EXPECT_EQ(second_done.wait_for(1s), std::future_status::ready);
  EXPECT_EQ(second_done.get(), 2);
  worker.stop();
  ASSERT_EQ(times.size(), 2U);
  EXPECT_LT(times[0] - before, 500ms);
  EXPECT_GE(times[1] - times[0], 200ms);
  EXPECT_EQ(worker.replaced(), 1U);
}

TEST(LatestFrameWorker, StopWaitsForInFlightWorkAndDiscardsPendingWork)
{
  FirstJobGate gate;
  LatestFrameWorker<int> worker([&](int job) { gate.handle(job); }, 120);
  EXPECT_TRUE(worker.submit(0));
  EXPECT_TRUE(gate.waitEntered());
  EXPECT_TRUE(worker.submit(1));
  auto stopped = std::async(std::launch::async, [&] { worker.stop(); });
  EXPECT_EQ(stopped.wait_for(30ms), std::future_status::timeout);
  gate.release();
  EXPECT_EQ(stopped.wait_for(1s), std::future_status::ready);
  stopped.get();
  EXPECT_EQ(gate.completed, (std::vector<int>{0}));
  EXPECT_FALSE(worker.submit(2));
  worker.stop();
}

TEST(LatestFrameWorker, HandlerFailureIsCountedAndFollowingWorkStillRuns)
{
  std::promise<void> failed_job;
  std::promise<int> following_job;
  LatestFrameWorker<int> worker(
    [&](int job) {
      if (job == 0) {
        failed_job.set_value();
        throw std::runtime_error("preview conversion failed");
      }
      following_job.set_value(job);
    },
    120);
  auto first = failed_job.get_future();
  auto following = following_job.get_future();
  EXPECT_TRUE(worker.submit(0));
  EXPECT_EQ(first.wait_for(1s), std::future_status::ready);
  EXPECT_TRUE(worker.submit(7));
  EXPECT_EQ(following.wait_for(1s), std::future_status::ready);
  EXPECT_EQ(following.get(), 7);
  worker.stop();
  EXPECT_EQ(worker.failed(), 1U);
}

TEST(LatestFrameWorker, InvalidHandlerAndFrameRatesAreRejectedBeforeStartingThread)
{
  EXPECT_THROW((LatestFrameWorker<int>({}, 30)), std::invalid_argument);
  for (const double fps : {-1.0, 0.5, 121.0, std::numeric_limits<double>::quiet_NaN()}) {
    EXPECT_THROW((LatestFrameWorker<int>([](int) {}, fps)), std::invalid_argument);
  }
}

TEST(LatestFrameWorker, ZeroLimitProcessesSequentialJobsWithoutThirtyFpsCap)
{
  std::mutex mutex;
  std::condition_variable changed;
  int completed = 0;
  LatestFrameWorker<int> worker(
    [&](int job) {
      std::lock_guard<std::mutex> lock(mutex);
      completed = job;
      changed.notify_all();
    },
    0);
  const auto started = std::chrono::steady_clock::now();
  for (int job = 1; job <= 64; ++job) {
    EXPECT_TRUE(worker.submit(job));
    std::unique_lock<std::mutex> lock(mutex);
    EXPECT_TRUE(changed.wait_for(lock, 1s, [&] { return completed == job; }));
  }
  worker.stop();
  // A 30Hz worker needs over two seconds even for empty callbacks.
  EXPECT_LT(std::chrono::steady_clock::now() - started, 1s);
  EXPECT_EQ(worker.replaced(), 0U);
}

TEST(LatestFrameWorker, IdleStopIsIdempotentAndSupportsMoveOnlyJobs)
{
  std::promise<int> value;
  LatestFrameWorker<std::unique_ptr<int>> worker(
    [&](std::unique_ptr<int> job) { value.set_value(*job); }, 120);
  auto completed = value.get_future();
  EXPECT_TRUE(worker.submit(std::make_unique<int>(42)));
  EXPECT_EQ(completed.wait_for(1s), std::future_status::ready);
  EXPECT_EQ(completed.get(), 42);
  worker.stop();
  worker.stop();
  EXPECT_FALSE(worker.submit(std::make_unique<int>(99)));
}
