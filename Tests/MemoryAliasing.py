"""Verify native graph buffer/target aliases, dependency rejection and backing retirement."""
import argparse
import csv
import os
from pathlib import Path
import re
import shutil
import subprocess
import time
from D3D12QueueRegression import sample


def run(executable, directory, api, dedicated, epochs, exclusive, early=False, targets=False):
    root=Path(__file__).resolve().parents[1]
    if (directory/'Logs/GEngine.log').exists():
        raise RuntimeError(f'Choose a fresh alias-test log directory: {directory}')
    if (directory/'Logs/GEngine.log').exists():
        raise RuntimeError(f'Choose a fresh alias-test log directory: {directory}')
    directory.mkdir(parents=True,exist_ok=True)
    shutil.copytree(root/'Example/FrameGraphTriangle/Assets',directory/'Assets',dirs_exist_ok=True)
    config=(root/'Example/FrameGraphTriangle/Config.ini').read_text(encoding='utf-8-sig')
    config=re.sub(r'GraphicsAPI: [123]',f'GraphicsAPI: {api}',config)
    config=re.sub(r'VSync: [01]','VSync: 1',config)
    (directory/'Config.ini').write_text(config,encoding='utf-8')
    supported=api!=1 and not exclusive
    frames=(5 if early else epochs*32+8) if supported else 24
    env={k:v for k,v in os.environ.items() if not k.startswith('GENGINE_')}
    env.update(GENGINE_EXAMPLE_ALIAS_CHECK='1',GENGINE_ALIAS_EPOCHS=str(epochs),
               GENGINE_EXAMPLE_FRAME_LIMIT=str(frames),GENGINE_VULKAN_DEDICATED_QUEUES=str(int(dedicated)),
               GENGINE_D3D12_DEBUG_LAYER='1')
    if exclusive: env['GENGINE_VULKAN_EXCLUSIVE_COMPUTE_BUFFERS']='1'
    if targets:
        env['GENGINE_ALIAS_TARGETS']='1'
        if exclusive:
            env.pop('GENGINE_VULKAN_EXCLUSIVE_COMPUTE_BUFFERS',None)
            env['GENGINE_VULKAN_EXCLUSIVE_TRANSFER_IMAGES']='1'
    if early: env['GENGINE_ALIAS_EARLY_EXIT']='1'
    counters=[]
    start=time.monotonic()
    with (directory/'stdout.log').open('wb') as output,(directory/'stderr.log').open('wb') as error:
        process=subprocess.Popen([str(executable)],cwd=directory,env=env,stdout=output,stderr=error)
        try:
            while process.poll() is None:
                if time.monotonic()-start>150: raise RuntimeError(f'Alias test timed out: {directory}')
                memory=sample(process)
                if memory: counters.append((time.monotonic()-start,*memory))
                logfile=directory/'Logs/GEngine.log'
                if logfile.exists():
                    log=logfile.read_text(encoding='utf-8',errors='replace')
                    failures=[line for line in log.splitlines() if ('[error]' in line or '[critical]' in line)
                              and "Render graph contains a cycle at pass 'Producer'." not in line
                              and "Render graph contains a cycle at pass 'DisjointRangeWriter'." not in line
                              and 'Buffer performance warning:' not in line]
                    if failures: raise RuntimeError(failures[-1])
                time.sleep(.1)
        finally:
            if process.poll() is None: process.kill()
            process.wait()
            (directory/'exit-code.txt').write_text(str(process.returncode))
            with (directory/'memory.csv').open('w',newline='') as memory:
                writer=csv.writer(memory)
                writer.writerow(('seconds','handles','private_bytes')); writer.writerows(counters)
    log=(directory/'Logs/GEngine.log').read_text(encoding='utf-8',errors='replace')
    if process.returncode or f'FrameGraphTriangle completed {frames} frames;' not in log:
        raise RuntimeError(f'Alias test did not exit normally: {directory}')
    if (directory/'stderr.log').stat().st_size or any(text in log for text in ('Validation layer:','D3D12 Error:','D3D12 Warning:','GL_INVALID_')):
        raise RuntimeError(f'Native alias diagnostics: {directory}')
    if api==2 and dedicated:
        queues=re.findall(r'Selected queue families: graphics=([0-9]+), compute=([0-9]+), transfer=([0-9]+)',log)
        if not queues: raise RuntimeError(f'Missing actual Vulkan queue-family selection: {directory}')
        graphics,compute,transfer=map(int,queues[-1])
        if graphics==compute or graphics==transfer:
            raise RuntimeError(f'Dedicated coverage requires distinct selected graphics/compute/transfer families: {directory}')
    if supported and early:
        if ('Aliasing early exit: 5 generations, 0 epochs; verification incomplete;' not in log or
                'Aliasing regression passed:' in log or 'released recorded owners before device shutdown' not in log):
            raise RuntimeError(f'Early alias shutdown was not honestly reported or drained: {directory}')
        with (directory/'Logs/Aliasing.csv').open() as source: rows=list(csv.DictReader(source))
        if len(rows)!=5: raise RuntimeError(f'Missing early alias generations: {directory}')
        print(f'PASS {directory.name}: early shutdown with active aliases, honest incomplete verification, exit 0',flush=True)
    elif supported:
        if (f'Aliasing regression passed: {epochs*32} generations, {epochs} epochs' not in log or
                'Aliasing contracts passed:' not in log or 'Aliasing allocation probe passed:' not in log or
                ('Aliasing target unsubmitted graph discard/recompile passed: 1 generation.' if targets else
                 'Aliasing unsubmitted graph discard/recompile passed: 3 generations.') not in log):
            raise RuntimeError(f'Alias verification incomplete: {directory}')
        if log.count(' drained: owners=0, pending=0, retired=0,')!=epochs:
            raise RuntimeError(f'Alias retirement incomplete: {directory}')
        with (directory/'Logs/Aliasing.csv').open() as source: rows=list(csv.DictReader(source))
        if len(rows)!=epochs*32 or any(int(row['pairs'])!=1 or int(row['resources'])!=2 or
                int(row['bytes'])<=0 or int(row['separate_bytes'])!=2*int(row['bytes']) for row in rows):
            raise RuntimeError(f'Missing shared-allocation statistics: {directory}')
        print(f'PASS {directory.name}: {epochs*32} aliased GPU generations, {epochs} drains, shared bytes + negative contracts, exit 0',flush=True)
    else:
        if 'Aliasing capability unsupported:' not in log or 'Aliasing unsupported rejection passed;' not in log:
            raise RuntimeError(f'Missing explicit unsupported evidence: {directory}')
        print(f'PASS {directory.name}: explicit unsupported rejection before allocation, exit 0',flush=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable',type=Path)
    parser.add_argument('--logs',required=True,type=Path)
    parser.add_argument('--epochs',type=int,default=3)
    parser.add_argument('--backend',choices=('OpenGL','Vulkan','VulkanDedicated','D3D12'))
    parser.add_argument('--exclusive-buffers',action='store_true')
    parser.add_argument('--early',action='store_true',help='Close with active alias owners before the first diagnostic drain')
    parser.add_argument('--targets',action='store_true',help='Exercise RGBA8 target aliases; --exclusive-buffers then tests exclusive images')
    args=parser.parse_args()
    if not 3<=args.epochs<=100: parser.error('--epochs requires 3..100')
    if args.exclusive_buffers and args.backend not in ('Vulkan','VulkanDedicated'):
        parser.error('--exclusive-buffers requires an explicit Vulkan backend')
    executable=args.executable.resolve()
    if not executable.is_file(): parser.error('Executable does not exist')
    for name,api,dedicated in (('OpenGL',1,False),('Vulkan',2,False),('VulkanDedicated',2,True),('D3D12',3,False)):
        if args.backend and args.backend!=name: continue
        run(executable,args.logs.resolve()/name,api,dedicated,args.epochs,args.exclusive_buffers,args.early,args.targets)


if __name__=='__main__': main()
