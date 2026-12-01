import json
import hashlib
import pathlib
import shlex
import subprocess

root = pathlib.Path('/home/z/桌面/shaobing/shao-bing-zimiao')
scratch = pathlib.Path(__file__).resolve().parent
inputs = [
    'JF_vision/rm_auto_aim/armor_detector/include/armor_detector/preview_overlay.hpp',
    'JF_vision/rm_auto_aim/armor_detector/include/armor_detector/preview_image.hpp',
    'JF_vision/rm_auto_aim/armor_detector/src/armor_detector.cpp',
]
def hashes():
    return {p: hashlib.sha256((root / p).read_bytes()).hexdigest() for p in inputs}

before = hashes()
for relative in inputs:
    (scratch / ('snapshot_' + pathlib.Path(relative).name)).write_bytes((root / relative).read_bytes())
commands = json.loads((root / 'build/armor_detector/compile_commands.json').read_text())
production = next(x['command'] for x in commands if x['file'].endswith('/number_classifier.cpp'))
flags = shlex.split(production)
flags = flags[1:flags.index('-o')]
cmd = [
    '/usr/bin/c++', *flags, str(scratch / 'preview_benchmark.cpp'),
    str(root / 'install/armor_detector/lib/libarmor_detector.so'),
    *[f'/usr/lib/x86_64-linux-gnu/libopencv_{name}.so' for name in ['core', 'imgproc', 'imgcodecs', 'dnn']],
    '-Wl,-rpath,/usr/lib/x86_64-linux-gnu',
    '-Wl,-rpath,' + str(root / 'install/armor_detector/lib'),
    '-o', str(scratch / 'preview_benchmark')]
(scratch / 'compile_command.json').write_text(json.dumps(cmd, ensure_ascii=False, indent=2) + '\n')
subprocess.run(cmd, check=True)
(scratch / 'build_provenance.json').write_text(json.dumps({
    'source_sha256_before_compile': before,
    'source_sha256_after_compile': hashes(),
    'compiler_version': subprocess.check_output(['/usr/bin/c++', '--version'], text=True),
}, ensure_ascii=False, indent=2) + '\n')
print(scratch / 'preview_benchmark')
