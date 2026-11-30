#!/usr/bin/env python3
"""Automate the actual packaged Novice Installer lifecycle in disposable AmigaMac.

Does not alter Install, publish assets, use the desktop profile or stage in Builds.
The archive hashes must come from the reviewed release checksum/manifest.
"""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import uuid

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from release_support import crc16, lha_environment


class QAError(RuntimeError):
    pass


def archive_inventory(archive):
    """Check bounded level-0 Beam68 paths before invoking a native extractor.

    Historical 0.5 uses FF path separators; these are normalized for validation
    and extraction comparison only. The original archive is never rewritten.
    """
    members = {}
    folded = set()
    total = 0
    with Path(archive).open('rb') as stream:
        while True:
            size = stream.read(1)
            if size == b'\0':
                if stream.read(1):
                    raise QAError('Trailing LHA data')
                break
            if not size:
                raise QAError('Truncated LHA archive')
            checksum = stream.read(1)
            body = stream.read(size[0])
            if len(checksum) != 1 or len(body) != size[0] or len(body) < 22 or sum(body) & 255 != checksum[0]:
                raise QAError('Invalid LHA header')
            packed, length = struct.unpack_from('<II', body, 5)
            n = body[19]
            if body[:5] not in (b'-lh0-', b'-lh5-') or body[18] != 0 or len(body) != 22 + n:
                raise QAError('Only reviewed regular level-0 LH0/LH5 members are supported')
            try:
                name = body[20:20+n].replace(b'\xff', b'/').replace(b'\\', b'/').decode('ascii')
            except UnicodeDecodeError:
                raise QAError('Non-ASCII archive path') from None
            parts = name.split('/')
            if (name != 'Beam68.info' and (len(parts) < 2 or parts[0] != 'Beam68') or
                any(part in ('', '.', '..') for part in parts) or
                any(ord(ch) < 32 or ord(ch) > 126 or ch in ':"*?|[]' for ch in name) or
                name.casefold() in folded):
                raise QAError('Unsafe or duplicate archive member: ' + name)
            total += length
            if length > 64*1024*1024 or packed > 64*1024*1024 or total > 128*1024*1024 or len(members) >= 2048:
                raise QAError('Archive exceeds Installer QA limits')
            # Detect a file used as another file's parent, before extraction.
            if any('/'.join(parts[:i]).casefold() in folded for i in range(1, len(parts))) or any(p.startswith(name.casefold() + '/') for p in folded):
                raise QAError('Conflicting archive path: ' + name)
            data = stream.read(packed)
            if len(data) != packed:
                raise QAError('Truncated LHA member')
            crc = struct.unpack_from('<H', body, 20+n)[0]
            if body[:5] == b'-lh0-' and (packed != length or crc16(data) != crc):
                raise QAError('Corrupt stored LHA member')
            members[name] = (length, crc)
            folded.add(name.casefold())
    required = {'Beam68/Install', 'Beam68/Install.info', 'Beam68/Beam68', 'Beam68/Beam68Ctl', 'Beam68/Beam68.cfg'}
    if not required <= members.keys():
        raise QAError('Incomplete Beam68 runtime package')
    return members


def extract_checked(archive, expected_hash, destination, lha):
    if not re.fullmatch(r'[0-9a-fA-F]{64}', expected_hash):
        raise QAError('Expected archive SHA-256 must contain 64 hexadecimal digits')
    actual = hashlib.sha256(archive.read_bytes()).hexdigest()
    if actual != expected_hash.lower():
        raise QAError('Archive SHA-256 mismatch: ' + archive.name)
    inventory = archive_inventory(archive)
    destination.mkdir()
    result = subprocess.run([lha, 'xq2', str(archive)], cwd=destination,
                            env=lha_environment(), capture_output=True)
    if result.returncode:
        raise QAError('LHA extraction failed: ' + archive.name)
    found = set()
    for path in destination.rglob('*'):
        if path.is_symlink():
            raise QAError('Linked extraction member')
        if not path.is_file():
            continue
        name = path.relative_to(destination).as_posix()
        data = path.read_bytes()
        if name not in inventory or inventory[name] != (len(data), crc16(data)):
            raise QAError('Extracted bytes differ from archive: ' + name)
        found.add(name)
    if found != inventory.keys():
        raise QAError('Incomplete extraction')
    return actual


