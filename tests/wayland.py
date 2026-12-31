"""Use only an isolated, headless Mutter instance and its virtual pointer."""
import dbus
import os
import re
import subprocess
import sys
import time
from pathlib import Path

runtime = Path(os.environ['XDG_RUNTIME_DIR'])
assert runtime == Path(os.environ['HOME']) and runtime.name.startswith('nb-mutter-')
assert os.environ['DBUS_SYSTEM_BUS_ADDRESS'] == os.environ['DBUS_SESSION_BUS_ADDRESS']
assert not os.environ.get('DISPLAY')
with (runtime / 'mutter.log').open('w') as log:
    server = subprocess.Popen(['mutter', '--headless', '--wayland', '--no-x11',
                               '--wayland-display=nb-test', '--virtual-monitor=1280x1024'], stderr=log)
try:
    for _ in range(100):
        if (runtime / 'nb-test').exists(): break
        time.sleep(.05)
    time.sleep(.4)
    bus = dbus.SessionBus()
    service = 'org.gnome.Mutter.RemoteDesktop'
    assert bus.get_unix_user(service) == os.getuid()
    pid = bus.call_blocking('org.freedesktop.DBus', '/org/freedesktop/DBus', 'org.freedesktop.DBus',
                            'GetConnectionUnixProcessID', 's', (service,))
    assert pid == server.pid
    root = dbus.Interface(bus.get_object(service, '/org/gnome/Mutter/RemoteDesktop'), service)
    pointer = dbus.Interface(bus.get_object(service, root.CreateSession()), service + '.Session')
    pointer.Start()
    trace = runtime / 'client.log'
    with trace.open('w') as log:
        app = subprocess.Popen([sys.argv[1], 'desktop'], env=dict(os.environ, WAYLAND_DISPLAY='nb-test',
                               WAYLAND_DEBUG='client'), stderr=log)
    try:
        time.sleep(1.6)
        def move(x, y):
            pointer.NotifyPointerMotionRelative(float(x), float(y))
            time.sleep(.12)
        def location():
            events = re.findall(r'wl_pointer[#@]\d+\.(?:motion|enter)\(.*?, ([\d.-]+), ([\d.-]+)\)', trace.read_text())
            assert events, 'no pointer focus'
            return tuple(map(float, events[-1]))
        move(-2000, -2000)
        move(460, 320)
        x, y = location()
        move(120-x, 20-y)
        print('before press', location())
        pointer.NotifyPointerButton(272, True)
        time.sleep(.1)
        move(115, 70)
        pointer.NotifyPointerButton(272, False)
        time.sleep(.3)
        move(1, 1)
        x, y = location()
        print('after drag', x, y)
        assert 'xdg_toplevel' in trace.read_text() and '.move(wl_seat' in trace.read_text()
        assert abs(x-121) < 5 and abs(y-21) < 5, 'surface did not move with pointer'
        move(876-x, 20-y)
        pointer.NotifyPointerButton(272, True)
        pointer.NotifyPointerButton(272, False)
        time.sleep(.4)
        assert '.set_maximized()' in trace.read_text(), 'maximize did not reach the compositor'
        move(-2000, -2000)
        move(1254, 20)
        # Mutter can still be animating the maximize while input is routed.
        # Confirm client-local coordinates instead of clicking a resize edge.
        for _ in range(8):
            x, y = location()
            if abs(x - 1254) < 6 and abs(y - 20) < 6: break
            move(1254-x, 20-y)
        else:
            raise AssertionError(('close button not reached', location()))
        print('close', location())
        pointer.NotifyPointerButton(272, True)
        pointer.NotifyPointerButton(272, False)
        assert app.wait(timeout=3) == 0
    finally:
        app.terminate()
        app.wait(timeout=5)
        pointer.Stop()
finally:
    server.terminate()
    server.wait(timeout=5)
