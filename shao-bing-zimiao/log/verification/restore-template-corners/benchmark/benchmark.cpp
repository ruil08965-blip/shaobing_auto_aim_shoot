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

int main(int argc,char**argv){
 if(argc<2){return 2;}std::string root=argv[1];int rounds=argc>2?std::stoi(argv[2]):30;
 cv::setNumThreads(16);cv::ocl::setUseOpenCL(false);
 auto fixtures=scenes(root);fixtures.resize(3);
 std::array<Detector,2> d;
 cv::Mat ref=cv::imread(root+"/JF_vision/rm_auto_aim/armor_detector/docs/digit_3.png");cv::cvtColor(ref,ref,cv::COLOR_BGR2RGB);
 GlyphReference reference{d[0].preprocessImage(ref),SemanticQuad{{{0,356},{0,0},{219,0},{219,356}}}};
 cv::Mat K=(cv::Mat_<double>(3,3)<<2583.170104,0,691.974378,0,2580.434211,534.778655,0,0,1);
 cv::Mat D=(cv::Mat_<double>(1,5)<<-.158571,.109355,-.004010,-.000165,.623830);
 for(auto &a:d)a.classifier=std::make_unique<NumberClassifier>(root+"/JF_vision/rm_auto_aim/armor_detector/model/lenet.onnx",root+"/JF_vision/rm_auto_aim/armor_detector/model/label.txt",.85,std::vector<std::string>{"negative"},3);
 d[1].template_matcher=std::make_unique<DigitTemplateMatcher>(reference,MatcherOptions{});d[1].template_matcher->setCameraModel(K,D,{1440,1080});
 std::cout<<std::setprecision(10)<<"{\"type\":\"metadata\",\"scope\":\"actual_Detector_1440x1080_no_PnP_selection_transport\",\"opencv\":\""<<CV_VERSION<<"\",\"threads\":"<<cv::getNumThreads()<<",\"samples\":"<<rounds<<",\"warmup\":5,\"iterations\":35,\"max_working_side\":192,\"registration_max_candidates\":8,\"camera_calibration\":true}"<<std::endl;
 std::mt19937 rng(181139);std::ofstream raw(root+"/log/verification/restore-template-corners/benchmark/samples.csv");raw<<"scene,round,registration,milliseconds,accepted\n";
 for(const auto&s:fixtures){
  std::array<std::vector<double>,2>t;std::array<size_t,2>accepted{};std::array<size_t,2>classified{};
  for(auto&a:d)for(int i=0;i<5;++i)a.detect(s.image);
  for(int r=0;r<rounds;++r){std::array<int,2>order{0,1};std::shuffle(order.begin(),order.end(),rng);for(int k:order){auto start=Clock::now();auto out=d[k].detect(s.image);double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();t[k].push_back(ms);accepted[k]+=out.size();classified[k]=d[k].debug_armors.classified_candidates;raw<<s.name<<','<<r<<','<<k<<','<<ms<<','<<out.size()<<'\n';}}
  for(int k=0;k<2;++k)std::cout<<"{\"type\":\"timing\",\"scene\":\""<<s.name<<"\",\"registration\":"<<(k?"true":"false")<<",\"classified_per_frame\":"<<classified[k]<<",\"accepted_total\":"<<accepted[k]<<",\"p50_ms\":"<<percentile(t[k],.5)<<",\"p95_ms\":"<<percentile(t[k],.95)<<",\"mean_ms\":"<<std::accumulate(t[k].begin(),t[k].end(),0.)/t[k].size()<<"}"<<std::endl;
 }
}
