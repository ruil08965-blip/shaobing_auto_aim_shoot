// Copyright 2026. Licensed under the Apache License, Version 2.0.
#include "armor_detector/multi_target_selector.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <opencv2/imgproc.hpp>
#include <stdexcept>

namespace fyt::auto_aim
{
namespace
{
bool sameRegion(const Armor & a, const Armor & b)
{
  if (a.number != b.number || a.type != b.type) return false;
  const auto bounds = [](const Armor & armor) {
    float xmin = armor.corners[0].x, xmax = xmin;
    float ymin = armor.corners[0].y, ymax = ymin;
    for (const auto & point : armor.corners) {
      xmin = std::min(xmin, point.x);
      xmax = std::max(xmax, point.x);
      ymin = std::min(ymin, point.y);
      ymax = std::max(ymax, point.y);
    }
    return cv::Rect2f(xmin, ymin, xmax - xmin, ymax - ymin);
  };
  if ((bounds(a) & bounds(b)).area() <= 0) return false;
  std::vector<cv::Point2f> intersection;
  const double area = cv::intersectConvexConvex(a.landmarks(), b.landmarks(), intersection);
  const double total = cv::contourArea(a.landmarks()) + cv::contourArea(b.landmarks()) - area;
  return total > 0 && area / total >= 0.65;
}
bool preferred(const Armor & a, const Armor & b, cv::Size image_size)
{
  if (a.confidence != b.confidence) return a.confidence > b.confidence;
  const cv::Point2f center(image_size.width / 2.0f, image_size.height / 2.0f);
  const double da = cv::norm(a.center - center), db = cv::norm(b.center - center);
  if (da != db) return da < db;
  if (a.center.x != b.center.x) return a.center.x < b.center.x;
  if (a.center.y != b.center.y) return a.center.y < b.center.y;
  if (a.number != b.number) return a.number < b.number;
  return false;
}
}  // namespace

MultiTargetSelector::MultiTargetSelector(const SingleTargetOptions & options, int max_targets)
: options_(options), max_targets_(max_targets)
{
  options_.validate();
  if (max_targets < 1 || max_targets > 3)
    throw std::invalid_argument("selection.max_targets must be between 1 and 3");
  tracks_.reserve(max_targets_);
}

std::vector<Armor> MultiTargetSelector::select(
  const std::vector<Armor> & candidates, double stamp, cv::Size image_size,
  const std::string & frame_id, const CameraRotationContext & camera_rotation)
{
  diagnostic_ = {};
  if (
    !std::isfinite(stamp) || stamp <= 0 || (has_context_ && stamp <= last_stamp_) ||
    image_size.width <= 0 || image_size.height <= 0) {
    reset();
    diagnostic_.status = SelectionDiagnostic::INVALID_CONTEXT;
    return {};
  }
  const bool context_changed = has_context_ && (image_size != image_size_ || frame_id != frame_id_);
  if (context_changed) reset();
  has_context_ = true;
  last_stamp_ = stamp;
  image_size_ = image_size;
  frame_id_ = frame_id;

  std::vector<SingleTargetSelector::AssociationProbe> probes;
  for (size_t t = 0; t < tracks_.size();) {
    auto probe = tracks_[t].probe(candidates, stamp, image_size, frame_id, camera_rotation);
    if (!probe.retained) {
      tracks_.erase(tracks_.begin() + t);
    } else {
      probes.push_back(std::move(probe));
      ++t;
    }
  }
  const auto validity = probes.empty()
                          ? SingleTargetSelector(options_)
                              .probe(candidates, stamp, image_size, frame_id, camera_rotation)
                              .valid
                          : probes.front().valid;
  std::vector<size_t> order;
  for (size_t m = 0; m < candidates.size(); ++m) {
    if (validity[m]) {
      ++diagnostic_.valid_candidates;
      order.push_back(m);
    }
  }
  std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {
    return preferred(candidates[a], candidates[b], image_size);
  });
  std::vector<bool> available(candidates.size(), false), reserved(candidates.size(), false);
  // Suppress duplicate measurements before assignment, so one physical quad
  // cannot initialize or refresh two independent filters.
  std::vector<size_t> distinct;
  for (const size_t m : order) {
    if (std::none_of(distinct.begin(), distinct.end(), [&](size_t n) {
          return sameRegion(candidates[m], candidates[n]);
        })) {
      available[m] = true;
      distinct.push_back(m);
    }
  }
  const double infinity = std::numeric_limits<double>::infinity();
  std::vector<int> assigned(tracks_.size(), -1);
  std::vector<bool> ambiguous(tracks_.size(), false);
  // Count rejected track/candidate pairs, not rejected unique candidates.
  // valid_candidates above counts each input measurement exactly once.
  for (const auto & probe : probes)
    for (const size_t m : distinct)
      if (!std::isfinite(probe.costs[m])) ++diagnostic_.association_rejections;
  // Confirmed identities get first choice. Tentative tracks cannot steal an
  // established measurement, and unresolved crossings reserve their candidates.
  for (const bool confirmed : {true, false}) {
    std::vector<int> row_best(tracks_.size(), -1);
    for (size_t t = 0; t < tracks_.size(); ++t) {
      if (probes[t].locked != confirmed) continue;
      double best = infinity, second = infinity;
      int finite_count = 0;
      for (const size_t m : distinct) {
        if (!available[m] || reserved[m]) continue;
        const double cost = probes[t].costs[m];
        if (std::isfinite(cost)) ++finite_count;
        if (cost < best) {
          second = best;
          best = cost;
          row_best[t] = static_cast<int>(m);
        } else
          second = std::min(second, cost);
      }
      ambiguous[t] = std::isfinite(best) && (second - best <= options_.ambiguity_margin ||
                                             (probes[t].recovering && finite_count > 1));
    }
    for (const size_t m : distinct) {
      if (!available[m] || reserved[m]) continue;
      double best = infinity, second = infinity;
      int best_track = -1;
      for (size_t t = 0; t < tracks_.size(); ++t) {
        if (probes[t].locked != confirmed) continue;
        const double cost = probes[t].costs[m];
        if (cost < best) {
          second = best;
          best = cost;
          best_track = static_cast<int>(t);
        } else
          second = std::min(second, cost);
      }
      if (std::isfinite(best) && second - best <= options_.ambiguity_margin) {
        for (size_t t = 0; t < tracks_.size(); ++t)
          if (
            probes[t].locked == confirmed && probes[t].costs[m] - best <= options_.ambiguity_margin)
            ambiguous[t] = true;
      }
      if (
        best_track >= 0 && second - best > options_.ambiguity_margin &&
        row_best[best_track] == static_cast<int>(m))
        assigned[best_track] = m;
    }
    for (size_t t = 0; t < tracks_.size(); ++t) {
      if (probes[t].locked != confirmed) continue;
      if (ambiguous[t]) assigned[t] = -1;
      if (assigned[t] >= 0)
        available[assigned[t]] = false;
      else {
        for (const size_t m : distinct)
          if (std::isfinite(probes[t].costs[m])) reserved[m] = true;
      }
    }
  }

