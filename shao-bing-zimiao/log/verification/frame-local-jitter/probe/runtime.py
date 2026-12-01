import cv2,numpy as np,time,json
from pathlib import Path
cv2.setNumThreads(1)
p=Path('log/verification/frame-local-jitter/probe');exec((p/'probe.py').read_text().split("im=cv2.imread('JF_vision")[0])
im=cv2.imread('JF_vision/rm_auto_aim/armor_detector/docs/digit_3.png');im=cv2.copyMakeBorder(im,32,32,32,32,cv2.BORDER_CONSTANT,value=(20,0,0));im=cv2.resize(im,None,fx=.35,fy=.35)
f=field(im);mask=(f>=0).astype('uint8')*255;mask=cv2.morphologyEx(mask,cv2.MORPH_CLOSE,np.ones((3,3),np.uint8))
def base():
 c,_=cv2.findContours(mask,cv2.RETR_EXTERNAL,cv2.CHAIN_APPROX_SIMPLE);return cv2.minAreaRect(max(c,key=cv2.contourArea))
def subpixel():
 c=contour(mask);p=c[:,0,:];q=[]
 for dx,dy in [(1,0),(-1,0),(0,1),(0,-1)]:
  x=p[:,0];y=p[:,1];xx=np.clip(x+dx,0,mask.shape[1]-1);yy=np.clip(y+dy,0,mask.shape[0]-1);a=f[y,x];b=f[yy,xx];valid=(mask[yy,xx]==0)&(a>=0)&(b<0);k=a[valid]/(a[valid]-b[valid]);q.append(np.c_[x[valid]+dx*k,y[valid]+dy*k])
 return cv2.minAreaRect(np.concatenate(q).astype('float32'))
r={}
for name,fn in [('baseline_preprocessed',base),('subpixel_preprocessed',subpixel)]:
 for _ in range(100):fn()
 ts=[]
 for _ in range(1000):
  st=time.perf_counter();fn();ts.append((time.perf_counter()-st)*1000)
 r[name]={'median_ms':float(np.median(ts)),'p95_ms':float(np.percentile(ts,95))}
r['scope']='Python/OpenCV, one ~100x147 crop, preprocessing excluded; candidate also needs dense contour and original HSV field, no classifier or detector inference. Not C++ target timing.'
(p/'runtime.json').write_text(json.dumps(r,indent=2));print(json.dumps(r,indent=2))
