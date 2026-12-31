"""Two clients on a private bus: the second must not steal the first's profile."""
import json
import os
import subprocess
import time

assert os.environ['DBUS_SYSTEM_BUS_ADDRESS'] == os.environ['DBUS_SESSION_BUS_ADDRESS']
cli = '.build/nothing-audio'
primary = subprocess.Popen([cli, 'status', '--json'], stdout=subprocess.PIPE)
for _ in range(100):
    if subprocess.run(['busctl', '--user', '--quiet', 'status', 'io.github.zzwong.NothingAudio.Control'],
                      stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0:
        break
    time.sleep(.01)
else:
    raise RuntimeError('first client did not claim the bus name')
other = subprocess.run([cli, 'anc', 'off', '--json'], capture_output=True, timeout=3)
assert other.returncode == 1 and 'busy' in json.loads(other.stdout)['error']
stdout, _ = primary.communicate(timeout=4)
assert primary.returncode == 1 and 'No model' in json.loads(stdout)['error']
print('ok concurrent write refused')
