#!/usr/bin/env python3
"""Compare a private Wayland compositor's screenshot with Flanker's source image.

Requires sway and grim. Uses the normal GPU by default; --software selects Mesa.
No windows, input events or settings are sent to the running desktop session.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time


def stop(process):
    if process is not None and process.poll() is None:
        process.terminate()
        try:
            process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait(timeout=5)


def ppm(path):
    with path.open('rb') as image:
        header = []
        while len(header) < 4:
            line = image.readline()
            if not line:
                raise RuntimeError(f'Truncated PPM: {path}')
            header.extend(line.split(b'#', 1)[0].split())
        if header != [b'P6', b'640', b'480', b'255']:
            raise RuntimeError(f'Unexpected image dimensions/format: {header}')
        pixels = image.read()
    if len(pixels) != 640 * 480 * 3:
        raise RuntimeError(f'Truncated image: {path}')
    return pixels


def mission_window(node):
    if node.get('name') == 'Su-27 Flanker C++ — Choose a mission':
        return node['id']
    for child in node.get('nodes', []) + node.get('floating_nodes', []):
        found = mission_window(child)
        if found is not None:
            return found
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    parser.add_argument('--sway', default='sway')
    parser.add_argument('--grim', default='grim')
    parser.add_argument('--software', action='store_true')
    args = parser.parse_args()
    binary = args.binary.resolve(strict=True)
    for program in (args.sway, args.grim, 'swaymsg'):
        if not shutil.which(program):
            parser.error(f'Required test tool not found: {program}')

    # Unix-domain socket names have a short maximum length. Keep this outside
    # potentially long build paths and separate from the user's runtime dir.
    with tempfile.TemporaryDirectory(prefix='flanker-display-', dir='/tmp') as temporary:
        root = Path(temporary)
        config = root / 'sway.conf'
        config.write_text('output HEADLESS-1 mode 640x480\n'
                          'default_border none\ndefault_floating_border none\nxwayland disable\n')
        env = os.environ.copy()
        for key in ('DISPLAY', 'WAYLAND_DISPLAY', 'SWAYSOCK', 'DBUS_SESSION_BUS_ADDRESS'):
            env.pop(key, None)
        env.update(XDG_RUNTIME_DIR=temporary, XDG_CONFIG_HOME=str(root / 'config'),
                   XDG_DATA_HOME=str(root / 'data'), XDG_CACHE_HOME=str(root / 'cache'),
                   XDG_SESSION_TYPE='wayland', WLR_BACKENDS='headless',
                   WLR_RENDERER='pixman' if args.software else 'gles2',
                   WLR_RENDERER_ALLOW_SOFTWARE='1', WLR_LIBINPUT_NO_DEVICES='1')
        if args.software:
            env['LIBGL_ALWAYS_SOFTWARE'] = '1'
        compositor = application = None
        with (root / 'sway.log').open('w+') as compositor_log, (root / 'flanker.log').open('w+') as app_log:
            try:
                compositor = subprocess.Popen([args.sway, '-c', str(config)], env=env,
                                              stdout=compositor_log, stderr=compositor_log)
                deadline = time.monotonic() + 10
                while True:
                    sockets = [p for p in root.glob('wayland-*') if p.is_socket()]
                    ipc = list(root.glob('sway-ipc*.sock'))
                    if sockets and ipc:
                        break
                    if compositor.poll() is not None or time.monotonic() >= deadline:
                        raise RuntimeError('Private Wayland compositor did not start')
                    time.sleep(.05)
                env.update(WAYLAND_DISPLAY=sockets[0].name, SWAYSOCK=str(ipc[0]))
                source = root / 'source.ppm'
                application = subprocess.Popen([str(binary), '--no-sound', '--scale', '1',
                                                '--capture', str(source)], env=env,
                                               stdout=app_log, stderr=app_log)
                while True:
                    tree = subprocess.run(['swaymsg', '-t', 'get_tree', '-r'], env=env,
                                          capture_output=True, text=True, check=True, timeout=5)
                    window = mission_window(json.loads(tree.stdout))
                    if window is not None:
                        break
                    if application.poll() is not None or time.monotonic() >= deadline:
                        raise RuntimeError('Mission browser did not appear')
                    time.sleep(.05)
                # Allow the compositor to consume several frames. Do not read
                # GL pixels here: that can flush commands and hide this bug.
                time.sleep(.25)
                displayed = root / 'displayed.ppm'
                subprocess.run([args.grim, '-t', 'ppm', str(displayed)], env=env, check=True, timeout=5)
                subprocess.run(['swaymsg', f'[con_id={window}] kill'], env=env,
                               capture_output=True, check=True, timeout=5)
                if application.wait(timeout=5) != 0:
                    raise RuntimeError('Flanker did not close cleanly')
                expected, actual = ppm(source), ppm(displayed)
                if len(set(expected)) < 4:
                    raise RuntimeError('Source image is blank')
                if actual != expected:
                    mismatches = sum(actual[i:i+3] != expected[i:i+3] for i in range(0, len(actual), 3))
                    raise RuntimeError(f'Compositor image differs from source: {mismatches}/307200 pixels')
                print('Wayland presentation: all 307200 displayed pixels match the mission browser')
            except Exception:
                for label, log in [('compositor', compositor_log), ('application', app_log)]:
                    log.flush()
                    log.seek(0)
                    print(f'{label} log:\n{log.read()[-4000:]}')
                raise
            finally:
                stop(application)
                stop(compositor)


if __name__ == '__main__':
    main()
