"""Local, deterministic source selection and stored LHA packaging for releases."""
import hashlib
import json
import os
import re
import struct
import subprocess
import tempfile
import time
import zipfile
from path_case import PathCaseError, unique_paths, check_runtime
from pathlib import Path

class ReleaseError(RuntimeError):
    pass

AMINET_SHORT_MAX = 40

def validate_aminet_short(data):
    """Check the description value, excluding the field name and padding."""
    try:
        lines=data.decode('ascii').splitlines()
    except (UnicodeDecodeError,AttributeError):
        raise ReleaseError('Aminet readme must be ASCII') from None
    descriptions=[]
    for line in lines:
        if not line.strip():break
        if line.startswith('Short:'):descriptions.append(line[6:].strip())
    if len(descriptions)!=1:
        raise ReleaseError('Aminet readme requires exactly one Short: header')
    short=descriptions[0]
    if not short or len(short)>AMINET_SHORT_MAX or any(ord(c)<32 or ord(c)>126 for c in short):
        raise ReleaseError('Aminet Short: description must contain 1 to 40 printable ASCII characters')
    return short

def validate_aminet_filename(name):
    if not isinstance(name,str) or len(name)>30 or not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9_.-]*',name):
        raise ReleaseError('Aminet filenames must use letters/digits/dots/underscores/hyphens and be at most 30 characters')
    return name

def validate_aminet_replaces(paths):
    if not isinstance(paths,(list,tuple)) or not all(isinstance(p,str) for p in paths) or len(paths)!=len(set(paths)):
        raise ReleaseError('Aminet replacements must be a list of distinct reviewed paths')
    for path in paths:
        if not isinstance(path,str) or not re.fullmatch(r'[a-z0-9]+/[a-z0-9]+/[A-Za-z0-9][A-Za-z0-9_.-]*',path):
            raise ReleaseError('Use exact category/subcategory/filename Aminet replacement paths, without wildcards')
        validate_aminet_filename(path.rsplit('/',1)[1])
    return paths

def validate_aminet_readme(data,version=None):
    validate_aminet_short(data)
    if b'\r' in data or not data.endswith(b'\n'):
        raise ReleaseError('Aminet readme must use LF-only line endings and end with LF')
    lines=data.decode('ascii').split('\n')
    if any(len(line)>78 for line in lines):
        raise ReleaseError('Aminet readme lines must not exceed 78 characters')
    if any(ord(ch)<32 and ch!='\n' for ch in data.decode('ascii')) or b'\x7f' in data:
        raise ReleaseError('Aminet readme contains control characters')
    if not lines[0].startswith('Short:'):
        raise ReleaseError('Short: must be the first line of an Aminet readme')
    fields={};index=0
    for index,line in enumerate(lines):
        if not line:break
        key,colon,value=line.partition(':')
        if not colon or not re.fullmatch(r'[A-Za-z][A-Za-z0-9-]*',key) or key in fields or not value.strip():
            raise ReleaseError('Malformed, empty or duplicate Aminet readme header')
        fields[key]=value.strip()
    else:raise ReleaseError('Aminet readme needs a blank line after its headers')
    if not {'Short','Uploader','Type','Architecture','Version'}<=fields.keys():
        raise ReleaseError('Aminet readme is missing a required header')
    if not any(line.strip() for line in lines[index+1:]):
        raise ReleaseError('Aminet readme needs a description after its headers')
    if re.search(r'\bbeam68\b|\b(?:amiga(?:os)?|aros|morphos|m68k|ppc)\b|\bv[0-9]+\b|\b[0-9]+\.[0-9xX]+',fields['Short'],re.I):
        raise ReleaseError('Aminet Short: must describe the function without the filename, version or target platform')
    if not re.fullmatch(r'[^\s@<>()]+@[^\s@<>()]+\.[^\s@<>()]+(?: \([^()]+\))?',fields['Uploader']):
        raise ReleaseError('Aminet Uploader: must contain a readable, unobfuscated email address')
    # Beam68 is a Workbench utility; the official tree lists this directory.
    if fields['Type']!='util/wb':
        raise ReleaseError('Beam68 Aminet Type: must be util/wb')
    if not re.fullmatch(r'm68k-amigaos(?: (?:>=|>|=|<|<=) [0-9]+\.[0-9]+\.[0-9]+)?',fields['Architecture']):
        raise ReleaseError('Beam68 must declare only its compiled m68k-amigaos architecture')
    if fields.get('Distribution','Aminet') not in {'Aminet','NoCD'}:
        raise ReleaseError('Aminet Distribution: must be Aminet or NoCD when supplied')
    if version is not None and fields.get('Version')!=version:
        raise ReleaseError('Aminet Version: must match the release being submitted')
    if 'Kurz' in fields and len(fields['Kurz'])>AMINET_SHORT_MAX:
        raise ReleaseError('Aminet Kurz: must follow the 40-character Short: limit')
    if 'Replaces' in fields:
        validate_aminet_replaces([value.strip() for value in fields['Replaces'].split(';')])
    if not re.fullmatch(r'[0-9]+(?:\.[0-9]+)+(?:-[A-Za-z0-9.-]+)?',fields['Version']):
        raise ReleaseError('Beam68 Aminet Version: must be a release version')
    return fields

