"""Run under dbus-run-session. Never use the real system bus or radio."""
import os
import socket
import struct
import subprocess
import sys
import threading
import dbus
import dbus.service
import dbus.mainloop.glib
from gi.repository import GLib

os.environ['DBUS_SYSTEM_BUS_ADDRESS'] = os.environ['DBUS_SESSION_BUS_ADDRESS']
dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
name = dbus.service.BusName('org.bluez', bus, do_not_queue=True)
path = '/org/bluez/hci0/dev_01_02_03_04_05_06'
uuid = 'aeac4a03-dff5-498f-843a-34487cf133eb'
loop = GLib.MainLoop()


def crc(buf):
    v = 65535
    for b in buf:
        v ^= b
        for _ in range(8):
            v = (v >> 1) ^ (0xa001 if v & 1 else 0)
    return struct.pack('<H', v)


scenario = os.getenv('FIXTURE', '')
model = os.getenv('PRODUCT', 'BFFF' if scenario == 'other' else 'B192')
legacy = model == 'B181'
single_unit = model in ('B164', 'B170', 'B175', 'B186', 'B192', 'B198')
listening = model in 'B168 B172 B175 B179 B184 B185 B187 B189 B193 B195 B197'.split()
wear, anc = 1, 1
seen = []
bluez_calls = []
settings = {0xc01f: b'\x00', 0xc04c: bytes([int(scenario == 'advanced')]),
            0xc04f: b'\x00\x00', 0xc041: b'\x02', 0xc027: b'\x00', 0xc042: b'1.0.1.43'}
settings[0xc04d] = bytes(110)
settings[0xc007] = bytes([1, 6, 74] if single_unit else [3, 3, 70, 2, 95, 4, 138])
if model == 'B201': settings[0xc007] = bytes([1, 3, 100])
if model == 'B157' and scenario != 'old': settings[0xc042] = b'1.0.2.18'
if listening:
    del settings[0xc01f]
    settings[0xc050] = bytes([1])
updates = {0xf010: (0xc01f, [bytes([n]) for n in range(4)]),
           0xf052: (0xc04f, [b'\x00\x00', b'\x01\x00', b'\x01\x01']),
           0xf040: (0xc041, [b'\x01', b'\x02']), 0xf01a: (0xc027, [b'\x00', b'\x01'])}
if model not in ('B170', 'B192'):
    updates[0xf010] = (0xc01f, [bytes([n, 0]) for n in range(4)])
if model in ('B175', 'B186', 'B198'):
    updates[0xf052] = (0xc04f, [bytes([n, 0]) for n in (0, 2, 3)])
if listening: updates[0xf01d] = (0xc050, [bytes([n, 0]) for n in range(1, 6)])
if scenario == 'unsupported': settings[0xc04f] = b'\x03\x00'
writes = []


def peer(sock):
    global wear, anc
    with sock:
        while header := sock.recv(8, socket.MSG_WAITALL):
            _, control, cmd, n, seq = struct.unpack('<BHHHB', header)
            assert control == (0x140 if legacy else 0x160)
            seen.append(cmd)
            tail = sock.recv(n, socket.MSG_WAITALL) + bytes(2) if legacy else sock.recv(n + 2, socket.MSG_WAITALL)
            if not legacy: assert crc(header + tail[:-2]) == tail[-2:]
            if scenario == 'timeout': continue
            if cmd in settings:
                assert tail[:-2] == (b'\x00' if cmd == 0xc04d else b'')
                data = settings[cmd]
            elif cmd == 0xf050:
                assert n == 110 and tail[:2] == bytes([0, 8])
                for i in range(8):
                    kind, gain, freq, q = struct.unpack_from('<Bfff', tail, 6 + i * 13)
                    assert kind == 1 and abs(gain) <= 6 and 20 <= freq <= 20000 and .1 <= q <= 10
                writes.append((cmd, tail[:-2]))
                if scenario != 'ignore':
                    settings[0xc04d] = tail[:-2]
                    settings[0xc04c] = b'\x01'
                data = b''
            elif cmd == 0xf04f:
                assert tail[:-2] == b'\x00'
                settings[0xc04c] = b'\x00'
                writes.append((cmd, tail[:-2]))
                data = b''
            elif cmd in updates:
                key, permitted = updates[cmd]
                writes.append((cmd, tail[:-2]))
                assert tail[:-2] in permitted
                if scenario != 'ignore': settings[key] = tail[:-2]
                data = b'\x00' if cmd == 0xf01a else b''
            elif cmd in (0xf004, 0xf00f):
                writes.append((cmd, tail[1]))
                if cmd == 0xf004:
                    assert tail[:2] == bytes([1, 1]) and n == 3 and tail[2] in (0, 1)
                    if scenario != 'ignore': wear = tail[2]
                    data = b''
                else:
                    assert n == 3 and tail[0] == 1 and tail[2] == 0 and tail[1] in (1, 2, 3, 4, 5, 7)
                    if scenario != 'ignore': anc = tail[1]
                    data = bytes([0])
            else:
                assert tail[:-2] == (bytes([3]) if cmd == 0xc01e else b'')
                data = {0xc01c: bytes.fromhex(model)[::-1],
                        0xc00e: bytes([1, 1, wear]), 0xc01e: bytes([1, anc, 0, 2, 1, 0])}[cmd]
            buf = struct.pack('<BHHHB', 85, control, cmd & 32767, len(data), seq) + data
            sock.sendall(buf[:4])
            sock.sendall(buf[4:] if legacy else buf[4:] + crc(buf))


