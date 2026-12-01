// Standalone copied-current deskew preparation plus real LeNet same-frame batching.
// Does not link or modify production detector/classifier, nor read camera frames.
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/core/ocl.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
using Clock=std::chrono::steady_clock;
struct Candidate {cv::Mat mask; std::array<cv::Point2f,4> corners;};
struct Prediction {int label=-1,turn=0; float confidence=0;};
// Identical arithmetic to current number_classifier.cpp deskewInput, origin=(0,0).
cv::Mat patch(const Candidate &a,int turns) {
 const auto &base=a.corners;
 const auto tl=base[(turns+1)%4];
 const auto h=base[(turns+2)%4]-tl,v=base[turns]-tl;
 const double width=cv::norm(h),height=cv::norm(v);
 const auto ux=h/width,uy=v/height,sx=(h+ux)/20,sy=(v+uy)/28;
 const auto offset=tl-(ux+uy)*.5f+(sx+sy)*.5f;
 const cv::Matx23d inverse(sx.x,sy.x,offset.x,sx.y,sy.y,offset.y);
 cv::Mat p,n;
 cv::warpAffine(a.mask,p,inverse,{20,28},cv::INTER_LINEAR|cv::WARP_INVERSE_MAP,cv::BORDER_CONSTANT,0);
 cv::copyMakeBorder(p,n,0,0,4,4,cv::BORDER_CONSTANT,0);
 return n;
}
std::vector<Candidate> fixtures(const std::string &root) {
 std::vector<Candidate> all;
 std::vector<std::string> names={root+"/JF_vision/rm_auto_aim/armor_detector/docs/digit_3.png",
 "/home/z/Documents/Codex/2026-11-11/new-chat/work/720p-scale/scale-repro/final_sample_digit_crop.png",
 "/home/z/Documents/Codex/2026-11-11/new-chat/work/720p-scale/scale-repro/before_focus_final_sample_digit_crop.png"};
 for(const auto &name:names) {
  auto image=cv::imread(name); if(image.empty())throw std::runtime_error("fixture missing: "+name);
  if(name==names.front())cv::resize(image,image,{110,178});
  cv::Mat base=cv::Mat::zeros(600,600,CV_8UC3);
  image.copyTo(base(cv::Rect((600-image.cols)/2,(600-image.rows)/2,image.cols,image.rows)));
  for(double angle:{0.,-40.,-30.,-20.,-12.,-5.,5.,12.,20.,30.,40.,85.,95.,175.,185.,265.,275.}) {
   cv::Mat rotated,hsv,mask,labels,stats,centers;
   cv::warpAffine(base,rotated,cv::getRotationMatrix2D({300,300},angle,1),base.size());
   cv::cvtColor(rotated,hsv,cv::COLOR_BGR2HSV);
   cv::inRange(hsv,cv::Scalar(0,0,75),cv::Scalar(179,90,255),mask);
   cv::morphologyEx(mask,mask,cv::MORPH_CLOSE,cv::Mat::ones(3,3,CV_8U));
   const int count=cv::connectedComponentsWithStats(mask,labels,stats,centers);
   int best=0;for(int i=1;i<count;++i)if(stats.at<int>(i,4)>stats.at<int>(best,4)||best==0)best=i;
   if(!best)throw std::runtime_error("no component");
   cv::Rect roi(stats.at<int>(best,0),stats.at<int>(best,1),stats.at<int>(best,2),stats.at<int>(best,3));
   Candidate a;cv::compare(labels(roi),best,a.mask,cv::CMP_EQ);
   std::vector<std::vector<cv::Point>> contours;cv::findContours(a.mask,contours,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);
   std::vector<cv::Point> pixels;for(const auto &c:contours)pixels.insert(pixels.end(),c.begin(),c.end());
   cv::Point2f raw[4];cv::minAreaRect(pixels).points(raw);
   // Same permutation search as Armor::setEnvelope(turns=0).
   float xmin=raw[0].x,xmax=xmin,ymin=raw[0].y,ymax=ymin;
   for(auto p:raw){xmin=std::min(xmin,p.x);xmax=std::max(xmax,p.x);ymin=std::min(ymin,p.y);ymax=std::max(ymax,p.y);}
   const std::array<cv::Point2f,4> target={{{xmin,ymax},{xmin,ymin},{xmax,ymin},{xmax,ymax}}};
   std::array<int,4> order{0,1,2,3},bestorder=order;double minimum=1e100;
   do{double cost=0;for(int i=0;i<4;++i)cost+=cv::norm(raw[order[i]]-target[i]);if(cost<minimum){minimum=cost;bestorder=order;}}
   while(std::next_permutation(order.begin(),order.end()));
   for(int i=0;i<4;++i)a.corners[i]=raw[bestorder[i]];
   all.push_back(a);
  }
 }
 return all;
}
class Runner {
 cv::dnn::Net net; std::mutex mutex; const std::vector<std::string> &labels;
public:
 int chunk;
 Runner(const std::string &model,int n,const std::vector<std::string> &l):net(cv::dnn::readNetFromONNX(model)),labels(l),chunk(n) {
  net.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
 }
 std::vector<Prediction> run(const std::vector<Candidate> &all,int count,int offset,cv::Mat *raw=nullptr) {
  std::vector<Prediction> results;results.reserve(count);std::vector<cv::Mat> outputs;
  for(int start=0;start<count;start+=chunk) {
   const int n=std::min(chunk,count-start);
   std::vector<cv::Mat> inputs;inputs.reserve(n*4);
   for(int j=0;j<n;++j){const auto &a=all[(offset+start+j)%all.size()];
    std::vector<cv::Point2f> points(a.corners.begin(),a.corners.end());
    if(!cv::isContourConvex(points)||cv::contourArea(points,true)<=1)throw std::runtime_error("invalid fixture");
    for(int k=0;k<4;++k)if(cv::norm(a.corners[k]-a.corners[(k+1)%4])<1)throw std::runtime_error("short fixture");
    for(int k=0;k<4;++k)inputs.push_back(patch(a,k));
   }
   const auto blob=cv::dnn::blobFromImages(inputs,1./255.);
   cv::Mat output;
   {const std::lock_guard<std::mutex> lock(mutex);net.setInput(blob);output=net.forward().clone();}
   if(output.total()!=n*4*labels.size())throw std::runtime_error("batch output shape");
   output=output.reshape(1,n*4);
   if(raw)outputs.push_back(output);
   for(int j=0;j<n;++j){Prediction result;
    for(int k=0;k<4;++k){double score;cv::Point id;cv::minMaxLoc(output.row(j*4+k),nullptr,&score,nullptr,&id);
     if(!std::isfinite(score)||labels[id.x]=="negative"||labels[id.x]=="base")continue;
     if(score>result.confidence){result.confidence=float(score);result.label=id.x;result.turn=k;}
    }
    results.push_back(result);
   }
  }
  if(raw)cv::vconcat(outputs,*raw);
  return results;
 }
};
double pct(std::vector<double> v,double q){std::sort(v.begin(),v.end());return v[std::min(v.size()-1,size_t(std::ceil(q*v.size())-1))];}
volatile double sink=0;
int main(int argc,char **argv) {
 if(argc<4)return 2;
 std::string root=argv[1];int threads=std::stoi(argv[2]),rounds=std::stoi(argv[3]);
 cv::setNumThreads(threads);cv::ocl::setUseOpenCL(false);
 const auto all=fixtures(root);
 std::vector<std::string> labels;std::ifstream f(root+"/JF_vision/rm_auto_aim/armor_detector/model/label.txt");std::string s;while(std::getline(f,s))labels.push_back(s);
 std::vector<Runner*> methods;for(int n:{1,2,3})methods.push_back(new Runner(root+"/JF_vision/rm_auto_aim/armor_detector/model/lenet.onnx",n,labels));
 std::cout<<std::setprecision(10);
 std::cout<<"{\"type\":\"metadata\",\"opencv\":\""<<CV_VERSION<<"\",\"threads\":"<<cv::getNumThreads()<<",\"rounds\":"<<rounds<<",\"warmup_frames_per_method_workload\":30,\"fixture_candidates\":"<<all.size()<<",\"backend\":\"OPENCV\",\"target\":\"CPU\",\"includes\":\"geometry_validation+deskew4+blob+setInput+forward+clone+decode\",\"scope\":\"classifier_only_same_frame\"}"<<std::endl;
 std::mt19937 random(170011);
 for(int count:{1,2,3,8,16,64}) {
  double maxraw=0,maxconf=0;int labelmismatch=0,turnmismatch=0;size_t compared=0;
  // Multiple offsets exercise mixed samples and each dynamic remainder shape.
  for(int offset=0;offset<51;offset+=3){cv::Mat reference;auto a=methods[0]->run(all,count,offset,&reference);
   for(int method=1;method<3;++method){cv::Mat output;auto b=methods[method]->run(all,count,offset,&output);
    maxraw=std::max(maxraw,cv::norm(reference,output,cv::NORM_INF));
    for(int j=0;j<count;++j){maxconf=std::max(maxconf,double(std::abs(a[j].confidence-b[j].confidence)));labelmismatch+=a[j].label!=b[j].label;turnmismatch+=a[j].turn!=b[j].turn;}
    compared+=reference.total();
   }
  }
  std::cout<<"{\"type\":\"equivalence\",\"candidates\":"<<count<<",\"raw_float_values_compared\":"<<compared<<",\"max_abs_output_diff\":"<<maxraw<<",\"max_abs_confidence_diff\":"<<maxconf<<",\"label_mismatches\":"<<labelmismatch<<",\"orientation_mismatches\":"<<turnmismatch<<",\"pass_1e_5\":"<<((maxraw<=1e-5&&maxconf<=1e-5&&!labelmismatch&&!turnmismatch)?"true":"false")<<"}"<<std::endl;
  for(auto *m:methods)for(int r=0;r<30;++r)m->run(all,count,r);
  std::array<std::vector<double>,3> samples;std::array<int,3> order{0,1,2};
  for(int r=0;r<rounds;++r){std::shuffle(order.begin(),order.end(),random);
   for(int m:order){const auto begin=Clock::now();auto result=methods[m]->run(all,count,r%all.size());
    const double elapsed=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();samples[m].push_back(elapsed);sink+=result[0].confidence;
   }
  }
  for(int m=0;m<3;++m){const auto &v=samples[m];
   std::cout<<"{\"type\":\"timing\",\"candidates\":"<<count<<",\"candidate_chunk\":"<<m+1<<",\"orientation_batch_max\":"<<4*(m+1)<<",\"forward_calls\":"<<(count+m)/(m+1)<<",\"samples\":"<<v.size()<<",\"p50_ms\":"<<pct(v,.5)<<",\"p95_ms\":"<<pct(v,.95)<<",\"p99_ms\":"<<pct(v,.99)<<",\"mean_ms\":"<<std::accumulate(v.begin(),v.end(),0.)/v.size()<<"}"<<std::endl;
  }
 }
 for(auto *m:methods)delete m;
}
