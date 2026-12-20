"""Run Hocket's player, transport, project, display and renderer host checks."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--sdk', required=True, type=Path)
sdk = parser.parse_args().sdk.resolve()
checks = Path(__file__).resolve().parent
sys.path.insert(0, str(sdk))
from tooling import firmware, native

machine = checks.parent / 'hocket'
profile, machines, _ = native.configuration([{'path': str(machine)}])
services = native.selected_services(profile, machines)
site = next(p for p in profile['patches'] if p.get('address') == '0x8d51c7a6')
for active, expected in ((services, 'sdk_hprobe_render'), (services | {'idle'}, 'sdk_hprobe_render'),
                         ({'idle'}, 'sdk_idle_render')):
    assert firmware.hook_symbol(site, active) == expected
# SDK 1.46 service choices must be exclusive at the one shared note start.
starts = [p for p in profile['patches'] if p.get('service') == 'hocket_note_start']
assert len(starts) == 1
start = starts[0]
assert 'hocket_note_start' in services and 'tone_pitch' not in services
assert firmware.hook_symbol(start, services) == 'sdk_hprobe_emit_hook'
assert not firmware.patch_active(start, firmware.active_services(profile, ['player']))
assert firmware.hook_symbol(start, firmware.active_services(profile, ['tonePitch'])) == 'sdk_tone_start_hook'
pitch = {'path': str(sdk / 'tests/fixtures/machines/probetones')}
hocket = {'path': str(machine)}
pitch_profile, pitch_machines, _ = native.configuration([pitch])
pitch_services = native.selected_services(pitch_profile, pitch_machines)
assert 'tone_pitch' in pitch_services and 'hocket_probe' not in pitch_services
for entries in ([hocket, pitch], [pitch, hocket]):
    try:
        native.configuration(entries)
    except ValueError as exc:
        assert 'Hocket and a player requiring tonePitch' in str(exc), exc
    else:
        raise AssertionError('The configuration silently accepted two conflicting pitch services')
print('PASS: Hocket only, tonePitch only and both mixed collection orders.')
subprocess.run([sys.executable, sdk / 'sdk.py', 'test', '--machine', machine, '--no-cpu'], check=True)
for name in ('clocked_playback', 'project_state'):
    subprocess.run([sys.executable, checks / (name + '.py'), '--sdk', sdk], check=True)

with tempfile.TemporaryDirectory() as folder:
    binary = Path(folder) / 'check'
    for name, flags in (('pitch_axis', []), ('voice_probe', []), ('voice_probe', ['-DHOCKET_TEST_IDLE'])):
        subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2', '-Wall', '-Werror',
                        '-I' + str(sdk / 'sdk/include'), '-I' + str(sdk / 'sdk/platform/opxy-1.2.1'),
                        *flags, checks / (name + '.cpp'), '-o', binary], check=True)
        subprocess.run([binary], check=True)
