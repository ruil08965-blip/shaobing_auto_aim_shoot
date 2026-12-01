#include <iostream>
#include <iomanip>
#include <vector>
#include "armor_detector/multi_target_selector.hpp"
using namespace fyt::auto_aim;
Armor makeMeasurement(float x) {
  Armor a; a.center={x,250}; a.number="3"; a.confidence=0.86f; a.pose_points_valid=true;
  const std::array<cv::Point2f,4> offsets{{{-20,35},{-20,-35},{20,-35},{20,35}}};
  for (size_t i=0;i<4;++i) a.corners[i]=a.center+offsets[i];
  return a;
}
int main() {
  std::cout<<"["; bool comma=false;
  for (const int fps : {60,90,120}) for (const int count : {1,3}) {
    MultiTargetSelector selector; std::vector<Armor> candidates;
    for (int i=0;i<count;++i) candidates.push_back(makeMeasurement(150+300*i));
    int first=-1;
    for (int frame=0;frame<fps;++frame) {
      auto result=selector.select(candidates,1.0+double(frame)/fps,{1000,600},"camera");
      if (result.size()==static_cast<size_t>(count)) { first=frame; break; }
    }
    if(first<0) return 1;
    if(comma)std::cout<<","; comma=true;
    std::cout<<"{\"input_fps\":"<<fps<<",\"target_count\":"<<count
      <<",\"first_output_frame_index\":"<<first
      <<",\"admission_wait_ms\":"<<std::fixed<<std::setprecision(6)<<1000.0*first/fps<<"}";
  }
  std::cout<<"]\n";
}
