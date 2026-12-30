"""Stage the inputs of the DPINOVA.DLL (NovaTrek 1.10, The Major BBS 6 DOS) build in obj/ and ref/.

The sources come from SRC/.  Compiler options are those of the Major BBS 6.2 SDK's MAKDLL.CFG, link options those of
its link step.  Every other input is a genuine vendor file that DOS reads from the build kit (K:, see dos.py).
"""
import io, zipfile
from hashlib import sha256
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC, OBJ, REF = HERE / 'SRC', HERE / 'obj', HERE / 'ref'
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/NovaTrek/'
               'NovaTrek 1.10 DOS.zip')
DLL, MSGFILE = 'DPINOVA.DLL', 'DPINOVA.MSG'
ARCHIVE_SHA = '117ff3cff9e2c29e8b6079798d7649e5d2ea0e4b86f8c74ea351bf7e9fb8b3d7'
SHA = 'f462c5e683b6fb9293404e9f2b28643a853185f52cd3a982c78b0598bc992b99'
OBJECTS = ['DPINOVA']
CFG = ['-2 -P-c -d -mh! -h -Tt', '-O -DTSC_C -DPHARLAP -K -c', '-O -Ob -Oe -Os -k- -Ol -Op',
       '-weas -wpin -wamb -wamp -wdef -wnod -w-pro', '-wstv -wuse -wcln -wsig -wucp -g255',
       r'-I.;K:\BBSV6\SRC;K:\BC31\INCLUDE;K:\RUN286\INC']
START = r'K:\RUN286\BC3\LIB\C0PHDLL K:\RUN286\BC3\LIB\FPDMY'
LIBS = [r'K:\RUN286\BC3\LIB\PHAPI', r'K:\BC31\LIB\MATHH', r'K:\BBSV6\DLIB\GALIMP', r'K:\BBSV6\DLIB\GSBLIMP']


def member(name):
    """One file straight from the release archive (read only): it stands in the archive's inner DPINOVA.ZIP."""
    data = ARCHIVE.read_bytes()
    assert sha256(data).hexdigest() == ARCHIVE_SHA, 'not the NovaTrek 1.10 archive'
    outer = zipfile.ZipFile(io.BytesIO(data))
    inner = next(n for n in outer.namelist() if n.upper().endswith('DPINOVA.ZIP'))
    return zipfile.ZipFile(io.BytesIO(outer.read(inner))).read(name)


def put(name, lines):
    (OBJ / name).write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def main():
    """Fill ref/ and obj/: the original, sources with DOS line ends, the release's message file, batch files."""
    REF.mkdir(exist_ok=True)
    original = member(DLL)
    assert sha256(original).hexdigest() == SHA, 'not the NovaTrek 1.10 DLL'
    (REF / DLL).write_bytes(original)
    (OBJ / MSGFILE).write_bytes(member(MSGFILE))         # BBSMSX makes the message numbers, DPINOVA.H, of it
    for f in SRC.iterdir(): (OBJ / f.name).write_bytes(f.read_bytes().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'))
    put('CC.CFG', CFG)
    put('BUILD.LNK', [START + ' +'] + [o + ' +' for o in OBJECTS[:-1]] + [
        OBJECTS[-1], DLL, 'DPINOVA.MAP', ' '.join(LIBS) + ' /Twd /s /n', 'DPINOVA.DEF'])
    put('RUN.BAT', ['@echo off', r'path k:\bc31\bin', r'k:\bbsv6\bbsmsx DPINOVA > MSX.LOG'] +
        [f'bcc +CC.CFG {o}.C > {o}.LOG' for o in OBJECTS] +
        ['tlink @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto done', 'echo ok > LINK.OK', ':done', 'exit'])