class BlueZ(dbus.service.Object):
    @dbus.service.method('org.freedesktop.DBus.ObjectManager', out_signature='a{oa{sa{sv}}}')
    def GetManagedObjects(self):
        bluez_calls.append('discover')
        label = 'Nothing ear (1)' if legacy else 'Renamed Bluetooth audio'
        obj = {'org.bluez.Device1': dict(Name=label,
               Connected=scenario != 'offline', Paired=scenario != 'unpaired',
               UUIDs=[uuid if scenario != 'foreign' else '0000110b-0000-1000-8000-00805f9b34fb'])}
        return {path: obj, path + '_2': obj} if scenario == 'two' else {path: obj}

    @dbus.service.method('org.freedesktop.DBus.Properties', in_signature='ss', out_signature='v')
    def Get(self, iface, prop):
        return dbus.Byte(74)

    @dbus.service.method('org.bluez.ProfileManager1', in_signature='osa{sv}', sender_keyword='sender')
    def RegisterProfile(self, profile, service, options, sender=None):
        bluez_calls.append('register')
        assert service == uuid and options['Role'] == 'client' and not options['AutoConnect']
        self.client = bus.get_object(sender, profile, introspect=False)

    @dbus.service.method('org.bluez.Device1', in_signature='s', async_callbacks=('ok', 'error'))
    def ConnectProfile(self, service, ok, error):
        assert service == uuid
        a, b = socket.socketpair()
        threading.Thread(target=peer, args=(b,), daemon=True).start()
        self.client.NewConnection(dbus.ObjectPath(path), dbus.types.UnixFd(a.fileno()),
                                  dbus.Dictionary({}, signature='sv'), dbus_interface='org.bluez.Profile1',
                                  reply_handler=ok, error_handler=error)
        a.close()


class Fixture(BlueZ):
    SUPPORTS_MULTIPLE_OBJECT_PATHS = True


fixture = Fixture(bus, '/')
fixture.add_to_connection(bus, '/org/bluez')
fixture.add_to_connection(bus, path)
if os.getenv('TEST_MPRIS'):
    from player import Player
    music = Player('spotify', True)
    browser = Player('browser', False)
    browser.tracks[0] = 'Inactive browser'
proc = subprocess.Popen(sys.argv[1:])
GLib.child_watch_add(proc.pid, lambda pid, code: (setattr(proc, 'returncode', os.waitstatus_to_exitcode(code)), loop.quit()))
loop.run()
if scenario in ('foreign', 'unpaired', 'offline', 'two'): assert not seen
if '--dry-run' in sys.argv[2:]: assert not bluez_calls and not seen
if sys.argv[2:3] == ['battery']: assert 'register' not in bluez_calls and not seen
if scenario == 'other': assert seen == [0xc01c]
if model in ('B174', 'B189') or (model == 'B157' and scenario == 'old'): assert 0xc01e not in seen
if model not in ('B170', 'B192'): assert 0xc04d not in seen
if model in ('B174', 'B175', 'B185', 'B186', 'B189', 'B198'): assert 0xc00e not in seen
if listening: assert 0xc01f not in seen
if 'WRITES' in os.environ and len(writes) != int(os.environ['WRITES']):
    print('Unexpected writes:', writes, file=sys.stderr)
    sys.exit(3)
if os.getenv('TEST_MPRIS') == '1':
    assert music.actions == ['Raise', 'Raise', 'Pause', 'Play', 'Next', 'Previous', 'SetPosition'], music.actions
    assert 85000000 < music.position < 95000000, music.position
    assert settings[0xc04c] == b'\x01'
    curve = settings[0xc04d]
    assert struct.unpack_from('<ff', curve, 7) == (3, 48)
    assert struct.unpack_from('<ff', curve, 7 + 3 * 13) == (-3, 426)
    gain, hz, q = struct.unpack_from('<fff', curve, 7 + 6 * 13)
    assert (gain, hz, round(q, 1)) == (2, 6300, 1.1), (gain, hz, q)
    assert browser.actions == ['Next'], browser.actions
sys.exit(proc.returncode)
