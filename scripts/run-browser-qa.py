#!/usr/bin/env python3
"""Run optional real-browser checks using fresh public packages in a disposable guest."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[1]
BROWSERS={'amelinium':0,'tachyon':1,'netsurf':2,'ibrowse':3,'amifire':4}
REPORTS={'launch.log','result.txt','browser-start.log','browser-http.log','wiki-browser-started.txt'}


def copy_input(source,target):
    if source.is_symlink() or not source.exists():raise ValueError('Missing or linked test input: '+str(source))
    if source.is_dir():
        if any(p.is_symlink() for p in source.rglob('*')):raise ValueError('Linked browser package')
        shutil.copytree(source,target)
    else:shutil.copy2(source,target)


def run(args):
    output=args.output.resolve();output.mkdir(parents=True,exist_ok=False)
    work=Path(tempfile.mkdtemp(prefix='beam68-browser-qa-'));inputs=work/'inputs';inputs.mkdir();guest=work/'guest'
    record={'browser':args.browser,'passed':False,'physical_input_tested':False,
            'mode':'direct control' if args.direct_control else 'production profile handoff'}
    try:
        real=args.browser not in ('contract','bookmarks')
        program='Beam68WikipediaRealBrowserQA' if real else ('Beam68LauncherUIQA' if args.browser=='bookmarks' else 'Beam68WikipediaBrowserQA')
        if not args.skip_build:
            if not args.cc:raise ValueError('Set BEAM68_CC or pass --cc')
            with (output/'build.log').open('w') as log:
                subprocess.run(['make','CC='+args.cc,
                    'CFLAGS=-O2 -m68000 -mcrt=nix20 -Wall -Wextra -Werror -Wno-pointer-sign',
                    'build/'+program,'build/BrowserHTTPFixture'],cwd=ROOT,stdout=log,stderr=subprocess.STDOUT,check=True)
        copy_input(ROOT/'build'/program,inputs/'BrowserQA')
        for name in ('OpenURL','openurl.library'):copy_input(args.inputs/name,inputs/name)
        if real:
            copy_input(ROOT/'build/BrowserHTTPFixture',inputs/'BrowserHTTPFixture')
            package={'amelinium':'Amelinium','tachyon':'Tachyon','netsurf':'NetSurfSuite',
                     'ibrowse':'IBrowseSuite','amifire':'AmiFireSuite'}[args.browser]
            copy_input(args.inputs/package,inputs/package)
            if args.browser=='amelinium':
                copy_input(args.inputs/'fonts',inputs/'fonts')
                (inputs/'cache').mkdir();(inputs/'cache/prefs.txt').write_text('lang=english\nscreenmode=wb\n')
            if args.browser=='netsurf':(inputs/'NetSurfSuite'/'Users'/'Default').mkdir(parents=True,exist_ok=True)
            if args.browser in ('netsurf','ibrowse'):copy_input(args.inputs/'AmiSSLSuite',inputs/'AmiSSLSuite')
        sources=['src/browser_command.c','src/browser_handoff.c','src/command_job.c','src/wikipedia_status.c',
                 'include/browser_command.h','include/browser_handoff.h','include/command_job.h','Makefile','scripts/run-browser-qa.py','tests/native/browser_http_fixture.c',
                 'tests/native/wikipedia_browser_qa.c','tests/native/wikipedia_real_browser_qa.c']
        sources += [str(p.relative_to(ROOT)) for p in (ROOT/'Plugins/Wikipedia').rglob('*') if p.is_file() and p.suffix in ('.c','.h')]
        sources += [str(p.relative_to(ROOT)) for folder in ('src','include') for p in (ROOT/folder).rglob('*') if p.is_file() and p.suffix in ('.c','.h')]
        sources=sorted(set(sources))
        record['source_sha256']={name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest() for name in sorted(sources)}
        record['input_sha256']={str(p.relative_to(inputs)):hashlib.sha256(p.read_bytes()).hexdigest()
                                for p in inputs.rglob('*') if p.is_file()}
        profile=json.loads((args.launcher.parent.parent/'Resources/settings.json').read_text())
        profile.update(cpu='68060',memoryMB=128,width=1024,height=768,shared=[],audioCard=False,
                       bootApplication='',bootArguments=[],workbenchInstall=args.workbench)
        config=work/'profile.json';config.write_text(json.dumps(profile))
        definition={'name':'Beam68 '+args.browser+' browser check','application':'Builds:BrowserQA',
                    'timeoutSeconds':args.timeout,'expectedReturnCode':0}
        if args.browser=='bookmarks':definition['arguments']=['browser']
        if real:definition['arguments']=[str(BROWSERS[args.browser])]+(['direct'] if args.direct_control else [])+['isolated']
        path=work/'test.json';path.write_text(json.dumps(definition));(output/'test-definition.json').write_text(json.dumps(definition,indent=2)+'\n')
        command=[str(args.launcher),'--config',str(config),'--network',args.network,
                 '--workbench',args.workbench,'--mount','Builds:'+str(inputs),'--test',str(path),'--output',str(guest)]
        with (output/'launcher.log').open('w') as log:result=subprocess.run(command,stdout=log,stderr=subprocess.STDOUT)
        for p in guest.rglob('*'):
            if not p.is_file():continue
            if p.parent.name=='AutoRun' and p.name in REPORTS:shutil.copy2(p,output/p.name)
            elif p.parent==guest and p.suffix in ('.xml','.json'):shutil.copy2(p,output/p.name)
        log=(output/'launch.log').read_text(errors='replace') if (output/'launch.log').exists() else ''
        marker='Real browser QA: PASS' if real else ('Launcher UI QA: PASS' if args.browser=='bookmarks' else 'Wikipedia browser QA: PASS')
        record['passed']=result.returncode==0 and marker in log and 'FAIL:' not in log
        if args.browser=='amifire':record['scope']='Window startup and protocol inventory; PASS does not assert tab-reuse support'
    except (OSError,ValueError,subprocess.CalledProcessError) as error:record['error']=str(error)
    finally:
        (output/'browser-qa.json').write_text(json.dumps(record,indent=2)+'\n');shutil.rmtree(work)
    print(('PASS' if record['passed'] else 'FAIL')+': '+args.browser+'; reports: '+str(output))
    return 0 if record['passed'] else 1


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--browser',choices=['contract','bookmarks',*BROWSERS],required=True)
    parser.add_argument('--inputs',type=Path,required=True,help='Fresh public runtime/package inputs; see docs/BROWSER_HANDOFF.md')
    parser.add_argument('--output',type=Path,required=True,help='New compact report directory')
    parser.add_argument('--launcher',type=Path,default=Path('/Applications/Amiga Workbench.app/Contents/MacOS/AmigaWorkbench'))
    parser.add_argument('--workbench',default='workbench-3.2.3')
    parser.add_argument('--cc',default=os.environ.get('BEAM68_CC') or shutil.which('m68k-amigaos-gcc'))
    parser.add_argument('--network',choices=('nat','bridged'),default='nat')
    parser.add_argument('--timeout',type=int,default=240)
    parser.add_argument('--skip-build',action='store_true')
    parser.add_argument('--direct-control',action='store_true',help='Diagnostic browser command instead of production dispatcher')
    args=parser.parse_args();args.inputs=args.inputs.resolve()
    if not args.inputs.is_dir():parser.error('Inputs must be an existing directory')
    if not 60<=args.timeout<=900:parser.error('Timeout must be 60..900 seconds')
    if args.direct_control and args.browser not in ('amelinium','tachyon'):parser.error('Direct control supports Amelinium/Tachyon')
    return run(args)


if __name__=='__main__':raise SystemExit(main())
