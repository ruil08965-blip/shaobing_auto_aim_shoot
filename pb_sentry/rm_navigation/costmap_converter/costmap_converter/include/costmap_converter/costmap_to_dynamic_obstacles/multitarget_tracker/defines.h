// Based on https://github.com/Smorodov/Multitarget-tracker/tree/master/Tracker, GPLv3
// Source and licensing notes: see repository-root README.md, section 7.

#pragma once
#include <opencv2/opencv.hpp>

typedef float track_t;
typedef cv::Point3_<track_t> Point_t;
#define Mat_t CV_32FC
