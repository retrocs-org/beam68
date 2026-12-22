#!/usr/bin/env python3
"""Build and run focused native QA in a disposable Workbench copy."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from release_support import runtime_files

ROOT=Path(__file__).resolve().parents[1]
PROGRAMS=('Beam68NotificationsQA','EightFeaturesQA','Beam68LauncherUIQA','Beam68ReadinessQA','ReadinessService',
          'Beam68AminetCompletionQA','Beam68PerformanceQA','AminetHTTPFixture','AminetResumeQA','OpenWithReceiver','WikiQA')
REPORTS={'notifications.log','launch.log','result.txt','cpu.txt','eight-features-proof.txt','launcher-features.log',
         'window-driver.log','preferences-features.log','preferences-200.log','preferences-256.log',
         'preferences-400.log','plugin-settings.log','aminet-resume-ui.log','aminet-resume-transport.log'}


def run(args):
    output=args.output.resolve();output.mkdir(parents=True,exist_ok=False)
    record={'suite':args.suite,'started_utc':datetime.now(timezone.utc).isoformat(),'passed':False,
            'physical_input_tested':False,'network':args.network}
    work=Path(tempfile.mkdtemp(prefix='beam68-native-qa-'));guest=work/'guest';inputs=work/'inputs';inputs.mkdir()
    try:
        if not args.skip_build:
            env=dict(os.environ,BEAM68_CC=args.cc,CFLAGS='-O2 -m68000 -mcrt=nix20 -Wall -Wextra -Werror -Wno-pointer-sign')
            with (output/'build.log').open('w') as log:
                for command in (['sh','scripts/build-amiga.sh','all'],['sh','scripts/build-native-qa.sh']):
                    subprocess.run(command,cwd=ROOT,env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
        files=runtime_files(ROOT)
        for name in files:
            target=inputs/'Beam68'/name;target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(ROOT/name,target)
        for name in PROGRAMS:shutil.copy2(ROOT/'build'/name,inputs/name)
        record['runtime_sha256']={name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest() for name in files}
        record['qa_binary_sha256']={name:hashlib.sha256((ROOT/'build'/name).read_bytes()).hexdigest() for name in PROGRAMS}
        sources=[Path('scripts/run-native-qa.py'),Path('scripts/build-native-qa.sh'),Path('Makefile')]+[p.relative_to(ROOT) for p in (ROOT/'tests/native').glob('*') if p.suffix in ('.c','.h')]
        record['qa_source_sha256']={str(name):hashlib.sha256((ROOT/name).read_bytes()).hexdigest() for name in sorted(sources)}
        definition={'name':'Beam68 '+args.suite+' native checks','application':'Builds:EightFeaturesQA',
                    'expectedReturnCode':0,'timeoutSeconds':args.timeout}
        command=[str(args.launcher),'--network',args.network]
        if args.suite=='lowend':
            settings_path=args.launcher.parent.parent/'Resources/settings.json'
            profile=json.loads(settings_path.read_text())
            profile.update(cpu='68020',memoryMB=0,width=640,height=256,audioCard=False,
                           shared=[],bootApplication='',bootArguments=[],workbenchInstall='workbench-3.2.3')
            profile['expansions']={'accelerator':'none','acceleratorRAM':0,'graphics':'uaegfx'}
            path=work/'lowend.json';path.write_text(json.dumps(profile))
            command+=['--config',str(path)]
            record['profile']={'cpu':'68020','extra_memory_mb':0,'width':640,'height':256,
                               'note':'Bundled base memory remains; actual available/total bytes are recorded by benchmark.'}
            definition.update(application='Builds:Beam68PerformanceQA',arguments=['lowend'])
        if args.suite=='wikipedia':definition.update(application='Builds:WikiQA')
        path=work/'test.json';path.write_text(json.dumps(definition,indent=2)+'\n')
        (output/'test-definition.json').write_text(json.dumps(definition,indent=2)+'\n')
        command+=['--mount','Builds:'+str(inputs),'--test',str(path),'--output',str(guest)]
        with (output/'launcher.log').open('w') as log:
            result=subprocess.run(command,stdout=log,stderr=subprocess.STDOUT)
        for path in guest.rglob('*'):
            if not path.is_file():continue
            if path.parent.name=='AutoRun' and path.name in REPORTS:shutil.copy2(path,output/path.name)
            elif path.parent==guest and path.suffix in ('.xml','.json'):shutil.copy2(path,output/path.name)
        proof=output/('eight-features-proof.txt' if args.suite=='features' else 'launch.log')
        text=proof.read_text(errors='replace') if proof.exists() else ''
        marker={'lowend':'BENCH PASS items=2000','wikipedia':'Wikipedia flow QA: PASS','features':'PASS: all feature checks completed.'}[args.suite]
        record['passed']=result.returncode==0 and marker in text and 'FAIL' not in text
    except (OSError,ValueError,subprocess.CalledProcessError) as error:
        record['error']=str(error)
    finally:
        record['finished_utc']=datetime.now(timezone.utc).isoformat()
        (output/'native-qa.json').write_text(json.dumps(record,indent=2)+'\n')
        shutil.rmtree(work)
    print(('PASS' if record['passed'] else 'FAIL')+': '+args.suite+'; reports: '+str(output))
    return 0 if record['passed'] else 1


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--suite',choices=('features','lowend','wikipedia'),default='features')
    parser.add_argument('--output',type=Path,required=True,help='New compact report directory')
    parser.add_argument('--launcher',type=Path,default=Path('/Applications/Amiga Workbench.app/Contents/MacOS/AmigaWorkbench'))
    parser.add_argument('--cc',default=os.environ.get('BEAM68_CC') or shutil.which('m68k-amigaos-gcc'))
    parser.add_argument('--network',choices=('nat','bridged'),default='nat')
    parser.add_argument('--timeout',type=int,default=900)
    parser.add_argument('--skip-build',action='store_true',help='Use the current local runtime/QA binaries')
    args=parser.parse_args()
    if not args.skip_build and not args.cc:parser.error('Set BEAM68_CC or pass --cc')
    if not 60<=args.timeout<=3600:parser.error('--timeout must be 60..3600 seconds')
    return run(args)


if __name__=='__main__':sys.exit(main())
