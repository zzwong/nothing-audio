"""Drive only the test app on the private X server with the simulated BlueZ bus."""
import ctypes as c
import os
import subprocess
import sys
import time

assert os.environ['DBUS_SYSTEM_BUS_ADDRESS'] == os.environ['DBUS_SESSION_BUS_ADDRESS']
assert os.environ.get('NOTHING_TEST_DISPLAY') == os.environ['DISPLAY']
x = c.CDLL('libX11.so.6')
test = c.CDLL('libXtst.so.6')
x.XOpenDisplay.restype = c.c_void_p
display = c.c_void_p(x.XOpenDisplay(None))
assert display


def click(px, py, settle=.55):
    test.XTestFakeMotionEvent(display, 0, px, py, 0)
    for pressed in (1, 0):
        test.XTestFakeButtonEvent(display, 1, pressed, 0)
        x.XSync(display, False)
        time.sleep(.06)
    time.sleep(settle)


def pixel_at(px, py):
    x.XGetImage.restype = c.c_void_p
    image = c.c_void_p(x.XGetImage(display, x.XDefaultRootWindow(display), px, py,
                                  1, 1, c.c_ulong(-1), 2))
    assert image
    pixel = x.XGetPixel(image, 0, 0) & 0xffffff
    x.XDestroyImage(image)
    return pixel


def check_transport(paused):
    # The Play triangle fills the center pixel; the Pause bars leave it light.
    pixel = pixel_at(363, 669) & 255
    assert (pixel < 100) == paused, (paused, pixel)


def drag(px, py, dx, dy):
    test.XTestFakeMotionEvent(display, 0, px, py, 0)
    test.XTestFakeButtonEvent(display, 1, 1, 0)
    x.XSync(display, False)
    time.sleep(.06)
    for step in range(1, 19):
        test.XTestFakeMotionEvent(display, 0, px + round(dx * step / 18), py + round(dy * step / 18), 0)
        x.XSync(display, False)
        time.sleep(1 / 60)
    test.XTestFakeButtonEvent(display, 1, 0, 0)
    x.XSync(display, False)
    time.sleep(.35)


def key(name, ctrl=False):
    def send(symbol, down):
        code = x.XKeysymToKeycode(display, x.XStringToKeysym(symbol))
        test.XTestFakeKeyEvent(display, code, down, 0)
    if ctrl: send(b'Control_L', 1)
    send(name, 1)
    send(name, 0)
    if ctrl: send(b'Control_L', 0)
    x.XSync(display, False)
    time.sleep(.28)


def test_window():
    root = x.XDefaultRootWindow(display)
    child = c.c_ulong()
    unused = c.c_int()
    test.XTestFakeMotionEvent(display, 0, 200, 200, 0)
    x.XSync(display, False)
    x.XQueryPointer(display, root, c.byref(c.c_ulong()), c.byref(child),
                    c.byref(unused), c.byref(unused), c.byref(unused), c.byref(unused), c.byref(unused))
    assert child.value
    x.XSetInputFocus(display, child, 1, 0)
    x.XSync(display, False)
    return child


app = subprocess.Popen(['.build/nothing-audio', 'desktop'])
try:
    time.sleep(1.2)
    assert app.poll() is None
    if sys.argv[1:] == ['--preview']:
        filename = '.build/' + os.environ['PRODUCT'] + '.png'
        subprocess.run(['import', '-window', 'root', filename], check=True)
        sys.exit(0)
    window = test_window()
    routes = subprocess.Popen(['ffmpeg', '-loglevel', 'error', '-y', '-f', 'x11grab', '-framerate', '60',
                               '-i', os.environ['DISPLAY'], '-t', '7', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '.build/routes.mp4'])
    click(60, 669)   # Cover and title both raise the displayed owner.
    click(145, 660)
    click(842, 669)
    subprocess.run(['import', '-window', 'root', '.build/sources.png'], check=True)
    click(720, 562)  # Pin the paused browser despite Spotify playing.
    check_transport(paused=True)
    click(407, 669)
    click(842, 669)
    click(720, 526)  # Restore automatic selection.
    check_transport(paused=False)
    click(884, 669)
    subprocess.run(['import', '-window', 'root', '.build/outputs.png'], check=True)
    click(720, 598)  # Speakers. Subsequent dial gestures must still target the headset.
    assert routes.wait(timeout=5) == 0
    subprocess.run(['import', '-window', 'root', '.build/before.png'], check=True)
    film = subprocess.Popen(['ffmpeg', '-loglevel', 'error', '-y', '-f', 'x11grab', '-framerate', '60',
                             '-i', os.environ['DISPLAY'], '-t', '16.5', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '.build/controls.mp4'])
    time.sleep(.35)
    check_transport(paused=False)
    for paused in (True, False):
        click(363, 669, settle=.20)
        check_transport(paused)
        time.sleep(.35)
    click(407, 669)
    click(319, 669)
    click(624, 669)
    drag(161, 393, 0, 22)
    click(161, 495)
    click(852, 150)
    click(550, 266)
    click(818, 368)
    click(898, 450)
    click(898, 502)
    click(898, 554)
    click(241, 542)
    click(855, 203)
    drag(431, 203, 13, -45)
    drag(621, 203, -12, 45)
    drag(812, 203, 0, -30)
    click(900, 436)
    key(b'z', ctrl=True)  # Undo the Q step, leaving three graph gestures.
    click(900, 436)
    subprocess.run(['import', '-window', 'root', '.build/eq-edited.png'], check=True)
    click(829, 534)
    assert film.wait(timeout=8) == 0
    subprocess.run(['import', '-window', 'root', '.build/after.png'], check=True)
    click(855, 203)
    key(b'Escape')
    # 694 is the default content height after the Wayland title bar.
    for w, h in [(940, 694), (380, 480), (520, 730)]:
        x.XResizeWindow(display, window, w, h)
        x.XSync(display, False)
        time.sleep(.45)
        # Check the Source button and the gutter below the pinned dock.
        px, py = {940: (842, 638), 380: (290, 444), 520: (430, 682)}[w]
        assert pixel_at(px, py-13) == pixel_at(px, py+13) == 0x2b2b30, (w, h)
        assert pixel_at(px, h-4) == 0x141416, (w, h)
        subprocess.run(['import', '-window', 'root', '-crop', f'{w}x{h}+0+0', '+repage', f'.build/narrow-{w}.png'], check=True)
    assert app.poll() is None
finally:
    app.terminate()
    app.wait(timeout=5)