  std::vector<Armor> output;
  bool any_confirming = false, any_ambiguous = false, any_rejected = false;
  const auto aggregate = [&](const SelectionDiagnostic & info) {
    diagnostic_.prediction_used = diagnostic_.prediction_used || info.prediction_used;
    diagnostic_.resumed = diagnostic_.resumed || info.resumed;
    diagnostic_.lock_retained = diagnostic_.lock_retained || info.lock_retained;
    diagnostic_.age = std::max(diagnostic_.age, info.age);
    any_confirming = any_confirming || info.status == SelectionDiagnostic::CONFIRMING;
    any_rejected = any_rejected || info.status == SelectionDiagnostic::ASSOCIATION_REJECTED;
  };
  for (size_t t = 0; t < tracks_.size(); ++t) {
    const std::vector<Armor> observation =
      assigned[t] >= 0 ? std::vector<Armor>{candidates[assigned[t]]} : std::vector<Armor>{};
    auto measured = tracks_[t].select(observation, stamp, image_size, frame_id, camera_rotation);
    aggregate(tracks_[t].diagnostic());
    any_ambiguous = any_ambiguous || ambiguous[t];
    output.insert(output.end(), measured.begin(), measured.end());
  }
  for (const size_t m : distinct) {
    if (!available[m] || reserved[m] || tracks_.size() >= static_cast<size_t>(max_targets_))
      continue;
    tracks_.emplace_back(options_);
    // With confirmation disabled, a new track can return this frame immediately.
    auto measured =
      tracks_.back().select({candidates[m]}, stamp, image_size, frame_id, camera_rotation);
    aggregate(tracks_.back().diagnostic());
    output.insert(output.end(), measured.begin(), measured.end());
  }
  diagnostic_.status = !output.empty()                     ? SelectionDiagnostic::SELECTED
                       : context_changed                   ? SelectionDiagnostic::INVALID_CONTEXT
                       : any_ambiguous                     ? SelectionDiagnostic::AMBIGUOUS
                       : any_confirming                    ? SelectionDiagnostic::CONFIRMING
                       : candidates.empty()                ? SelectionDiagnostic::NO_CANDIDATES
                       : diagnostic_.valid_candidates == 0 ? SelectionDiagnostic::INVALID_CANDIDATES
                       : any_rejected || !tracks_.empty()
                         ? SelectionDiagnostic::ASSOCIATION_REJECTED
                         : SelectionDiagnostic::NO_CANDIDATES;
  return output;
}

void MultiTargetSelector::reset()
{
  tracks_.clear();
  has_context_ = false;
  last_stamp_ = 0;
  image_size_ = {};
  frame_id_.clear();
  diagnostic_ = {};
}
}  // namespace fyt::auto_aim
