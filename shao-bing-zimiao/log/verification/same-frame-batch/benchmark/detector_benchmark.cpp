#include <opencv2/opencv.hpp>
#include <opencv2/core/ocl.hpp>
#include "armor_detector/armor_detector.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>
using namespace fyt::auto_aim;
using Clock=std::chrono::steady_clock;
struct Scene {std::string name;cv::Mat image;};
cv::Mat digit(const cv::Mat &source,double angle){
 cv::Mat image=cv::Mat::zeros(240,240,CV_8UC3),rotated;
 source.copyTo(image(cv::Rect((240-source.cols)/2,(240-source.rows)/2,source.cols,source.rows)));
 cv::warpAffine(image,rotated,cv::getRotationMatrix2D({120,120},angle,1),image.size());return rotated;
}
std::vector<Scene> scenes(const std::string &root){
 cv::Mat source=cv::imread(root+"/JF_vision/rm_auto_aim/armor_detector/docs/digit_3.png");
 if(source.empty()){throw std::runtime_error("fixture missing");}
 cv::cvtColor(source,source,cv::COLOR_BGR2RGB);cv::resize(source,source,{110,178});
 std::vector<Scene> result;
 for(int kind=0;kind<6;++kind){
  Scene s;s.image=cv::Mat::zeros(1080,1440,CV_8UC3);
  int count=kind==0?0:kind==1||kind==3?1:kind==5?8:3;
  int noise=kind==3?8:kind==4?16:0;
  s.name="digits"+std::to_string(count)+"_noise"+std::to_string(noise);
  for(int i=0;i<count;++i){
   const cv::Mat d=digit(source, std::array<double,4>{0,-12,20,85}[i%4]);
   int x,y;if(count<=3){x=360+i*250;y=420;}else{x=180+(i%4)*280;y=180+(i/4)*400;}
   d.copyTo(s.image(cv::Rect(x,y,d.cols,d.rows)));
  }
  for(int i=0;i<noise;++i){int x=std::array<int,4>{70,250,1100,1280}[i%4],y=80+(i/4)*240;
   cv::rectangle(s.image,{x,y,60,90},{180,180,180},-1);cv::rectangle(s.image,{x+10,y+12,35,60},{0,0,0},-1);
  }
  result.push_back(s);
 }
 return result;
}
double percentile(std::vector<double> v,double q){std::sort(v.begin(),v.end());return v[std::min(v.size()-1,size_t(std::ceil(q*v.size())-1))];}
struct Comparison{double confidence=0,corner=0,patch=0;int mismatches=0;size_t corners=0,values=0;};
void compare(const std::vector<Armor>&a,const std::vector<Armor>&b,const rm_interfaces::msg::DebugArmors &da,const rm_interfaces::msg::DebugArmors &db,Comparison &c){
 c.mismatches+=a.size()!=b.size();c.mismatches+=da.data.size()!=db.data.size();
 c.mismatches+=da.foreground_components!=db.foreground_components||da.filtered_candidates!=db.filtered_candidates||da.classified_candidates!=db.classified_candidates;
 for(size_t j=0;j<std::min(a.size(),b.size());++j){
  c.confidence=std::max(c.confidence,double(std::abs(a[j].confidence-b[j].confidence)));++c.values;
  c.mismatches+=a[j].number!=b[j].number||a[j].quarter_turns_ccw!=b[j].quarter_turns_ccw||a[j].pose_points_valid!=b[j].pose_points_valid||!a[j].pose_points_valid;
  for(int k=0;k<4;++k){c.corner=std::max(c.corner,cv::norm(a[j].corners[k]-b[j].corners[k]));++c.corners;}
  c.patch=std::max(c.patch,cv::norm(a[j].number_img,b[j].number_img,cv::NORM_INF));
 }
 for(size_t j=0;j<std::min(da.data.size(),db.data.size());++j){auto &x=da.data[j];auto &y=db.data[j];
  c.confidence=std::max(c.confidence,double(std::abs(x.confidence-y.confidence)));++c.values;
  c.mismatches+=x.number!=y.number||x.quarter_turns_ccw!=y.quarter_turns_ccw||x.accepted!=y.accepted||x.rejection_reason!=y.rejection_reason||x.area!=y.area||x.center_x!=y.center_x||x.aspect_ratio!=y.aspect_ratio||x.fill_ratio!=y.fill_ratio;
 }
}
int main(int argc,char **argv){
 if(argc<2){return 2;}
 std::string root=argv[1];int rounds=argc>2?std::stoi(argv[2]):100;
 cv::setNumThreads(16);cv::ocl::setUseOpenCL(false);
 const auto fixtures=scenes(root);
 std::array<Detector,2> detectors;
 for(int i=0;i<2;++i)detectors[i].classifier=std::make_unique<NumberClassifier>(root+"/JF_vision/rm_auto_aim/armor_detector/model/lenet.onnx",root+"/JF_vision/rm_auto_aim/armor_detector/model/label.txt",.85,std::vector<std::string>{"negative"},i?3:1);
 std::cout<<std::setprecision(10);
 std::cout<<"{\"type\":\"metadata\",\"scope\":\"actual_installed_Detector_offline_test_scenes_no_PnP\",\"opencv\":\""<<CV_VERSION<<"\",\"threads\":"<<cv::getNumThreads()<<",\"image_width\":1440,\"image_height\":1080,\"samples_per_scene_method\":"<<rounds<<",\"warmup_per_scene_method\":10,\"template_matcher\":false,\"threshold\":0.85,\"ignore_classes\":[\"negative\"]}"<<std::endl;
 std::mt19937 random(170012);std::ofstream raw(root+"/log/verification/same-frame-batch/benchmark/detector_samples.csv");raw<<"scene,round,cap,milliseconds\n";
 for(const auto &s:fixtures){
  for(auto &d:detectors)for(int i=0;i<10;++i)d.detect(s.image);
  std::array<std::vector<double>,2> times;Comparison comparison;
  std::array<std::vector<Armor>,2> outputs;std::array<rm_interfaces::msg::DebugArmors,2> debug;
  std::array<int,2> order{0,1};
  for(int i=0;i<rounds;++i){std::shuffle(order.begin(),order.end(),random);
   for(int k:order){auto t=Clock::now();outputs[k]=detectors[k].detect(s.image);double ms=std::chrono::duration<double,std::milli>(Clock::now()-t).count();times[k].push_back(ms);debug[k]=detectors[k].debug_armors;raw<<s.name<<','<<i<<','<<(k?3:1)<<','<<std::setprecision(10)<<ms<<'\n';}
   compare(outputs[0],outputs[1],debug[0],debug[1],comparison);
  }
  for(int k=0;k<2;++k){const auto&v=times[k];const auto &d=debug[k];
   std::cout<<"{\"type\":\"timing\",\"scene\":\""<<s.name<<"\",\"candidate_cap\":"<<(k?3:1)<<",\"samples\":"<<v.size()<<",\"foreground_components\":"<<d.foreground_components<<",\"classified_input_candidates\":"<<d.data.size()<<",\"accepted\":"<<outputs[k].size()<<",\"p50_ms\":"<<percentile(v,.5)<<",\"p95_ms\":"<<percentile(v,.95)<<",\"mean_ms\":"<<std::accumulate(v.begin(),v.end(),0.)/v.size()<<"}"<<std::endl;
  }
  std::cout<<"{\"type\":\"equivalence\",\"scene\":\""<<s.name<<"\",\"confidence_values_compared\":"<<comparison.values<<",\"accepted_corner_points_compared\":"<<comparison.corners<<",\"max_abs_confidence_diff\":"<<comparison.confidence<<",\"max_corner_distance_px\":"<<comparison.corner<<",\"max_patch_pixel_diff\":"<<comparison.patch<<",\"metadata_mismatches\":"<<comparison.mismatches<<",\"pass\":"<<((comparison.confidence<=1e-5&&comparison.corner<=1e-5&&comparison.patch==0&&!comparison.mismatches)?"true":"false")<<"}"<<std::endl;
 }
 // Frame freshness: successful scene -> empty frame must clear outputs/debug immediately.
 for(int k=0;k<2;++k){detectors[k].detect(fixtures[2].image);auto empty=detectors[k].detect(fixtures[0].image);std::cout<<"{\"type\":\"freshness\",\"candidate_cap\":"<<(k?3:1)<<",\"after_empty_accepted\":"<<empty.size()<<",\"after_empty_debug_candidates\":"<<detectors[k].debug_armors.data.size()<<",\"after_empty_foreground\":"<<detectors[k].debug_armors.foreground_components<<"}"<<std::endl;}
}
