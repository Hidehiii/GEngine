"""Run isolated GPU ownership/retirement regressions without flashing presentation."""
import argparse
import csv
import os
from pathlib import Path
import re
import shutil
import subprocess
import time
from D3D12QueueRegression import sample


def run(executable, directory, api, dedicated, epochs, exclusive, pool=False):
    root=Path(__file__).resolve().parents[1]
    directory.mkdir(parents=True,exist_ok=True)
    shutil.copytree(root/'Example/FrameGraphTriangle/Assets',directory/'Assets',dirs_exist_ok=True)
    config=(root/'Example/FrameGraphTriangle/Config.ini').read_text(encoding='utf-8-sig')
    config=re.sub(r'GraphicsAPI: [123]',f'GraphicsAPI: {api}',config)
    config=re.sub(r'VSync: [01]','VSync: 1',config)
    (directory/'Config.ini').write_text(config,encoding='utf-8')
    env={k:v for k,v in os.environ.items() if not k.startswith('GENGINE_')}
    env.update(GENGINE_EXAMPLE_LIFETIME_CHECK='1',GENGINE_LIFETIME_EPOCHS=str(epochs),
               GENGINE_EXAMPLE_FRAME_LIMIT=str(epochs*32+24),GENGINE_VULKAN_DEDICATED_QUEUES=str(int(dedicated)),
               GENGINE_D3D12_DEBUG_LAYER='1')
    if exclusive:
        env.update(GENGINE_VULKAN_EXCLUSIVE_TRANSFER_IMAGES='1',GENGINE_VULKAN_EXCLUSIVE_COMPUTE_BUFFERS='1')
    if pool: env['GENGINE_EXAMPLE_POOL_CHECK']='1'
    samples=[]
    start=time.monotonic()
    with (directory/'stdout.log').open('wb') as out, (directory/'stderr.log').open('wb') as err:
        process=subprocess.Popen([str(executable)],cwd=directory,env=env,stdout=out,stderr=err)
        try:
            while process.poll() is None:
                if time.monotonic()-start>150:
                    raise RuntimeError(f'Timed out: {directory}')
                counters=sample(process)
                if counters: samples.append((time.monotonic()-start,*counters))
                logpath=directory/'Logs/GEngine.log'
                if logpath.exists():
                    log=logpath.read_text(encoding='utf-8',errors='replace')
                    errors=[line for line in log.splitlines() if ('[error]' in line or '[critical]' in line)
                            and "Render graph contains a cycle at pass 'Producer'." not in line
                            and "Render graph contains a cycle at pass 'DisjointRangeWriter'." not in line
                            and "Render graph contains a cycle at pass 'DisjointRangeWriter'." not in line
                            and 'Buffer performance warning:' not in line]
                    if errors: raise RuntimeError(f'Runtime diagnostic: {errors[-1]}')
                time.sleep(.1)
        finally:
            if process.poll() is None: process.kill()
            process.wait()
            (directory/'exit-code.txt').write_text(str(process.returncode))
            with (directory/'memory.csv').open('w',newline='') as memory:
                writer=csv.writer(memory); writer.writerow(('seconds','handles','private_bytes')); writer.writerows(samples)
    log=(directory/'Logs/GEngine.log').read_text(encoding='utf-8',errors='replace')
    if process.returncode or 'Lifetime recording/discard owner check passed.' not in log or f'Lifetime regression passed: {epochs*32} generations, {epochs} epochs' not in log:
        raise RuntimeError(f'Lifetime scenario incomplete (exit {process.returncode}): {directory}')
    if pool and ('Pool contracts passed:' not in log or 'Pool regression passed:' not in log or log.count('Pool epoch ')!=epochs
                 or 'Pool shutdown lease probe armed' not in log or 'released recorded owners before device shutdown' not in log):
        raise RuntimeError(f'Pool reuse/eviction evidence incomplete: {directory}')
    if log.count(' drained: probes=0, pending=0, retired=0,')!=epochs:
        raise RuntimeError(f'Missing drained epoch evidence: {directory}')
    if any(marker in log for marker in ('Validation layer:','D3D12 Error:','D3D12 Warning:','GL_INVALID_')):
        raise RuntimeError(f'Native diagnostics: {directory}')
    with (directory/'Logs/Lifetime.csv').open() as inp: rows=list(csv.DictReader(inp))
    if len(rows)!=epochs*32: raise RuntimeError(f'Missing generation statistics: {directory}')
    if (directory/'stderr.log').stat().st_size: raise RuntimeError(f'Unexpected stderr: {directory}')
    print(f'PASS {directory.name}: {epochs*32} generations, {epochs} clean drains, GPU references + owner checks, exit 0',flush=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable',type=Path)
    parser.add_argument('--logs',required=True,type=Path)
    parser.add_argument('--epochs',default=3,type=int)
    parser.add_argument('--backend',choices=('OpenGL','Vulkan','VulkanDedicated','D3D12'))
    parser.add_argument('--exclusive',action='store_true')
    parser.add_argument('--pool',action='store_true',help='Exercise opt-in whole-resource reuse and bounded eviction')
    args=parser.parse_args()
    if not 3<=args.epochs<=200: parser.error('--epochs must be 3..200')
    if args.exclusive and args.backend not in ('Vulkan','VulkanDedicated'): parser.error('--exclusive requires a Vulkan backend')
    executable=args.executable.resolve()
    if not executable.is_file(): parser.error('Executable does not exist')
    for name,api,dedicated in (('OpenGL',1,False),('Vulkan',2,False),('VulkanDedicated',2,True),('D3D12',3,False)):
        if args.backend and args.backend!=name: continue
        run(executable,args.logs.resolve()/name,api,dedicated,args.epochs,args.exclusive,args.pool)


if __name__=='__main__': main()
