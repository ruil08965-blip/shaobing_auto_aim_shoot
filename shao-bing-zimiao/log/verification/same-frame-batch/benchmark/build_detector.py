import json,pathlib,shlex,subprocess
root=pathlib.Path('/home/z/桌面/shaobing/shao-bing-zimiao')
scratch=pathlib.Path(__file__).resolve().parent
commands=json.loads((root/'build/armor_detector/compile_commands.json').read_text())
flags=shlex.split(next(x['command'] for x in commands if x['file'].endswith('/number_classifier.cpp')))
flags=flags[1:flags.index('-o')]
# Existing compile flags are exact production headers; no production source compiled here.
cmd=['/usr/bin/c++',*flags,str(scratch/'detector_benchmark.cpp'),str(root/'install/armor_detector/lib/libarmor_detector.so'),
     *[f'/usr/lib/x86_64-linux-gnu/libopencv_{name}.so' for name in ['core','imgproc','imgcodecs','dnn']],
     '-Wl,-rpath,/usr/lib/x86_64-linux-gnu','-Wl,-rpath,'+str(root/'install/armor_detector/lib'),
     '-o',str(scratch/'detector_benchmark')]
subprocess.run(cmd,check=True)
print(scratch/'detector_benchmark')
