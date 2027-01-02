# SPDX-License-Identifier: ISC
import os
from datetime import datetime, timezone
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch, Mock
import steam_companion as s


class CompanionTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory()
        self.root=Path(self.tmp.name)
        self.apps=self.root/'steamapps'; (self.apps/'common'/'Game').mkdir(parents=True)
    def tearDown(self): self.tmp.cleanup()
    def make(self, id=123, embedded=None, name='Synthetic Game', state='4', leaf='Game', root=None, extra=''):
        p=(root or self.apps)/f'appmanifest_{id}.acf'
        p.write_text(f'''// example
"AppState" {{
 "appid" "{embedded if embedded is not None else id}"
 "name" "{name}" "StateFlags" "{state}"
 "installdir" "{leaf}"
 "UserConfig" {{ "language" "english" }}
 {extra}
}}''',encoding='utf-8')
        return p
    def test_scan_valid(self):
        p=self.make()
        (self.apps/'loginusers.vdf').write_text('private fixture, do not read')
        (self.apps/'common'/'Game'/'appmanifest_999.acf').write_text('not a candidate')
        entries,ambiguous,excluded=s.scan([self.root,self.apps])
        self.assertEqual(list(entries),[123]); self.assertEqual(entries[123].manifest,p)
        self.assertEqual(entries[123].name,'Synthetic Game'); self.assertFalse(ambiguous or excluded)
    def test_mismatch_and_incomplete(self):
        self.make(123,embedded=456); self.make(124,state='6'); self.make(125,leaf='Missing')
        entries,ambiguous,excluded=s.scan([self.root]); self.assertFalse(entries or ambiguous); self.assertEqual(len(excluded),3)
    def test_path_injection(self):
        for leaf in ('../Game','/tmp','C:abc','..','Game.','Game\\\\evil'):
            with self.subTest(leaf=leaf):
                p=self.make(leaf=leaf)
                with self.assertRaises(s.ManifestError): s.load_entry(p)
    def test_duplicate_manifest_fields(self):
        for extra in ('"APPID" "123"','"appId" "456"','"stateflags" "4"'):
            with self.subTest(extra=extra):
                with self.assertRaises(s.ManifestError): s.load_entry(self.make(extra=extra))
    def test_duplicate_libraries(self):
        self.make()
        other=self.root/'other'/'steamapps'; (other/'common'/'Game').mkdir(parents=True)
        self.make(root=other)
        entries,ambiguous,_=s.scan([self.root,other])
        self.assertFalse(entries); self.assertEqual(ambiguous,{123})
    def test_symlinks(self):
        try: (self.apps/'appmanifest_123.acf').symlink_to(self.make(456))
        except OSError: self.skipTest('no symlink privileges')
        entries,_,_=s.scan([self.root]); self.assertEqual(list(entries),[456])
        (self.apps/'common'/'Game').rmdir()
        (self.apps/'common'/'Game').symlink_to(self.root,target_is_directory=True)
        entries,_,_=s.scan([self.root]); self.assertFalse(entries)
    def test_oversized_manifest(self):
        p=self.make(); p.write_bytes(b'x'*(s.MAX_BYTES+1))
        with self.assertRaises(s.ManifestError): s.load_entry(p)
    def test_parser(self):
        self.assertEqual(s.parse_vdf('"x" {"y" "a\\\"b"}'), {'x':{'y':'a"b'}})
        for text in ('"x"','"x" {','}', '"x" "a" "X" "b"', '"x" {'*(s.MAX_DEPTH+2)):
            with self.subTest(text=text[:30]):
                with self.assertRaises(s.ManifestError): s.parse_vdf(text)
    def test_uri_strict(self):
        self.assertEqual(s.steam_uri(123),'steam://run/123')
        for bad in (0,-1,2**32,'123',True):
            with self.assertRaises(s.ManifestError): s.steam_uri(bad)
        for bad in ('123/evil','123?x=3','123;calc','+123','001','１２３','4294967296'):
            with self.assertRaises(s.ManifestError): s.valid_id(bad)
    def test_explicit_dispatch(self):
        entry=s.load_entry(self.make()); dispatch=Mock()
        with self.assertRaises(s.ManifestError): s.launch(entry,'RUN 124',dispatch)
        dispatch.assert_not_called()
        s.launch(entry,'RUN 123',dispatch); dispatch.assert_called_once_with('steam://run/123')
    def test_revalidate(self):
        entry=s.load_entry(self.make()); dispatch=Mock()
        self.make(name='Changed')
        with self.assertRaises(s.ManifestError): s.launch(entry,'RUN 123',dispatch)
        dispatch.assert_not_called()
    def test_desktop_contract(self):
        with patch.object(s.sys,'platform','linux'),patch.object(s.subprocess,'run') as run:
            s.desktop_handoff('steam://run/123')
            run.assert_called_once_with(['/usr/bin/xdg-open','steam://run/123'],check=True,timeout=30)
        with patch.object(s.subprocess,'run') as run:
            with self.assertRaises(s.ManifestError): s.desktop_handoff('steam://run/123//argument')
            run.assert_not_called()
    def test_export_metadata_only_exclusive(self):
        self.make(123,name='Alpha')
        self.make(456,name='日本語')
        self.make(789,state='6')
        entries,_,_=s.scan([self.root])
        output=self.root/'steam-library.tsv'
        s.export_snapshot(entries,output,datetime(2027,1,2,9,0,tzinfo=timezone.utc))
        raw=output.read_bytes()
        self.assertEqual(raw,'PLZSTEAM1\n2027-01-02T09:00:00Z\n2\n123\tAlpha\n456\t日本語\n'.encode())
        self.assertNotIn(str(self.root).encode(),raw)
        with self.assertRaises(FileExistsError): s.export_snapshot(entries,output)
        self.assertEqual(output.read_bytes(),raw)
        with self.assertRaises(s.ManifestError): s.export_snapshot({i:entries[123] for i in range(513)},self.root/'too-many.tsv')
        self.assertFalse((self.root/'too-many.tsv').exists())
    def test_export_empty_snapshot(self):
        output=self.root/'empty.tsv'
        s.export_snapshot({},output,datetime(2027,1,2,9,0,tzinfo=timezone.utc))
        self.assertEqual(output.read_bytes(),b'PLZSTEAM1\n2027-01-02T09:00:00Z\n0\n')
    def test_terminal_sanitizes_unicode_format(self):
        self.assertEqual(s.display_name('x\u202ey'),'x?y')

if __name__=='__main__': unittest.main()