def version(value):
    if not re.fullmatch(r'[0-9]+(?:\.[0-9]+){1,2}', value):
        raise argparse.ArgumentTypeError('Use a numeric release version such as 0.6')
    return value


def collect(output, guest):
    # Never retain the licensed disposable OS as a repository artifact.
    allowed = {'upgrade-proof.txt', 'installer-driver.log', 'upgrade-installer.log',
               'launch.log', 'result.txt', 'cpu.txt', 'network.txt', 'update-journal-proof.txt', 'shell-installer-proof.txt'}
    for path in guest.rglob('*'):
        if not path.is_file():
            continue
        if path.parent.name == 'AutoRun' and path.name in allowed:
            shutil.copy2(path, output / path.name)
        elif path.parent == guest and path.suffix in ('.json', '.xml'):
            shutil.copy2(path, output / path.name)


def run(args):
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    compiler = str(Path(args.cc).expanduser())
    lha = str(Path(args.lha).expanduser())
    launcher = args.launcher.resolve()
    work = Path(tempfile.mkdtemp(prefix='beam68-installer-qa-'))
    guest = work / 'guest'
    inputs = work / 'inputs'
    inputs.mkdir()
    record = {'started_utc': datetime.now(timezone.utc).isoformat(),
              'previous_version': args.previous_version, 'version': args.version,
              'workbench': args.workbench, 'scope': 'real unmodified Novice Installer; native Intuition notifications',
              'physical_input_tested': False, 'passed': False,
              'qa_source_sha256': {p: hashlib.sha256((ROOT/p).read_bytes()).hexdigest()
                  for p in ('scripts/test-installer.py', 'tests/native/installer_driver.c',
                            'tests/native/installer_driver.h', 'tests/native/installer_lifecycle_qa.c',
                            'tests/native/update_journal_qa.c','tests/test_install_update.c','src/install_update.c','include/install_update.h')}}
    code = 1
    try:
        for label, archive, expected in (('Old', args.previous_archive.resolve(), args.previous_sha256),
                                         ('New', args.current_archive.resolve(), args.current_sha256)):
            record[label.lower() + '_archive'] = str(archive)
            record[label.lower() + '_sha256'] = extract_checked(archive, expected, inputs / label, lha)
        flags = ['-O2', '-m68000', '-mcrt=nix20', '-Wall', '-Wextra', '-Werror', '-Wno-pointer-sign', '-I' + str(ROOT/'include')]
        for name, sources in (('InstallerDriver', ['tests/native/installer_driver.c', 'src/stack_guard.c']),
                              ('InstallerLifecycleQA', ['tests/native/installer_lifecycle_qa.c', 'src/control.c', 'src/config.c', 'src/appearance.c', 'src/stack_guard.c'])):
            result = subprocess.run([compiler, *flags, '-o', str(inputs/name), *[str(ROOT/p) for p in sources]],
                                    capture_output=True, text=True)
            with (output/'build.log').open('a') as log:
                log.write(result.stdout + result.stderr)
            if result.returncode:
                raise QAError('Native QA build failed; see build.log')
        subprocess.run([compiler,*flags,'-DBEAM_UPDATE_TEST','-o',str(inputs/'UpdateJournalQA'),
                        str(ROOT/'tests/native/update_journal_qa.c'),str(ROOT/'src/install_update.c'),
                        str(ROOT/'src/stack_guard.c')],check=True,capture_output=True,text=True)
        if args.extended or args.extended_only:
            (inputs/'extended-qa').write_text('Extended real Installer matrix\n')
            if args.extended_only:
                (inputs/'extended-only-qa').write_text('Extended matrix only\n')
            (inputs/'QASmall.mount').write_text("""Beam68QASmall:
Device = ramdrive.device
Unit = 7
Flags = 0
Surfaces = 2
SectorsPerTrack = 11
SectorSize = 512
Reserved = 2
Interleave = 0
Buffers = 5
BufMemType = 1
LowCyl = 0
HighCyl = 7
DosType = 0x444f5301
FileSystem = L:FastFileSystem
StackSize = 8192
Priority = 5
GlobVec = -1
#
""")
        record['extended']=args.extended or args.extended_only
        record['extended_only']=args.extended_only
        token = uuid.uuid4().hex
        (inputs/'qa-token.txt').write_text(token + '\n')
        definition = {'name': 'Beam68 ' + args.previous_version + ' to ' + args.version + ' automated Installer lifecycle',
                      'application': 'Builds:InstallerLifecycleQA',
                      'arguments': ['DISPOSABLE-QA', args.previous_version, args.version, token],
                      'timeoutSeconds': args.timeout, 'expectedReturnCode': 0}
        definition_path = work/'test.json'
        definition_path.write_text(json.dumps(definition, indent=2) + '\n')
        # Retain a useful public definition without its disposable-run token.
        public_definition = dict(definition)
        public_definition['arguments'] = definition['arguments'][:-1] + ['<per-run-token>']
        (output/'test-definition.json').write_text(json.dumps(public_definition, indent=2) + '\n')
        command = [str(launcher), '--network', args.network, '--workbench', args.workbench, '--mount', 'Builds:' + str(inputs),
                   '--test', str(definition_path), '--output', str(guest)]
        with (output/'launcher.log').open('w') as log:
            result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT)
        collect(output, guest)
        proof = output/'upgrade-proof.txt'
        record['passed'] = (result.returncode == 0 and proof.is_file() and
                            ('PASS: automated extended Installer matrix completed.' if args.extended_only else 'PASS: automated Installer lifecycle completed.') in proof.read_text() and
                            'FAIL:' not in proof.read_text())
        code = 0 if record['passed'] else 1
    except (OSError, QAError) as error:
        record['error'] = str(error)
        print(str(error), file=sys.stderr)
        if guest.exists():
            collect(output, guest)
    finally:
        record['finished_utc'] = datetime.now(timezone.utc).isoformat()
        (output/'installer-qa.json').write_text(json.dumps(record, indent=2) + '\n')
        shutil.rmtree(work)
    print(('PASS' if code == 0 else 'FAIL') + ': automated Installer lifecycle; reports: ' + str(output))
    return code


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--previous-archive', type=Path, required=True)
    parser.add_argument('--current-archive', type=Path, required=True)
    parser.add_argument('--previous-sha256', required=True)
    parser.add_argument('--current-sha256', required=True)
    parser.add_argument('--previous-version', type=version, required=True)
    parser.add_argument('--version', type=version, required=True)
    parser.add_argument('--output', type=Path, required=True, help='New report directory; licensed guest copy is removed')
    parser.add_argument('--launcher', type=Path, default=Path('/Applications/Amiga Workbench.app/Contents/MacOS/AmigaWorkbench'))
    parser.add_argument('--workbench', default='workbench-3.2.3')
    parser.add_argument('--cc', default=os.environ.get('BEAM68_CC') or shutil.which('m68k-amigaos-gcc'))
    parser.add_argument('--lha', default=os.environ.get('BEAM68_LHA') or shutil.which('lha'))
    parser.add_argument('--network', choices=('nat', 'bridged'), default='nat')
    parser.add_argument('--extended', action='store_true', help='Also test advanced levels, cancellation and destination failures with the current candidate')
    parser.add_argument('--extended-only', action='store_true', help='Run just the extended current-candidate matrix')
    parser.add_argument('--timeout', type=int, default=900)
    args = parser.parse_args()
    if not args.cc or not args.lha:
        parser.error('Set BEAM68_CC and BEAM68_LHA, pass --cc/--lha, or put the tools on PATH')
    if not 60 <= args.timeout <= 3600:
        parser.error('--timeout must be 60 to 3600 seconds')
    return run(args)


if __name__ == '__main__':
    sys.exit(main())
