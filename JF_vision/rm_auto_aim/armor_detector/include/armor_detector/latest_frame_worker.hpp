// Copyright 2026. Licensed under the Apache License, Version 2.0.
#ifndef ARMOR_DETECTOR_LATEST_FRAME_WORKER_HPP_
#define ARMOR_DETECTOR_LATEST_FRAME_WORKER_HPP_

#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
#include <utility>

namespace fyt::auto_aim
{
// One in-flight job and one replaceable pending job. The handler always runs
// outside the queue lock; an overloaded preview never forms a frame backlog.
template <class Job>
class LatestFrameWorker
{
public:
  using Handler = std::function<void(Job)>;

  // Zero disables the artificial rate limit; idle workers still wait for jobs.
  explicit LatestFrameWorker(Handler handler, double max_fps = 0) : handler_(std::move(handler))
  {
    if (
      !handler_ || !std::isfinite(max_fps) || max_fps < 0 || (max_fps > 0 && max_fps < 1) ||
      max_fps > 120)
      throw std::invalid_argument("Worker requires a handler and frame rate 0 or [1,120]");
    period_ =
      max_fps == 0
        ? Clock::duration::zero()
        : std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1 / max_fps));
    thread_ = std::thread([this] { run(); });
  }

  ~LatestFrameWorker() { stop(); }
  LatestFrameWorker(const LatestFrameWorker &) = delete;
  LatestFrameWorker & operator=(const LatestFrameWorker &) = delete;
  LatestFrameWorker(LatestFrameWorker &&) = delete;
  LatestFrameWorker & operator=(LatestFrameWorker &&) = delete;

  bool submit(Job job)
  {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (stopping_) return false;
      const bool replaced = pending_.has_value();
      pending_.emplace(std::move(job));
      if (replaced) ++replaced_;
    }
    changed_.notify_one();
    return true;
  }

  // Wait for the current handler before the owner's publishers are destroyed.
  // Concurrent and repeated external stop calls are safe.
  void stop()
  {
    std::lock_guard<std::mutex> join_lock(join_mutex_);
    {
      std::lock_guard<std::mutex> lock(mutex_);
      stopping_ = true;
      pending_.reset();
    }
    changed_.notify_all();
    if (thread_.joinable() && thread_.get_id() != std::this_thread::get_id()) thread_.join();
  }

  uint64_t replaced() const noexcept { return replaced_.load(std::memory_order_relaxed); }
  uint64_t failed() const noexcept { return failed_.load(std::memory_order_relaxed); }

private:
  using Clock = std::chrono::steady_clock;

  void run()
  {
    std::unique_lock<std::mutex> lock(mutex_);
    auto next_due = Clock::now();
    while (!stopping_) {
      changed_.wait(lock, [this] { return stopping_ || pending_.has_value(); });
      if (stopping_) break;
      // New submissions can replace pending_ throughout this timed wait.
      changed_.wait_until(lock, next_due, [this] { return stopping_; });
      if (stopping_) break;
      Job job = std::move(*pending_);
      pending_.reset();
      next_due = Clock::now() + period_;
      lock.unlock();
      try {
        handler_(std::move(job));
      } catch (...) {
        ++failed_;
      }
      lock.lock();
    }
  }

  Handler handler_;
  Clock::duration period_{};
  std::mutex mutex_;
  std::condition_variable changed_;
  std::optional<Job> pending_;
  bool stopping_ = false;
  std::atomic<uint64_t> replaced_{0};
  std::atomic<uint64_t> failed_{0};
  std::mutex join_mutex_;
  std::thread thread_;
};
}  // namespace fyt::auto_aim
#endif
