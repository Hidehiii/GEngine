"""Check bounded final-swapchain triangle captures on Vulkan, using isolated assets."""
import argparse
import csv
import os
from pathlib import Path
import re
import shutil
import subprocess
import time

from D3D12QueueRegression import sample


def run(executable, root, directory, dedicated, case, seconds, constant_pair=False):
    directory.mkdir(parents=True, exist_ok=True)
    shutil.copytree(root / 'Example/FrameGraphTriangle/Assets', directory / 'Assets', dirs_exist_ok=True)
    if case == 'split':
        shutil.copyfile(root / 'Tests/Fixtures/ColorCoherenceSplit.gasset',
                        directory / 'Assets/Shaders/FrameGraphTriangle.gasset')
    config = (root / 'Example/FrameGraphTriangle/Config.ini').read_text(encoding='utf-8-sig')
    config, count = re.subn(r'GraphicsAPI: [123]', 'GraphicsAPI: 2', config)
    if count != 1:
        raise RuntimeError('Expected exactly one API selection')
    config, count = re.subn(r'VSync: [01]', 'VSync: 1', config)
    if count != 1:
        raise RuntimeError('Expected exactly one VSync selection')
    (directory / 'Config.ini').write_text(config, encoding='utf-8')
    env = {k: v for k, v in os.environ.items() if not k.startswith('GENGINE_')}
    env.update(GENGINE_VULKAN_TRIANGLE_PRESENT_CHECK='1',
               GENGINE_VULKAN_DEDICATED_QUEUES=str(int(dedicated)),
               GENGINE_EXAMPLE_NO_REPLACEMENT='1')
    if constant_pair:
        env['GENGINE_EXAMPLE_CONSTANT_COLOR_PAIR'] = '1'
    if seconds and case != 'early':
        env['GENGINE_EXAMPLE_SECONDS'] = str(seconds)
    else:
        env['GENGINE_EXAMPLE_FRAME_LIMIT'] = '8' if case == 'early' else '1200'
    counters = []
    start = time.monotonic()
    with (directory / 'stdout.log').open('wb') as out, (directory / 'stderr.log').open('wb') as err:
        process = subprocess.Popen([str(executable)], cwd=directory, env=env, stdout=out, stderr=err)
        try:
            while process.poll() is None:
                elapsed = time.monotonic() - start
                runtime_log = directory / 'Logs/GEngine.log'
                if case == 'split' and runtime_log.exists() and 'Triangle present coherence failed:' in runtime_log.read_text(encoding='utf-8', errors='replace'):
                    break
                if elapsed > max(45, seconds + 30):
                    raise RuntimeError(f'Timed out: {directory}')
                value = sample(process)
                if value:
                    counters.append((elapsed, *value))
                time.sleep(0.05)
        finally:
            if process.poll() is None:
                process.kill()
            process.wait()
    (directory / 'exit-code.txt').write_text(str(process.returncode), encoding='utf-8')
    with (directory / 'memory.csv').open('w', newline='', encoding='utf-8') as out:
        writer = csv.writer(out)
        writer.writerow(('seconds', 'handles', 'private_bytes'))
        writer.writerows(counters)
    log = (directory / 'Logs/GEngine.log').read_text(encoding='utf-8', errors='replace')
    if 'Validation layer:' in log:
        raise RuntimeError(f'Native validation diagnostics: {directory}')
    if case == 'split':
        if not process.returncode or 'Triangle present coherence failed:' not in log:
            raise RuntimeError(f'Injected final-image split was not detected: {directory}')
        print(f'PASS {directory.name}: injected split detected, exit {process.returncode}', flush=True)
        return
    if process.returncode:
        raise RuntimeError(f'Runtime failed, exit={process.returncode}: {directory}')
    if 'presentMode=FIFO (2), vsync=true' not in log or 'requesting normal shutdown.' not in log:
        raise RuntimeError(f'Mode/shutdown evidence missing: {directory}')
    if case == 'early':
        if 'Triangle present archive incomplete:' not in log or 'Triangle present coherence passed:' in log:
            raise RuntimeError(f'Early exit was falsely accepted: {directory}')
    else:
        required = ('Triangle present coherence passed: 32 final-image samples',
                    'Triangle present archive released all readback buffers.')
        if any(marker not in log for marker in required) or log.count('readback passed after 119 frames.') != 3:
            raise RuntimeError(f'Archive/readbacks incomplete: {directory}')
        with (directory / 'Logs/TrianglePresent/pixels.csv').open(newline='') as inp:
            rows = list(csv.DictReader(inp))
        if len(rows) != 32 or any(int(row['mismatched']) for row in rows):
            raise RuntimeError(f'Invalid final-image statistics: {directory}')
        if {int(row['presentation']) for row in rows} != set(range(1, 963, 31)):
            raise RuntimeError(f'Incorrect sample cadence: {directory}')
        if constant_pair:
            if 'Constant color-pair presentation verified: high=60, low=60, stable resources; original color updates=120.' not in log:
                raise RuntimeError(f'Constant variants/cadence not exercised: {directory}')
            formats = re.findall(r'Vulkan swapchain created:.*format=(\d+)', log)
            srgb = formats and int(formats[-1]) in (43, 50)
            def encode(value):
                if srgb:
                    value = 12.92 * value if value <= 0.0031308 else 1.055 * value ** (1 / 2.4) - 0.055
                return round(value * 255)
            for row in rows:
                expected = (encode(0.15 if int(row['presentation']) % 2 else 0.95), encode(0.45), encode(0.12))
                if any(abs(int(row[channel]) - value) > 1 for channel, value in zip(('red', 'green', 'blue'), expected)):
                    raise RuntimeError(f'Incorrect final constant color/parity: {row}')
    duration = time.monotonic() - start
    steady = [row for row in counters if 5 <= row[0] <= duration - 1 and row[1] > 0]
    summary = (f'; steady handles {steady[0][1]}->{steady[-1][1]}, '
               f'private bytes {steady[0][2]}->{steady[-1][2]}') if len(steady) > 1 else ''
    print(f'PASS {directory.name}: {case}, FIFO, exit 0, {time.monotonic()-start:.1f}s{summary}', flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    parser.add_argument('--logs', required=True, type=Path)
    parser.add_argument('--backend', choices=('shared', 'dedicated', 'both'), default='both')
    parser.add_argument('--case', choices=('normal', 'split', 'early'), default='normal')
    parser.add_argument('--seconds', type=int, default=0, help='Bounded timed run, 4..60 seconds; default 1200 frames')
    parser.add_argument('--constant-pair', action='store_true', help='Verify literal presentation colors and per-frame parity')
    args = parser.parse_args()
    if args.seconds and not 4 <= args.seconds <= 60:
        parser.error('--seconds must be 4 through 60')
    if args.constant_pair and args.case != 'normal':
        parser.error('--constant-pair requires --case normal')
    executable = args.executable.resolve()
    if not executable.is_file():
        parser.error('Executable does not exist')
    for dedicated in (False, True):
        name = 'dedicated' if dedicated else 'shared'
        if args.backend not in ('both', name):
            continue
        run(executable, Path(__file__).resolve().parents[1], args.logs.resolve() / name,
            dedicated, args.case, args.seconds, args.constant_pair)


if __name__ == '__main__':
    main()
