import cv2,numpy as np,json,os
src='/home/z/视频/录屏/录屏 2026年11月17日 20时05分53秒.webm'
out='/home/z/桌面/shaobing/shao-bing-zimiao/log/verification/frame-local-jitter/video'
cap=cv2.VideoCapture(src); fps=cap.get(cv2.CAP_PROP_FPS)
windows=[(21,25,(900,500,1500,1000)),(36,38,(500,150,1400,1000)),(48,49,(400,200,1350,1050))]
rows=[]; debug=[]
for start,end,roi in windows:
 cap.set(cv2.CAP_PROP_POS_MSEC,start*1000)
 for t in np.arange(start,end,1/30):
  ok,frame=cap.read()
  if not ok: continue
  x0,y0,x1,y1=roi; im=frame[y0:y1,x0:x1]; b,g,r=cv2.split(im)
  white=((r>170)&(g>160)&(b>130)&(g.astype(float)<r.astype(float)*1.2)).astype('uint8')*255
  white=cv2.morphologyEx(white,cv2.MORPH_CLOSE,np.ones((7,3),np.uint8))
  n,labels,stats,cents=cv2.connectedComponentsWithStats(white)
  ids=[i for i in range(1,n) if stats[i,4]>30 and stats[i,3]>15]
  if not ids: continue
  i=max(ids,key=lambda i:stats[i,4]); pts=cv2.findNonZero((labels==i).astype('uint8'))
  # digit's own minimum enclosing rectangle defines camera-independent axes
  rect=cv2.minAreaRect(pts); (cx,cy),(rw,rh),a=rect
  if rw>rh: rw,rh=rh,rw
  else: a+=90
  a=np.radians(a); u=np.array([np.cos(a),np.sin(a)]); v=np.array([-np.sin(a),np.cos(a)])
  # choose v along digit's long dimension and u across
  v=np.array([np.cos(a),np.sin(a)]); u=np.array([v[1],-v[0]])
  # corrected: minAreaRect width direction angle a before swap corresponds long axis now
  xy=pts[:,0,:].astype(float); cen=xy.mean(axis=0); ev,evec=np.linalg.eigh(np.cov(xy.T)); v=evec[:,1]; v=v if v[1]>0 else -v; u=np.array([v[1],-v[0]]); cx,cy=cen; green=((g>70)&(g.astype(float)>r.astype(float)*1.35)&(g.astype(float)>b.astype(float)*1.22)).astype('uint8')*255
  lines=cv2.HoughLinesP(green,1,np.pi/720,threshold=max(12,int(rh*.2)),minLineLength=max(12,int(rh*.4)),maxLineGap=max(3,int(rh*.07)))
  cand=[]
  if lines is not None:
   for l in lines[:,0]:
    p=np.array(l[:2],float); q=np.array(l[2:],float); d=q-p; length=np.linalg.norm(d)
    if length<1:continue
    if abs(d@v)/length<.96:continue
    pp=np.array([(p-cen)@u,(p-cen)@v]); qq=np.array([(q-cen)@u,(q-cen)@v]); xx=(pp[0]+qq[0])/2
    if abs(xx)<rw*.25 or abs(xx)>rh*.8:continue
    if max(pp[1],qq[1]) < -rh*.2 or min(pp[1],qq[1])>rh*.2:continue
    slope=(qq[0]-pp[0])/(qq[1]-pp[1]); intercept=pp[0]-slope*pp[1]
    cand.append((length,intercept,slope,l.tolist()))
  left=sorted([c for c in cand if c[1]<0],reverse=True); right=sorted([c for c in cand if c[1]>0],reverse=True)
  row={'t':float(t),'window':start,'digit_cx':cx+x0,'digit_cy':cy+y0,'digit_w':rw,'digit_h':rh,'digit_angle':float(np.degrees(a)),'green':False}
  if left and right:
   l=left[0]; rr=right[0]; row.update(green=True,rel_center=(l[1]+rr[1])/(2*rh),rel_width=(rr[1]-l[1])/rh,angle_relative=float(np.degrees(np.arctan((l[2]+rr[2])/2))),left=l[3],right=rr[3])
  rows.append(row)
  if int(round((t-start)*30))%15==0:
   vis=im.copy();cv2.drawContours(vis,[cv2.boxPoints(rect).astype(int)],0,(255,0,0),1)
   if left and right:
    for l in [left[0][3],right[0][3]]:cv2.line(vis,tuple(l[:2]),tuple(l[2:]),(0,0,255),2)
   cv2.putText(vis,f'{t:.2f}',(10,25),cv2.FONT_HERSHEY_SIMPLEX,.7,(255,255,255),1)
   vis=cv2.resize(vis,(450,400));debug.append(vis)
with open(out+'/measure_moments.json','w') as f:json.dump(rows,f,indent=2)
if debug:
 while len(debug)%4:debug.append(np.zeros_like(debug[0]))
 cv2.imwrite(out+'/debug_moments.jpg',np.vstack([np.hstack(debug[i:i+4]) for i in range(0,len(debug),4)]))
for start,end,roi in windows:
 a=[r for r in rows if r['window']==start]; b=[r for r in a if r['green']]
 print(start,'samples',len(a),'green measurable',len(b))
 for key in ['digit_h','rel_center','rel_width','angle_relative']:
  v=np.array([r[key] for r in b]);print(key,'p5/median/p95',np.percentile(v,[5,50,95]).round(4).tolist() if len(v) else None)
