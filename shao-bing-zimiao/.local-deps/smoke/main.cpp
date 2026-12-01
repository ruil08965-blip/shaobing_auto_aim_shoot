#include <g2o/core/auto_differentiation.h>
#include <g2o/core/optimization_algorithm_factory.h>
#include <g2o/core/optimization_algorithm_levenberg.h>
#include <g2o/core/sparse_optimizer.h>
#include <g2o/solvers/csparse/linear_solver_csparse.h>
#include <sophus/so3.hpp>
#include <iostream>

G2O_USE_OPTIMIZATION_LIBRARY(dense)

int main() {
  const Eigen::Vector3d tangent(0.1, 0.2, 0.3);
  if ((Sophus::SO3d::exp(tangent).log() - tangent).norm() > 1e-12) return 1;
  g2o::OptimizationAlgorithmProperty property;
  auto *algorithm =
    g2o::OptimizationAlgorithmFactory::instance()->construct("lm_dense", property);
  if (algorithm == nullptr) return 2;
  g2o::SparseOptimizer optimizer;
  optimizer.setAlgorithm(algorithm);
  std::cout << "Installed g2o/Sophus smoke check passed (including lm_dense).\n";
}
