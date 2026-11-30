#!/usr/bin/env python3
"""Build verified Beam68.lha and Beam68.readme for Aminet, without uploading.

Use the configured LHA writer when available, otherwise verified stored LHA.
The readme follows the official upload and metadata rules. Repository releases
use scripts/release.py to bind source, checksums, assets and publication receipts.
"""
import argparse
import os
import re
import shutil
import sys
import tempfile
import textwrap
from pathlib import Path
from release_support import (ReleaseError, validate_aminet_pair, validate_aminet_replaces,
                             runtime_files as release_runtime_files, lha_write, verify_lha)

ROOT = Path(__file__).resolve().parent.parent
SHORT_DESCRIPTION = "Keyboard application launcher"
VERSION = (ROOT / "VERSION").read_text(encoding="ascii").strip()
DIST = ROOT / "dist"


def readme(author, uploader, archive_name, replaces=()):
    validate_aminet_replaces(replaces)
    changelog = (ROOT / "CHANGELOG.md").read_text(encoding="utf-8")
    section = re.search(r"^## " + re.escape(VERSION) + r"(?:[^\n]*)\n(.*?)(?=^## |\Z)",
                        changelog, re.M | re.S)
    if not section:
        raise ValueError("Missing changelog section for " + VERSION)
    changes = [VERSION]
    paragraph = []
    def flush():
        if paragraph:
            changes.append(textwrap.fill(" ".join(paragraph), 76,
                           initial_indent="        - ", subsequent_indent="          "))
            paragraph.clear()
    for line in section.group(1).splitlines():
        if line.startswith("### "):
            flush()
            changes.extend(["", "    " + line[4:].strip()])
        elif line.startswith("- "):
            flush()
            paragraph.append(line[2:].strip().replace("`", ""))
        elif line.strip():
            paragraph.append(line.strip().replace("`", ""))
        else:
            flush()
    flush()
    header = [
        "Short:        " + SHORT_DESCRIPTION,
        "Author:       %s" % author,
        "Uploader:     %s" % uploader,
        "Type:         util/wb",
        "Version:      %s" % VERSION,
        "Architecture: m68k-amigaos >= 3.0.0",
        "Requires:     AmigaOS 3.0+, 68000+; TCP/IP for Aminet Browser",
        "Distribution: Aminet",
        "URL:          https://beam68.retrocs.org/",
        "",
    ]
    if replaces:
        header.insert(-1,"Replaces:     " + "; ".join(replaces))
    body = """Beam68 is a keyboard-driven application launcher for classic AmigaOS,
with a global hotkey and a separate native Preferences application.

FEATURES

- Find applications, files, drawers and WHDLoad games from the keyboard.
- Use favorites, aliases, recent items and searchable command help.
- Use 19 bundled plugins, including opt-in Aminet and Wikipedia searches.
- Start with six local tools; network and optional plugins are off.
- Adjust indexed drawers, shortcuts, fonts, colors and portable themes.

INSTALLATION

Unpack %s, open the Beam68 drawer and double-click Install.
Choose Novice for automatic setup, or Intermediate/Expert to customize it.
Updates preserve saved settings. The launcher starts in the background; the
installer shows the configured shortcut (Ctrl + Alt + Space by default).
Uninstall can keep or remove saved and temporary preferences.
Read Beam68.guide for the full manual.

SOURCE AND LICENCE

Source:  https://github.com/retrocs-org/beam68
Release: https://github.com/retrocs-org/beam68/releases/tag/%s
Licence: MIT. See LICENSE in the archive for the full licence text.

VERSION CHANGELOG

%s
""" % (archive_name, VERSION, "\n".join(changes))
    text = "\n".join(header) + "\n" + body
    # Plain ASCII is safe in classic viewers; never emit replacement characters.
    for old, new in (("\u2014", "-"), ("\u2013", "-"), ("\u2019", "'"), ("\u201c", '"'), ("\u201d", '"')):
        text = text.replace(old, new)
    data = text.encode("ascii", "strict")
    validate_aminet_pair(archive_name,archive_name[:-4]+".readme",data,VERSION)
    return data


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--author", default=os.environ.get("BEAM68_AUTHOR", "Beam68 contributors"))
    parser.add_argument("--uploader", default=os.environ.get("BEAM68_UPLOADER", ""))
    parser.add_argument("--replaces",action="append",default=[],help="Reviewed exact category/subcategory/filename of an older differently named package")
    args = parser.parse_args(argv)
    if not re.fullmatch(r'[^\s@<>]+@[^\s@<>]+\.[^\s@<>]+', args.uploader) or any(c in args.author for c in ('\r','\n')):
        print("error: supply a valid --uploader contact (or BEAM68_UPLOADER) and a single-line author", file=sys.stderr)
        return 1
    try:
        names=release_runtime_files(ROOT)
        data=readme(args.author,args.uploader,'Beam68.lha',args.replaces)
        if DIST.is_symlink() or (DIST.exists() and not DIST.is_dir()):
            raise ReleaseError("Refusing linked or non-directory Aminet output")
        DIST.mkdir(exist_ok=True)
        tool=os.environ.get('LHA') or shutil.which('lha')
        entries={'Beam68/'+name:(ROOT/name).read_bytes() for name in names}
        with tempfile.TemporaryDirectory(dir=DIST) as temp:
            temporary=Path(temp)/'Beam68.lha'
            lha_write(temporary,entries,tool)
            verify_lha(temporary,entries,tool)
            readme_file=Path(temp)/'Beam68.readme';readme_file.write_bytes(data)
            archive=DIST/'Beam68.lha'
            os.replace(temporary,archive);os.replace(readme_file,DIST/'Beam68.readme')
    except (ReleaseError,ValueError,OSError) as error:
        print('error: '+str(error),file=sys.stderr);return 1

    print(archive)
    print(DIST / "Beam68.readme")
    return 0


if __name__ == "__main__":
    sys.exit(main())