def validate_aminet_pair(archive_name,readme_name,data,version=None):
    validate_aminet_filename(archive_name);validate_aminet_filename(readme_name)
    if not archive_name.endswith('.lha') or readme_name!=archive_name[:-4]+'.readme':
        raise ReleaseError('Beam68 requires an LHA archive and same-case, same-base .readme companion')
    return validate_aminet_readme(data,version)

SKIP_DIRS = {'.git', '.svn', 'build', 'dist', 'outputs', 'work', '__pycache__',
             '.pytest_cache'}
SKIP_SUFFIXES = {'.o', '.pyc', '.swp', '.zip', '.lha', '.uaem', '.log'}
GENERATED = {'BUILD-PROVENANCE.json', 'RELEASE-BUILD.json', '.DS_Store'}

def sha(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()

def canonical(data):
    return (json.dumps(data, sort_keys=True, indent=2) + '\n').encode()

def atomic_json(path, data):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_symlink() or path.parent.is_symlink():
        raise ReleaseError('Refusing linked release metadata')
    temp = path.with_name(path.name + '.new')
    with temp.open('xb') as stream:
        stream.write(canonical(data))
        stream.flush()
        os.fsync(stream.fileno())
    os.replace(temp, path)

def binaries(root):
    return {'Beam68', 'Beam68Prefs', 'Beam68Ctl', 'CreateIcons', 'sdk/Example/HelloWorld/HelloWorld'} | {
        p.parent.relative_to(root).as_posix() + '/' + p.parent.name
        for p in (root / 'Plugins').glob('*/*.plugin')}

def source_files(root):
    excluded = binaries(root)
    files = {}
    for base, dirs, names in os.walk(root, followlinks=False):
        relbase = Path(base).relative_to(root)
        for name in list(dirs):
            path = Path(base) / name
            if name in SKIP_DIRS or (name.startswith('.') and name not in {'.github', '.gitlab'}):
                dirs.remove(name)
            elif path.is_symlink():
                raise ReleaseError('Linked source directory: ' + str(path.relative_to(root)))
        for name in sorted(names):
            path = Path(base) / name
            rel = (relbase / name).as_posix()
            if name in SKIP_DIRS or rel in excluded or name in GENERATED or path.suffix.lower() in SKIP_SUFFIXES:
                continue
            if name.startswith('.env') or path.suffix.lower() in {'.pem', '.key', '.p12', '.pfx'} or name in {'.netrc', '.npmrc', '.pypirc', '.git-credentials', 'id_rsa', 'id_ed25519', 'credentials', 'release-config.json'}:
                # Only the committed placeholder example belongs in the source archive.
                if rel != 'examples/release-config.json':
                    raise ReleaseError('Private/configuration file outside work/: ' + rel)
            if path.is_symlink() or not path.is_file():
                raise ReleaseError('Not an ordinary source file: ' + rel)
            files[rel] = {'sha256': sha(path), 'executable': bool(path.stat().st_mode & 0o111)}
    try:
        unique_paths(files)
    except PathCaseError as error:
        raise ReleaseError(str(error)) from error
    for required in ('VERSION', 'LICENSE', 'README.md', 'Makefile', 'src/main.c',
                     'scripts/release.py', 'public-web/index.php', 'sdk/README.md'):
        if required not in files:
            raise ReleaseError('Missing source input: ' + required)
    return dict(sorted(files.items()))

def fingerprint(files):
    return hashlib.sha256(canonical(files)).hexdigest()

def zip_write(path, entries):
    entries=list(entries)
    try:
        unique_paths(name for name,_,_ in entries)
    except PathCaseError as error:
        raise ReleaseError(str(error)) from error
    timestamp = time.localtime(time.time())[:6]
    with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for name, data, executable in sorted(entries):
            info = zipfile.ZipInfo(name, timestamp)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.create_system = 3
            info.external_attr = (0o100755 if executable else 0o100644) << 16
            archive.writestr(info, data)

def verify_zip(path, expected):
    with zipfile.ZipFile(path) as archive:
        names = archive.namelist()
        if len(names) != len(set(names)) or set(names) != set(expected) or archive.testzip():
            raise ReleaseError('Unexpected ZIP inventory: ' + path.name)
        for name, data in expected.items():
            if archive.read(name) != data:
                raise ReleaseError('Changed ZIP member: ' + name)

def sdk_entries(root):
    files=source_files(root)
    required={'README.md','include/beam68plugin.h','src/beam68plugin.c',
              'Beam68PluginSDK.guide','Example/HelloWorld/HelloWorld.c',
              'Example/Makefile','tools/package-plugin.py','Example/HelloRexx/HelloRexx.rexx'}
    selected={name[4:]:meta for name,meta in files.items() if name.startswith('sdk/')}
    if not required <= set(selected):
        raise ReleaseError('Plugin SDK is incomplete')
    top='Beam68-PluginSDK/'
    result=[(top+name,(root/'sdk'/name).read_bytes(),meta['executable']) for name,meta in selected.items()]
    result.append((top+'LICENSE',(root/'LICENSE').read_bytes(),False))
    return result

def runtime_files(root):
    text = (root / 'scripts/build-install-amiga.sh').read_text()
    result = []
    for var in ('runtime_executables', 'runtime_data'):
        match = re.search(var + r'="\n(.*?)"', text, re.S)
        if not match:
            raise ReleaseError('Missing runtime inventory: ' + var)
        result += match.group(1).splitlines()
    result += ['README.md', 'LICENSE', 'CHANGELOG.md']
    result = [name.strip() for name in result if name.strip()]
    if len(result) != len(set(result)):
        raise ReleaseError('Duplicate runtime inventory')
    for name in result:
        path = root / name
        if '..' in Path(name).parts or path.is_symlink() or not path.is_file():
            raise ReleaseError('Missing or linked runtime file: ' + name)
    try:
        check_runtime(root,result)
    except PathCaseError as error:
        raise ReleaseError(str(error)) from error
    return sorted(result)

def crc16(data):
    crc = 0
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ (0xa001 if crc & 1 else 0)
    return crc

def lha_environment():
    return {key:value for key,value in os.environ.items()
            if not key.upper().endswith(('_TOKEN','_PASSWORD','_SECRET'))}

def lha_normalize_paths(path):
    """Use literal slashes in level-0 names for Amiga/OLHa compatibility.

    Some Unix LHa writers emit 0xff here. OLHa only decodes that byte in
    extended directory headers. Header lengths and compressed data stay intact.
    """
    with path.open('r+b') as stream:
        end = stream.seek(0, 2)
        stream.seek(0)
        while True:
            offset = stream.tell()
            size = stream.read(1)
            if size == b'\0' and stream.tell() == end:
                return
            if not size or size == b'\0':
                raise ReleaseError('Invalid LHA terminator')
            checksum = stream.read(1)
            body = bytearray(stream.read(size[0]))
            if (len(checksum) != 1 or len(body) != size[0] or len(body) < 22
                    or sum(body) & 255 != checksum[0] or body[18] != 0
                    or len(body) != 22 + body[19]):
                raise ReleaseError('Invalid level-0 LHA header')
            packed = int.from_bytes(body[5:9], 'little')
            following = stream.tell() + packed
            if following >= end:
                raise ReleaseError('Truncated LHA member')
            body[20:20+body[19]] = body[20:20+body[19]].replace(b'\xff', b'/').replace(b'\\', b'/')
            stream.seek(offset + 1)
            stream.write(bytes((sum(body) & 255,)) + body)
            stream.seek(following)


def lha_write(path, entries, tool=None):
    """Write portable level-0 LHA: configured LH5 or built-in stored members."""
    try:
        unique_paths(entries)
    except PathCaseError as error:
        raise ReleaseError(str(error)) from error
    timestamp = int(time.time())
    if tool:
        with tempfile.TemporaryDirectory(dir=path.parent) as directory:
            stage=Path(directory)
            for name,data in entries.items():
                target=stage/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(data)
                os.utime(target,(timestamp,timestamp))
            result=subprocess.run([tool,'ao5g0q2',str(path.resolve()),*sorted(entries)],cwd=stage,capture_output=True,env=lha_environment())
            if result.returncode:
                raise ReleaseError('LHA compression failed')
        lha_normalize_paths(path)
        return
    year, month, day, hour, minute, second = time.localtime(timestamp)[:6]
    dos_time = ((year - 1980) << 25 | month << 21 | day << 16 |
                hour << 11 | minute << 5 | second // 2)
    with path.open('wb') as stream:
        for name, data in sorted(entries.items()):
            encoded = name.encode('ascii')
            if len(encoded) > 233 or len(data) > 0xffffffff:
                raise ReleaseError('LHA member exceeds level-0 limits')
            # Current build-local DOS timestamp; seconds have two-second precision.
            # Attribute 0x20 is a regular file.
            body = b'-lh0-' + struct.pack('<III', len(data), len(data), dos_time)
            body += bytes((0x20, 0, len(encoded))) + encoded + struct.pack('<H', crc16(data))
            stream.write(bytes((len(body), sum(body) & 255)) + body + data)
        stream.write(b'\0')

def verify_lha(path, expected, tool=None):
    """Check headers, CRCs, complete names and exact bytes, including EOF."""
    found = set()
    compressed = False
    with path.open('rb') as stream:
        while True:
            size = stream.read(1)
            if size == b'\0':
                if stream.read(1):
                    raise ReleaseError('Trailing LHA data')
                break
            if not size:
                raise ReleaseError('Truncated LHA')
            checksum = stream.read(1)
            body = stream.read(size[0])
            if len(checksum) != 1 or len(body) != size[0] or sum(body) & 255 != checksum[0] or len(body) < 22:
                raise ReleaseError('Invalid LHA header')
            packed, unpacked = struct.unpack_from('<II', body, 5)
            n = body[19]
            if body[:5] not in (b'-lh0-',b'-lh5-') or body[18] != 0 or len(body) != 22 + n or packed>64*1024*1024:
                raise ReleaseError('Unexpected LHA format')
            raw_name = body[20:20+n]
            if b'\xff' in raw_name or b'\\' in raw_name:
                raise ReleaseError('Incompatible LHA directory separator')
            name = raw_name.decode('ascii')
            if name in found or name not in expected or unpacked != len(expected[name]):
                raise ReleaseError('Unexpected LHA member: ' + name)
            data = stream.read(packed)
            if len(data)!=packed or crc16(expected[name]) != struct.unpack_from('<H', body, 20+n)[0]:
                raise ReleaseError('Changed LHA member: ' + name)
            if body[:5]==b'-lh0-':
                if data!=expected[name]:
                    raise ReleaseError('Changed stored LHA member')
            else:
                compressed=True
            found.add(name)
    if found != set(expected):
        raise ReleaseError('Missing LHA members')

    if compressed:
        if not tool:
            raise ReleaseError('Compressed LHA verification requires the configured LHA reader')
        # Names, lengths, duplicates and checksums were checked before extraction.
        with tempfile.TemporaryDirectory() as directory:
            result=subprocess.run([tool,'xq2',str(path.resolve())],cwd=directory,capture_output=True,env=lha_environment())
            if result.returncode:
                raise ReleaseError('LHA extraction verification failed')
            actual={}
            for p in Path(directory).rglob('*'):
                if p.is_symlink():
                    raise ReleaseError('Unexpected LHA link')
                if p.is_file():
                    actual[p.relative_to(directory).as_posix()]=p.read_bytes()
            if actual!=expected:
                raise ReleaseError('Extracted LHA differs from runtime inputs')
