"""Link actual version records behind each game's unchanged IPC prefix."""
from pathlib import Path
import os
import shutil
import struct
import subprocess
import tempfile
import unittest

from tools import re5_module, re6_module
from tools.version import get_version

ROOT=Path(__file__).resolve().parents[1]

class ModuleVersionLayoutTests(unittest.TestCase):
    def test_actual_link_preserves_prefix_and_exact_record_tail(self):
        sdk=Path(os.environ.get('NXDK_MSYS_ROOT','C:/msys64'))/'opt/devkitpro'
        native=sdk/'devkitA64/bin/aarch64-none-elf-g++.exe'
        compiler=native if native.is_file() else Path(os.environ.get('CXX','C:/msys64/mingw64/bin/g++.exe'))
        env=dict(os.environ,PATH=str(compiler.parent)+os.pathsep+os.environ.get('PATH',''))
        prefix='aarch64-none-elf-' if compiler==native else ''
        linker=compiler.with_name(prefix+'ld.exe')
        objcopy=compiler.with_name(prefix+'objcopy.exe')
        target=subprocess.run([str(compiler),'-dumpmachine'],env=env,text=True,capture_output=True,check=True).stdout
        coff='mingw' in target or 'windows' in target
        for game,module,offset in ((5,re5_module,6496),(6,re6_module,128)):
            with self.subTest(game=game),tempfile.TemporaryDirectory() as temporary:
                stage=Path(temporary)
                for part in ('source','misc'):
                    shutil.copytree(ROOT/'third_party/exlaunch'/part,stage/part)
                module.stage_layout(stage)
                text=(stage/'misc/link.ld').read_text(encoding='utf-8')
                data=text.split('  .data : {',1)[1].split('  } :data',1)[0]
                # The native ELF record is exactly40 bytes. MinGW's COFF input
                # rounds initialized sections to16 bytes; inspect its40 wire bytes
                # while allowing only that container padding in this host probe.
                if coff:
                    data=data.replace(f'__re{game}_version_end__ - __re{game}_version_start__ == 40',
                                      f'__re{game}_version_end__ - __re{game}_version_start__ == 48')
                script=stage/'layout.ld';script.write_text('SECTIONS { .data : {'+data+'} }')
                declarations='''
#include "re4/module_version.hpp"
extern "C" {
__attribute__((used,section(".data.reGAMEversion"),aligned(8)))
const re4::ModuleVersionRecord version_record=re4::make_module_version_record(GAME,re4::kVersion);
unsigned char large_state[0x12345]={1};
__attribute__((used,section(".data.reGAMEcontrols"),aligned(8)))
unsigned char control[CONTROL]="CONTROL";
EXTRA
}
'''
                extras=''
                if game==5:
                    extras='''
__attribute__((used,section(".data.re5camera"),aligned(8))) unsigned char camera[5808]="CAMERA";
__attribute__((used,section(".data.re5runtime"),aligned(8))) unsigned char runtime[192]="RUNTIME";
__attribute__((used,section(".data.re5identity"),aligned(8))) unsigned char identity[112]="IDENTITY";
'''
                declarations=declarations.replace('CONTROL]',('384' if game==5 else '128')+']')
                declarations=declarations.replace('EXTRA',extras).replace('GAME',str(game))
                source,obj,linked,binary=(stage/name for name in ('layout.cpp','layout.o','linked.o','data.bin'))
                def command(args,success=True):
                    r=subprocess.run(list(map(str,args)),env=env,text=True,capture_output=True,timeout=30)
                    if success:self.assertEqual(r.returncode,0,r.stdout+r.stderr)
                    else:self.assertNotEqual(r.returncode,0)
                    return r
                def compile_source(text):
                    source.write_text(text,encoding='utf-8')
                    command([compiler,'-std=c++17','-c','-fno-common','-fno-ident','-I'+str(ROOT/'include'),source,'-o',obj])
                compile_source(declarations)
                command([linker,'-r','-T',script,obj,'-o',linked])
                command([objcopy,'-O','binary','--only-section=.data',linked,binary])
                raw=binary.read_bytes()
                self.assertEqual(raw.find(b'CONTROL'),0)
                if game==5:
                    for marker,at in ((b'IDENTITY',384),(b'RUNTIME',496),(b'CAMERA',688)):
                        self.assertEqual(raw.find(marker),at)
                self.assertEqual(raw.find(b'REMOD_VERSION_1\0'),offset)
                marker,abi,owner,version=struct.unpack_from('<16sII16s',raw,offset)
                self.assertEqual((marker,abi,owner),(b'REMOD_VERSION_1\0',1,game))
                self.assertEqual(version.rstrip(b'\0').decode('ascii'),get_version())
                for bad in (declarations.replace(f'.data.re{game}version','.data.missing'),
                            declarations.replace('version_record=','version_record[2]={').replace('record('+str(game)+',re4::kVersion);','record('+str(game)+',re4::kVersion),{}};')):
                    compile_source(bad)
                    result=command([linker,'-r','-T',script,obj,'-o',linked],success=False)
                    self.assertIn('module version size changed',result.stderr)

    def test_re6_unknown_linker_is_rejected_without_writing(self):
        with tempfile.TemporaryDirectory() as temporary:
            stage=Path(temporary);(stage/'misc').mkdir()
            p=stage/'misc/link.ld';p.write_text('SECTIONS { .data : { *(.data*) } }')
            before=p.read_bytes()
            with self.assertRaises(ValueError):re6_module.stage_layout(stage)
            self.assertEqual(p.read_bytes(),before)
