#ifndef DC_CLOSEST_PAIR_H
#define DC_CLOSEST_PAIR_H

#include "metrics.h"
#include <algorithm>
#include <unordered_set>
#include <vector>
#include <cmath>
#include <utility>

namespace dc_internal {

template <typename T>
struct IP {
  Point<T> p;
  size_t idx;
};

template <typename T>
static bool cmpX(const IP<T>& a, const IP<T>& b) {
  if (a.p.x < b.p.x) return true;
  if (b.p.x < a.p.x) return false;
  return a.p.y < b.p.y;
}

template <typename T>
static bool cmpY(const IP<T>& a, const IP<T>& b) {
  if (a.p.y < b.p.y) return true;
  if (b.p.y < a.p.y) return false;
  return a.p.x < b.p.x;
}

template <typename T>
static T ipDist(const IP<T>& a, const IP<T>& b) {
  return dist(a.p, b.p);
}

template <typename T>
static std::pair<IP<T>, IP<T>> brute(const std::vector<IP<T>>& pts) {
  std::pair<IP<T>, IP<T>> best(pts[0], pts[1]);
  T bestD = ipDist(best.first, best.second);

  for (size_t i = 0; i + 1 < pts.size(); ++i) {
    for (size_t j = i + 1; j < pts.size(); ++j) {
      T d = ipDist(pts[i], pts[j]);
      if (d < bestD) {
        bestD = d;
        best = std::make_pair(pts[i], pts[j]);
      }
    }
  }
  return best;
}

template <typename T>
static std::pair<IP<T>, IP<T>> rec(const std::vector<IP<T>>& px, const std::vector<IP<T>>& py) {
  const size_t n = px.size();

  // Small subproblems: brute force is simple and safe here
  if (n <= 3) return brute<T>(px);

  // Split by x around the midpoint
  const size_t mid = n / 2;
  const T midX = px[mid].p.x;

  std::vector<IP<T>> qx(px.begin(), px.begin() + mid);
  std::vector<IP<T>> rx(px.begin() + mid, px.end());

  // Keep membership by original index so we can split py without re-sorting
  std::unordered_set<size_t> leftSet;
  leftSet.reserve(qx.size() * 2 + 1);
  for (const auto& ip : qx) leftSet.insert(ip.idx);

  std::vector<IP<T>> qy;
  std::vector<IP<T>> ry;
  qy.reserve(qx.size());
  ry.reserve(rx.size());

  for (const auto& ip : py) {
    if (leftSet.find(ip.idx) != leftSet.end()) qy.push_back(ip);
    else ry.push_back(ip);
  }

  // Recurse on left and right
  auto bestL = rec<T>(qx, qy);
  auto bestR = rec<T>(rx, ry);

  T dL = ipDist(bestL.first, bestL.second);
  T dR = ipDist(bestR.first, bestR.second);

  auto best = (dL <= dR) ? bestL : bestR;
  T d = (dL <= dR) ? dL : dR;

  // Build the strip (points within d of the split line), already y-sorted via py
  std::vector<IP<T>> strip;
  strip.reserve(n);
  for (const auto& ip : py) {
    if (std::abs(ip.p.x - midX) < d) strip.push_back(ip);
  }

  // Check only near neighbors in the strip (classic closest-pair property)
  for (size_t i = 0; i < strip.size(); ++i) {
    for (size_t j = i + 1; j < strip.size(); ++j) {
      if ((strip[j].p.y - strip[i].p.y) >= d) break;
      T dij = ipDist(strip[i], strip[j]);
      if (dij < d) {
        d = dij;
        best = std::make_pair(strip[i], strip[j]);
      }
    }
  }

  return best;
}

}

template <typename T>
std::pair<Point<T>, Point<T>> closestPair(std::vector<Point<T>> v) {
  // Tag each point with its original position so we can split py efficiently
  std::vector<dc_internal::IP<T>> pts;
  pts.reserve(v.size());
  for (size_t i = 0; i < v.size(); ++i) {
    pts.push_back(dc_internal::IP<T>{v[i], i});
  }

  // Sort once at the top (important: avoid sorting every recursive call)
  auto px = pts;
  auto py = pts;
  std::sort(px.begin(), px.end(), dc_internal::cmpX<T>);
  std::sort(py.begin(), py.end(), dc_internal::cmpY<T>);

  auto best = dc_internal::rec<T>(px, py);
  return std::make_pair(best.first.p, best.second.p);
}

#endif
