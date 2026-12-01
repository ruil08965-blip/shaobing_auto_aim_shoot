from pathlib import Path
import json,shlex,subprocess,sys
r=Path('/home/z/桌面/shaobing/shao-bing-zimiao');o=r/'log/verification/angle-rescue-075/benchmark'
lines=(r/'build/armor_detector/CMakeFiles/test_angle_rescue.dir/flags.make').read_text().splitlines()
includes=shlex.split(next(x.split('=',1)[1] for x in lines if x.startswith('CXX_INCLUDES =')))
build=(r/'build/armor_detector').resolve()
cmd=['/usr/bin/c++','-O3','-std=c++17',*includes,str(o/'probe.cpp'),'-L'+str(build),'-Wl,-rpath,'+str(build),'-larmor_detector','-lopencv_dnn','-lopencv_imgcodecs','-lopencv_imgproc','-lopencv_core','-o',str(o/'probe')]
p=subprocess.run(cmd,text=True,capture_output=True);(o/'build.log').write_text(p.stdout+p.stderr)
if p.returncode:raise SystemExit(p.stderr[-3000:])
p=subprocess.run([str(o/'probe'),str(r/'JF_vision/rm_auto_aim/armor_detector'),str(o),*sys.argv[1:]],text=True,capture_output=True)
(o/'stderr.log').write_text(p.stderr)
if p.returncode:raise SystemExit(str(p.returncode)+' '+p.stderr[-2000:])
summary=json.loads(p.stdout)
summary['scope']='Paired isolated Detector::detect benchmark, full1440x1080 images, identical classifier threshold.75 and current model. Excludes camera, ROS transport, TF, PnP and preview. Controlled fixtures are not live recall/false-positive-rate evidence.'
(o/('summary-capacity.json' if len(sys.argv)>1 else 'summary.json')).write_text(json.dumps(summary,indent=2))
print(json.dumps(summary,indent=2))
