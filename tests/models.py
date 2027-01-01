"""Check profile selection through the actual CLI and isolated BlueZ peer."""
import json
import os
import subprocess


MODELS = {
    'Nothing Ear (1)': 'B181', 'Nothing Ear (2)': 'B155', 'Nothing Ear (stick)': 'B157',
    'Nothing Ear (a)': 'B162 B183', 'Nothing Ear': 'B171', 'Nothing Ear (open)': 'B174',
    'Nothing Ear (3)': 'B173 B201', 'Nothing Ear (3a)': 'B190',
    'Nothing Headphone (1)': 'B170', 'Nothing Headphone (1) Pro': 'B192',
    'Nothing Headphone (a)': 'B186 B198', 'CMF Headphone Pro': 'B175',
    'CMF Neckband Pro': 'B164', 'CMF Buds': 'B168', 'CMF Buds Pro': 'B163',
    'CMF Buds Pro 2': 'B172 B187 B195', 'CMF Buds 2': 'B179 B197',
    'CMF Buds 2 Plus': 'B184', 'CMF Buds 2a': 'B185', 'CMF Buds Neo': 'B193',
    'CMF Clip Pro': 'B189',
}


def run(model, *args, writes=0, failure=False, scenario=''):
    cmd = ['dbus-run-session', '--', '/usr/bin/python3', 'tests/bluez.py',
           '.build/nothing-audio', *args, '--json']
    proc = subprocess.run(cmd, env=dict(os.environ, PRODUCT=model, FIXTURE=scenario,
                          WRITES=str(writes)), timeout=12, text=True, stdout=subprocess.PIPE)
    assert proc.returncode == int(failure), (model, args, proc.returncode, proc.stdout)
    status = json.loads(proc.stdout)
    if args[0] == '--window': status = status['status']
    assert bool(status['error']) == failure, (model, args, status)
    return status


for name, ids in MODELS.items():
    for model in ids.split():
        offline = json.loads(subprocess.check_output([
            '.build/nothing-audio', 'capabilities', '--model', model, '--json']))
        assert offline['name'] == name and offline['model'] == model and offline['offline']
        s = run(model, 'status')
        assert (s['model'], s['name']) == (model, name), s
        assert s['editable'] == (model in ('B170', 'B192'))
        assert (s['anc'] == 'unknown') == (model in ('B174', 'B189'))
        if 'Headphone' in name or 'Neckband' in name:
            assert s['left'] == s['right'] == s['case_battery'] == -1
        elif model == 'B201':
            assert (s['left'], s['right'], s['case_battery']) == (-1, 100, -1)
        else:
            assert (s['left'], s['right'], s['case_battery'], s['charging']) == (95, 70, 10, 16)
        assert run(model, 'latency', 'on', writes=1)['latency'] == 'on'
        print('ok', model, name)

for model, command, value in [('B155', 'dual', 'on'), ('B164', 'dual', 'on'),
        ('B174', 'anc', 'high'), ('B189', 'anc', 'off'), ('B163', 'anc', 'adaptive'),
        ('B181', 'anc', 'mid'), ('B185', 'anc', 'low'), ('B186', 'wear', 'on'),
        ('B198', 'spatial', 'tracking'), ('B175', 'eq', 'bass'), ('B171', 'eq', 'rock'),
        ('B189', 'eq', 'pop'), ('B195', 'apply-curve', '{}')]:
    assert 'not supported' in run(model, command, value, failure=True)['error']
assert run('B157', 'status', scenario='old')['anc'] == 'unknown'
assert run('B170', 'spatial', 'tracking', writes=1)['spatial'] == 'tracking'
assert run('B198', 'spatial', 'concert', writes=1)['spatial'] == 'concert'
assert run('B175', 'eq', 'classical', writes=1)['eq'] == 'classical'
assert run('B171', 'eq', 'bass', writes=1)['eq'] == 'bass'
assert run('B181', 'anc', 'low', writes=1)['anc'] == 'low'
for state in ['unpaired', 'foreign']:
    assert not run('B170', 'status', failure=True, scenario=state)['connected']
assert run('B170', '--window', '12', 'anc', 'low', failure=True)['error'] == 'Changed'
print('ok unsupported actions, legacy framing, model-specific writes, target changes')
