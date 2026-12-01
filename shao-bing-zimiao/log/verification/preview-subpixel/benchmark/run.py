import datetime
import hashlib
import json
import os
import pathlib
import subprocess

scratch = pathlib.Path(__file__).resolve().parent
root = scratch.parents[3]
binary = scratch / 'preview_benchmark'
library = root / 'install/armor_detector/lib/libarmor_detector.so'
def state():
    return {
        'utc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'loadavg': pathlib.Path('/proc/loadavg').read_text().strip(),
        'library_sha256': hashlib.sha256(library.read_bytes()).hexdigest(),
    }

environment = {
    'uname': list(os.uname()),
    'cpu_count': os.cpu_count(),
    'cpu_affinity': sorted(os.sched_getaffinity(0)),
    'cpu_models': sorted(set(line.split(':', 1)[1].strip() for line in
        pathlib.Path('/proc/cpuinfo').read_text().splitlines() if line.startswith('model name'))),
    'linkage': subprocess.check_output(['ldd', str(binary)], text=True),
    'command': [str(binary), str(scratch), '500'],
    'concurrent_load_note': 'Existing runtime processes were left alone. Parent may compile during this run; CPU was not isolated or pinned.',
    'start': state(),
}
with (scratch / 'run.jsonl').open('w') as output:
    subprocess.run(environment['command'], stdout=output, check=True)
environment['end'] = state()
(scratch / 'environment.json').write_text(json.dumps(environment, ensure_ascii=False, indent=2) + '\n')
print((scratch / 'run.jsonl').read_text())
