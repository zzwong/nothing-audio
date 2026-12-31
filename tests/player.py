"""MPRIS peers on the desktop test's private D-Bus."""
import dbus
import dbus.service
from gi.repository import GLib

PLAYER = 'org.mpris.MediaPlayer2.Player'


class Player(dbus.service.Object):
    def __init__(self, name, playing):
        self.bus = dbus.SessionBus(private=True)
        self.name = dbus.service.BusName('org.mpris.MediaPlayer2.' + name, self.bus)
        super().__init__(self.bus, '/org/mpris/MediaPlayer2')
        self.identity = name.title()
        self.playing = playing
        self.tracks = ['Paper Satellites', 'A long title with accents — Après la pluie, une nuit de décembre']
        self.index = 0
        self.position = 32000000
        self.actions = []

    @dbus.service.method('org.freedesktop.DBus.Properties', in_signature='s', out_signature='a{sv}')
    def GetAll(self, interface):
        assert interface == PLAYER
        return {'PlaybackStatus': 'Playing' if self.playing else 'Paused',
                'CanSeek': True,
                'Metadata': dbus.Dictionary({'xesam:title': self.tracks[self.index],
                                             'mpris:trackid': '/track/' + str(self.index),
                                             'mpris:length': dbus.UInt64(180000000),
                                             'xesam:artist': ['North Avenue']}, signature='sv'),
                'CanGoNext': True, 'CanGoPrevious': True, 'CanPlay': True,
                'CanPause': True, 'CanControl': True}

    @dbus.service.method('org.freedesktop.DBus.Properties', in_signature='ss', out_signature='v')
    def Get(self, interface, name):
        if interface == 'org.mpris.MediaPlayer2':
            if name == 'Identity': return self.identity
            if name == 'CanRaise': return self.identity == 'Spotify'
        assert name == 'Position' and interface == PLAYER
        return dbus.Int64(self.position)

    @dbus.service.method('org.mpris.MediaPlayer2')
    def Raise(self):
        assert self.identity == 'Spotify'
        self.actions.append('Raise')

    @dbus.service.method(PLAYER, in_signature='ox')
    def SetPosition(self, track, position):
        assert track == '/track/' + str(self.index)
        self.actions.append('SetPosition')
        self.position = position

    @dbus.service.method(PLAYER)
    def Play(self):
        self.actions.append('Play')
        self.playing = True

    @dbus.service.method(PLAYER)
    def Pause(self):
        self.actions.append('Pause')
        # Some players acknowledge Pause before GetAll reflects the change.
        GLib.timeout_add(75, lambda: setattr(self, 'playing', False))

    @dbus.service.method(PLAYER)
    def Next(self):
        self.actions.append('Next')
        self.index = 1

    @dbus.service.method(PLAYER)
    def Previous(self):
        self.actions.append('Previous')
        self.index = 0
