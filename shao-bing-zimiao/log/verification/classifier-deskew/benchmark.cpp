#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>
#include "armor_detector/armor_detector.hpp"

using namespace fyt::auto_aim;
using Clock = std::chrono::steady_clock;

double percentile(std::vector<double> v, double p) {
  std::sort(v.begin(),v.end());
  return v[std::min(v.size()-1, static_cast<size_t>(std::ceil(p*v.size())-1))];
}
void summary(const std::string &stage, const std::string &name, const std::vector<double> &v, int count) {
  double total=0;
  for(double d:v)total+=d;
  std::cout<<"{\"stage\":\""<<stage<<"\",\"input\":\""<<name<<"\",\"samples\":"<<v.size()
           <<",\"p50_ms\":"<<percentile(v,.50)<<",\"p95_ms\":"<<percentile(v,.95)
           <<",\"mean_ms\":"<<total/v.size()<<",\"accepted_total\":"<<count<<"}"<<std::endl;
}
struct Candidate {Armor armor;cv::Point origin;};
void classify(NumberClassifier &classifier, Candidate &a) {
#ifdef NEW_CLASSIFIER
  classifier.classify(a.armor,a.origin);
#else
  classifier.classify(a.armor);
#endif
}
std::vector<Candidate> extractCandidates(const cv::Mat &input, Detector &d) {
  auto mask=d.preprocessImage(input);
  cv::Mat labels,stats,centers;
  int n=cv::connectedComponentsWithStats(mask,labels,stats,centers);
  std::vector<Candidate> result;
  for(int i=1;i<n;++i){
    int x=stats.at<int>(i,0), y=stats.at<int>(i,1), w=stats.at<int>(i,2), h=stats.at<int>(i,3), area=stats.at<int>(i,4);
    if(area<200 || area>input.total()*.6 || std::min(w,h)<8 || x==0 || y==0 || x+w>=input.cols || y+h>=input.rows || std::max(double(w)/h,double(h)/w)>5)continue;
    Armor a;
    cv::compare(labels(cv::Rect(x,y,w,h)),i,a.component_mask,cv::CMP_EQ);
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(a.component_mask,contours,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE,cv::Point(x,y));
    std::vector<cv::Point> pixels;
    for(const auto &v:contours)pixels.insert(pixels.end(),v.begin(),v.end());
    if(pixels.size()<4)continue;
    a.setEnvelope(cv::minAreaRect(pixels),0);
    result.push_back({a,{x,y}});
  }
  return result;
}
int main(int argc,char **argv) {
  if(argc<2)return 2;
  const std::string root=argv[1];
  const int rounds=argc>2?std::stoi(argv[2]):80;
  Detector d;
  d.classifier=std::make_unique<NumberClassifier>(root+"/JF_vision/rm_auto_aim/armor_detector/model/lenet.onnx",root+"/JF_vision/rm_auto_aim/armor_detector/model/label.txt",.85,std::vector<std::string>{"negative"});
  cv::Mat fixture=cv::imread(root+"/JF_vision/rm_auto_aim/armor_detector/docs/digit_3.png");
  if(fixture.empty())return 3;
  cv::cvtColor(fixture,fixture,cv::COLOR_BGR2RGB);
  cv::resize(fixture,fixture,{110,178});
  cv::Mat base=cv::Mat::zeros(1080,1440,CV_8UC3);
  fixture.copyTo(base(cv::Rect(665,451,110,178)));
  std::vector<std::pair<std::string,cv::Mat>> cases;
  for(double angle:{0.,-40.,-30.,-20.,-12.,-5.,5.,12.,20.,30.,40.,85.,95.,175.,185.,265.,275.}){
    cv::Mat image;
    cv::warpAffine(base,image,cv::getRotationMatrix2D({720,540},angle,1),base.size());
    cases.emplace_back("digit_"+std::to_string(int(angle)),image);
  }
  cv::Mat clutter=cases[4].second.clone();
  for(int j=0;j<4;++j)for(int i=0;i<6;++i){
    int x=60+i*220,y=50+j*250;
    if(x>600&&x<850&&y>300&&y<700)continue;
    cv::rectangle(clutter,{x,y,60,90},{180,180,180},-1);
    cv::rectangle(clutter,{x+10,y+12,35,60},{0,0,0},-1);
  }
  cases.emplace_back("clutter_24",clutter);
  for(const auto &name: {"final_sample_digit_crop", "before_focus_final_sample_digit_crop"}) {
    const std::string path=std::string("/home/z/Documents/Codex/2026-11-11/new-chat/work/720p-scale/scale-repro/")+name+".png";
    cv::Mat crop=cv::imread(path), native=cv::Mat::zeros(1080,1440,CV_8UC3);
    if(crop.empty())return 4;
    cv::cvtColor(crop,crop,cv::COLOR_BGR2RGB);
    crop.copyTo(native(cv::Rect((1440-crop.cols)/2,(1080-crop.rows)/2,crop.cols,crop.rows)));
    for(double angle:{0.,-15.,-5.,5.,15.}){
      cv::Mat image;
      cv::warpAffine(native,image,cv::getRotationMatrix2D({720,540},angle,1),native.size());
      cases.emplace_back(std::string(name)+"_"+std::to_string(int(angle)),image);
    }
  }
  std::cout<<"{\"opencv\":\""<<CV_VERSION<<"\",\"threads\":"<<cv::getNumThreads()<<",\"rounds\":"<<rounds<<"}"<<std::endl;
  std::vector<Candidate> all;
  std::vector<double> directtimes;
  for(auto &[name,image]:cases){
    auto candidates=extractCandidates(image,d);
    if(!candidates.empty())all.push_back(candidates[0]);
    const auto result=d.detect(image);
    std::cout<<"{\"stage\":\"recognition\",\"input\":\""<<name<<"\",\"candidates\":"<<candidates.size()<<",\"accepted\":"<<result.size();
    if(!result.empty())std::cout<<",\"confidence\":"<<result[0].confidence<<",\"quarter_turns\":"<<result[0].quarter_turns_ccw;
    std::cout<<"}"<<std::endl;
  }
  if(argc>3&&std::string(argv[3])=="recognition")return 0;
  for(int k=0;k<16;++k){auto a=all[k%all.size()];classify(*d.classifier,a);}
  int count=0;
  for(int k=0;k<rounds*4;++k){
    auto a=all[k%all.size()];
    auto start=Clock::now();classify(*d.classifier,a);
    directtimes.push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());
    count+=a.armor.confidence>=.85&&a.armor.number=="3";
  }
  summary("classify","mixed_digit_angles",directtimes,count);
  for(auto &[name,image]:cases){
    if(name!="digit_0"&&name!="digit_-12"&&name!="clutter_24")continue;
    for(int k=0;k<5;++k)d.detect(image);
    std::vector<double> times;
    count=0;
    for(int k=0;k<rounds;++k){auto start=Clock::now();auto result=d.detect(image);times.push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());count+=result.size();}
    summary("detect",name,times,count);
  }
}
