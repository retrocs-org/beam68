#!/usr/bin/env python3
"""Archive and isolation boundaries for the real Installer automation."""
import importlib.util
from pathlib import Path
import struct
import re
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
from release_support import lha_write, crc16
spec=importlib.util.spec_from_file_location('installer_automation',ROOT/'scripts/test-installer.py')
qa=importlib.util.module_from_spec(spec)
spec.loader.exec_module(qa)

REQUIRED={name:b'fixture' for name in ('Beam68/Install','Beam68/Install.info','Beam68/Beam68','Beam68/Beam68Ctl','Beam68/Beam68.cfg')}


def member(name,data=b'fixture',method=b'-lh0-',length=None):
    raw=name.encode('latin-1')
    body=method+struct.pack('<III',len(data),len(data) if length is None else length,0)+bytes((0x20,0,len(raw)))+raw+struct.pack('<H',crc16(data))
    return bytes((len(body),sum(body)&255))+body+data


class InstallerAutomation(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root=Path(self.temp.name)
        self.archive=self.root/'Beam68.lha'

    def put(self,extra=b''):
        self.archive.write_bytes(b''.join(member(name,data) for name,data in REQUIRED.items())+extra+b'\0')

    def test_valid_package_and_old_separators(self):
        lha_write(self.archive,REQUIRED)
        self.assertEqual(set(qa.archive_inventory(self.archive)),set(REQUIRED))
        self.archive.write_bytes(b''.join(member(name.replace('/','\xff'),data) for name,data in REQUIRED.items())+b'\0')
        self.assertEqual(set(qa.archive_inventory(self.archive)),set(REQUIRED))

    def test_unsafe_and_colliding_paths_rejected_before_extraction(self):
        for name in ('../escape','Beam68/../../escape','Beam68/C:outside','/absolute','Beam68//empty','Beam68/./dot','Other/file','Beam68/zero\0byte','beam68/Install','Beam68/install','Beam68/Beam68/file'):
            with self.subTest(name=name):
                self.put(member(name))
                with self.assertRaises(qa.QAError):qa.archive_inventory(self.archive)

    def test_missing_truncated_corrupt_and_unsupported_members(self):
        for data in (b'\0',member('Beam68/Install')[:-2],member('Beam68/Install',method=b'-lh1-')+b'\0',member('Beam68/Install',length=999)+b'\0'):
            self.archive.write_bytes(data)
            with self.assertRaises(qa.QAError):qa.archive_inventory(self.archive)
        self.put();data=bytearray(self.archive.read_bytes());data[1]^=1;self.archive.write_bytes(data)
        with self.assertRaises(qa.QAError):qa.archive_inventory(self.archive)
        self.put();self.archive.write_bytes(self.archive.read_bytes()+b'extra')
        with self.assertRaises(qa.QAError):qa.archive_inventory(self.archive)

    def test_oversize_member(self):
        self.put(member('Beam68/large',method=b'-lh5-',length=64*1024*1024+1))
        with self.assertRaises(qa.QAError):qa.archive_inventory(self.archive)

    def test_hash_checked_before_extractor(self):
        self.put()
        with patch.object(qa.subprocess,'run') as process:
            for digest in ('bad','0'*64):
                with self.assertRaises(qa.QAError):qa.extract_checked(self.archive,digest,self.root/'unpack','lha')
            process.assert_not_called()
        self.assertFalse((self.root/'unpack').exists())

    def test_extracted_content_must_match_headers(self):
        import hashlib
        self.put();digest=hashlib.sha256(self.archive.read_bytes()).hexdigest()
        def extract(command,**kwargs):
            for name,data in REQUIRED.items():
                target=kwargs['cwd']/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(data)
            return type('Result',(),{'returncode':0})()
        with patch.object(qa.subprocess,'run',side_effect=extract):
            self.assertEqual(qa.extract_checked(self.archive,digest,self.root/'good','lha'),digest)
        def corrupt(command,**kwargs):
            extract(command,**kwargs)
            (kwargs['cwd']/'Beam68/Install').write_bytes(b'changed')
            return type('Result',(),{'returncode':0})()
        with patch.object(qa.subprocess,'run',side_effect=corrupt):
            with self.assertRaises(qa.QAError):qa.extract_checked(self.archive,digest,self.root/'bad','lha')

    def test_collect_excludes_licensed_os_and_only_copies_reports(self):
        guest=self.root/'guest';output=self.root/'reports';output.mkdir()
        auto=guest/'profile/AutoRun';auto.mkdir(parents=True)
        (auto/'upgrade-proof.txt').write_text('PASS')
        (auto/'Startup').write_text('private startup')
        osfile=guest/'profile/Drives/System/C/Version';osfile.parent.mkdir(parents=True);osfile.write_bytes(b'licensed')
        (guest/'junit.xml').write_text('<testsuite/>')
        qa.collect(output,guest)
        self.assertEqual({p.name for p in output.iterdir()},{'upgrade-proof.txt','junit.xml'})

    def test_native_entrypoints_require_disposable_run(self):
        runner=re.sub(r'\s+', '', (ROOT/'tests/native/installer_lifecycle_qa.c').read_text())
        self.assertIn('argc!=5||strcmp(argv[1],"DISPOSABLE-QA")',runner)
        self.assertIn('strstr(startup,token)',runner)
        self.assertIn('QA_UNINSTALL_KEEP',runner)
        self.assertIn('QA_UNINSTALL_REMOVE',runner)
        driver=re.sub(r'\s+', '', (ROOT/'tests/native/installer_driver.c').read_text())
        self.assertIn('argc!=2||strcmp(argv[1],"DISPOSABLE-QA")',driver)
        self.assertIn('matches((constchar*)window->Title,title)',driver)


if __name__=='__main__':unittest.main()
