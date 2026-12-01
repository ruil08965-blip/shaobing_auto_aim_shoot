#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <random>
#include <string>
#include <vector>
#include <opencv2/opencv.hpp>
#include "armor_detector/armor_detector.hpp"
using namespace fyt::auto_aim;
using Clock = std::chrono::steady_clock;
struct Scene { std::string name; cv::Mat image; };
Detector detector(const std::string & root, bool rescue) {
  Detector d;
  d.classifier = std::make_unique<NumberClassifier>(root+"/model/lenet.onnx",root+"/model/label.txt",0.75,std::vector<std::string>{"negative"});
  d.angle_rescue_enabled=rescue;
  return d;
}
cv::Mat fixture(const std::string & root, bool binary) {
  auto image=cv::imread(root+"/docs/digit_3.png");
  if(image.empty())throw std::runtime_error("fixture missing");
  cv::cvtColor(image,image,cv::COLOR_BGR2RGB);
  if(binary){cv::cvtColor(image,image,cv::COLOR_RGB2GRAY);cv::threshold(image,image,100,255,cv::THRESH_BINARY);cv::cvtColor(image,image,cv::COLOR_GRAY2RGB);}
  cv::copyMakeBorder(image,image,60,60,60,60,cv::BORDER_CONSTANT,0);
  return image;
}
cv::Mat canvas(const cv::Mat & digit, cv::Point origin) {
  cv::Mat image=cv::Mat::zeros(1080,1440,CV_8UC3);
  digit.copyTo(image(cv::Rect(origin,digit.size())));return image;
}
double percentile(std::vector<double> values, double fraction) {
  std::sort(values.begin(),values.end());return values[static_cast<size_t>(fraction*(values.size()-1))];
}
int main(int argc,char ** argv) {
  if(argc!=3 && argc!=4)return 2;
  const std::string root=argv[1],out=argv[2];
  cv::Mat small;cv::resize(fixture(root,false),small,{},.4,.4);
  cv::Mat normal3=cv::Mat::zeros(1080,1440,CV_8UC3);
  for(int i=0;i<3;++i)small.copyTo(normal3(cv::Rect({200+400*i,420},small.size())));
  const auto binary=fixture(root,true);cv::Mat shear;
  cv::warpAffine(binary,shear,cv::Matx23d(1,0,40,-1,1,250),{800,900});
  auto broken=binary.clone();broken(cv::Rect(0,238,broken.cols,5)).setTo(0);
  cv::Mat noise=cv::Mat::zeros(1080,1440,CV_8UC3);
  for(int x : {200,650,1100})cv::rectangle(noise,cv::Rect(x,420,12,120),{255,255,255},-1);
  std::vector<Scene> scenes{{"empty",cv::Mat::zeros(1080,1440,CV_8UC3)},{"normal1",canvas(small,{630,420})},{"normal3",normal3},{"shear1",canvas(shear,{320,80})},{"broken1",canvas(broken,{560,300})},{"negative_bars",noise}};
  cv::Mat gray;cv::cvtColor(shear,gray,cv::COLOR_RGB2GRAY);
  std::vector<cv::Point> pixels;cv::findNonZero(gray,pixels);
  auto bounds=cv::boundingRect(pixels);bounds.x-=15;bounds.y-=15;bounds.width+=30;bounds.height+=30;
  bounds=bounds&cv::Rect(0,0,shear.cols,shear.rows);const auto clipped=shear(bounds);
  for(int count : {2,3}){
    cv::Mat image=cv::Mat::zeros(1080,1440,CV_8UC3);
    for(int index=0;index<count;++index)clipped.copyTo(image(cv::Rect({120+400*index,200},clipped.size())));
    scenes.push_back({count==2?"shear2":"shear3_cap2",image});
  }
  if(argc==4)scenes.erase(scenes.begin(),scenes.begin()+6);
  auto baseline=detector(root,false),rescued=detector(root,true);
  const int warmup=30,rounds=200;std::mt19937 rng(20261119);
  std::cout<<"{\"opencv\":\""<<CV_VERSION<<"\",\"opencv_threads\":"<<cv::getNumThreads()<<",\"rounds\":"<<rounds<<",\"warmup\":"<<warmup<<",\"threshold\":0.75,\"scenes\":[";
  bool comma=false;
  for(const auto & scene:scenes){
    cv::imwrite(out+"/"+scene.name+".png",scene.image);
    auto before=baseline.detect(scene.image);auto after=rescued.detect(scene.image);
    double best=0;for(const auto & a:after)best=std::max(best,double(a.confidence));
    for(int n=0;n<warmup;++n){baseline.detect(scene.image);rescued.detect(scene.image);}
    std::vector<double> timing[2];
    for(int n=0;n<rounds;++n){int first=rng()%2;for(int k=0;k<2;++k){int mode=first^k;auto start=Clock::now();auto result=(mode?rescued:baseline).detect(scene.image);const double elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();timing[mode].push_back(elapsed);if(result.size()!=(mode?after.size():before.size()))return 3;}}
    if(comma)std::cout<<",";comma=true;
    std::cout<<"{\"name\":\""<<scene.name<<"\",\"before_count\":"<<before.size()<<",\"after_count\":"<<after.size()<<",\"after_confidence\":"<<best;
    for(int mode=0;mode<2;++mode)std::cout<<",\""<<(mode?"enabled":"disabled")<<"\":{\"median_ms\":"<<percentile(timing[mode],.5)<<",\"p95_ms\":"<<percentile(timing[mode],.95)<<"}";
    std::cout<<"}";
  }
  std::cout<<"]}\n";
}
