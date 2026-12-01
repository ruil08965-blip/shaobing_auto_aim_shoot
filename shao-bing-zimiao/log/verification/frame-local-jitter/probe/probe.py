import cv2,numpy as np,json,time,glob
from pathlib import Path
cv2.setNumThreads(1)
out=Path('log/verification/frame-local-jitter/probe')
rng=np.random.default_rng(20261117)
def field(im,t=75,s=90):
 h=cv2.cvtColor(im,cv2.COLOR_BGR2HSV).astype(np.float32)
 return np.minimum(h[:,:,2]-t,s-h[:,:,1])
def contour(m):
 c,_=cv2.findContours(m,cv2.RETR_EXTERNAL,cv2.CHAIN_APPROX_NONE)
 return max(c,key=cv2.contourArea) if c else None
def rectpts(p): return cv2.boxPoints(cv2.minAreaRect(np.asarray(p,np.float32))).astype(float)
def err(a,b): return min(np.sqrt(np.mean(np.sum((np.roll(a,k,axis=0)-b)**2,axis=1))) for k in range(4))
def methods(im,t=75):
 f=field(im,t); m=(f>=0).astype('uint8')*255;m=cv2.morphologyEx(m,cv2.MORPH_CLOSE,np.ones((3,3),np.uint8));c=contour(m)
 if c is None:return {}
 p=c[:,0,:];r={'base':rectpts(p)}
 c2=contour(cv2.morphologyEx(m,cv2.MORPH_OPEN,np.ones((3,3),np.uint8)))
 if c2 is not None:r['open3']=rectpts(c2)
 r['approx1']=rectpts(cv2.approxPolyDP(c,1,True))
 # Dense interpolated threshold boundary. Preserve 3x3-closed component; only move boundary sites with real original threshold crossings.
 q=[]
 for dx,dy in [(1,0),(-1,0),(0,1),(0,-1)]:
  x=p[:,0];y=p[:,1];xx=np.clip(x+dx,0,m.shape[1]-1);yy=np.clip(y+dy,0,m.shape[0]-1)
  a=f[y,x];b=f[yy,xx];valid=(m[yy,xx]==0)&(a>=0)&(b<0)
  k=np.clip(a[valid]/(a[valid]-b[valid]),0,1)
  q.append(np.c_[x[valid]+dx*k,y[valid]+dy*k])
 q=np.concatenate(q)
 if len(q)>3:r['subpixel']=rectpts(q)
 return r
im=cv2.imread('JF_vision/rm_auto_aim/armor_detector/docs/digit_3.png');im=cv2.copyMakeBorder(im,32,32,32,32,cv2.BORDER_CONSTANT,value=(20,0,0))
# Ground truth uses 4x interpolation and the original digit; generated transforms are known, independent single frames.
f=field(im);high=cv2.resize(f,None,fx=4,fy=4,interpolation=cv2.INTER_LINEAR);cc=contour((high>=0).astype('uint8')*255)
gt=rectpts(cc)/4-np.array([.375,.375])
res={}
for scale in [.2,.35,.7]:
 for case in ['phase','noise','threshold','blur','spikes']:
  samples={};times={}
  for i in range(80):
   ang=17.;M=cv2.getRotationMatrix2D((im.shape[1]/2,im.shape[0]/2),ang,scale);M[:,2]+=np.array([160-im.shape[1]/2,160-im.shape[0]/2])+rng.uniform(-.5,.5,2)
   a=cv2.warpAffine(im,M,(320,320),flags=cv2.INTER_LINEAR,borderValue=(20,0,0));t=75
   if case=='noise':a=np.clip(a.astype(float)+rng.normal(0,4,a.shape),0,255).astype('uint8')
   if case=='threshold':t=75+rng.uniform(-8,8)
   if case=='blur':a=cv2.GaussianBlur(a,(5,5),rng.uniform(.3,1.2))
   if case=='spikes':
    mask=(field(a)>=0).astype('uint8');c=contour(mask);p=c[rng.integers(len(c)),0];cv2.circle(a,tuple(p),1,(200,200,200),-1)
   truth=gt@M[:,:2].T+M[:,2]
   st=time.perf_counter();rr=methods(a,t);duration=time.perf_counter()-st
   for k,b in rr.items():
    align=min((np.roll(b,j,axis=0) for j in range(4)),key=lambda bb:np.sum((bb-truth)**2));samples.setdefault(k,[]).append((align-truth).ravel())
  report={}
  for k,v in samples.items():
   v=np.array(v);report[k]={'corner_rmse_px':float(np.sqrt(np.mean(v*v)*2)),'centered_jitter_px':float(np.sqrt(np.mean((v-v.mean(0))**2)*2)),'bias_px':float(np.sqrt(np.mean(v.mean(0)**2)*2))}
  res[str(scale)+' '+case]=report
# raw images: run same synthetic translation stress on largest eligible 20..350px white components, no groundtruth target identification.
raw=[]
for path in glob.glob('log/follow_capture_20261031_202928/*raw.png')[:3]:
 a=cv2.imread(path);m=(field(a)>=0).astype('uint8');n,l,s,c=cv2.connectedComponentsWithStats(m)
 candidates=[i for i in range(1,n) if 25<s[i,4]<60000 and 10<s[i,2]<350 and 10<s[i,3]<350 and s[i,0]>8 and s[i,1]>8]
 for idx in sorted(candidates,key=lambda i:s[i,4],reverse=True)[:2]:
  x,y,w,h,area=s[idx];crop=a[y-8:y+h+8,x-8:x+w+8];reference=methods(crop).get('base')
  if reference is None:continue
  rr={}
  for z in range(60):
   shift=rng.uniform(-.5,.5,2);M=np.c_[np.eye(2),shift];b=cv2.warpAffine(crop,M,(crop.shape[1],crop.shape[0]),borderValue=(0,0,0));b=np.clip(b.astype(float)+rng.normal(0,2,b.shape),0,255).astype('uint8')
   for k,box in methods(b).items():
    box-=shift;box=min((np.roll(box,j,axis=0) for j in range(4)),key=lambda bb:np.sum((bb-reference)**2));rr.setdefault(k,[]).append(box.ravel())
  raw.append({'file':path,'roi':[int(x),int(y),int(w),int(h)],'area':int(area),'jitter':{k:float(np.sqrt(np.mean((np.array(v)-np.mean(v,axis=0))**2)*2)) for k,v in rr.items()}})
# per-candidate Python timings include method bundles; isolated repeat timing below
small=cv2.resize(im,None,fx=.35,fy=.35);tim=[]
for _ in range(200):
 st=time.perf_counter();methods(small);tim.append((time.perf_counter()-st)*1000)
result={'synthetic':res,'raw_crops_unlabelled':raw,'python_all_four_methods_ms_median':float(np.median(tim)),'notes':'Ground truth: min-area rectangle of 4x bilinear HSV threshold field (no closing), transformed analytically. Digit boundary touches original crop; 32px padding. Centered jitter subtracts per-regime bias. Single-frame 17deg rotation, random subpixel translation. Raw crops are unlabelled and may not be target.'}
(out/'results.json').write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2))
