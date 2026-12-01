#!/usr/bin/env python3
"""Build standalone benchmark against system OpenCV 4.5.4; do not build production."""
import pathlib, subprocess
base = pathlib.Path(__file__).resolve().parent
command = ['/usr/bin/c++', '-O3', '-DNDEBUG', '-std=c++17', '-I/usr/include/opencv4', str(base/'benchmark.cpp'),
           *[f'/usr/lib/x86_64-linux-gnu/libopencv_{name}.so' for name in ['core','imgproc','imgcodecs','dnn']],
           '-Wl,-rpath,/usr/lib/x86_64-linux-gnu', '-pthread', '-o', str(base/'benchmark')]
subprocess.run(command, check=True)
print(base/'benchmark')
