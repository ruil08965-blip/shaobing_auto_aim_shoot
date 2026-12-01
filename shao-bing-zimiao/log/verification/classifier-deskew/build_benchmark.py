import json, pathlib, shlex, subprocess, sys
root=pathlib.Path('/home/z/桌面/shaobing/shao-bing-zimiao')
scratch=pathlib.Path(__file__).parent
mode=sys.argv[1]
source=scratch/'baseline' if mode=='baseline' else root/'JF_vision/rm_auto_aim/armor_detector'
commands=json.loads((root/'build/armor_detector/compile_commands.json').read_text())
flags=shlex.split(next(x['command'] for x in commands if x['file'].endswith('/number_classifier.cpp')))
flags=flags[1:flags.index('-o')]
original=str(root/'JF_vision/rm_auto_aim/armor_detector/include')
flags=[x.replace(original,str(source/'include')) for x in flags]
libs=shlex.split(subprocess.check_output(['pkg-config','--libs','opencv4'],env={'PATH':'/usr/bin:/bin','PKG_CONFIG_LIBDIR':'/usr/lib/x86_64-linux-gnu/pkgconfig:/usr/share/pkgconfig'},text=True))
cmd=['/usr/bin/c++',*flags,*(['-DNEW_CLASSIFIER'] if mode!='baseline' else []),str(scratch/'benchmark.cpp'),*[str(source/'src'/x) for x in ['number_classifier.cpp','armor_detector.cpp','digit_template_matcher.cpp']],*libs,'-lfmt','-ltbb','-o',str(scratch/f'benchmark_{mode}')]
subprocess.run(cmd,check=True)
print(scratch/f'benchmark_{mode}')
