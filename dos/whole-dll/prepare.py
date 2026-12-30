r"""Write the build inputs for ELWIC.DLL: BUILD.LNK, INC.CFG and RUN.BAT.

The C is compiled straight from ../../SRC (mounted as M:); no source is copied or changed.
Compiler options come from the original SRC/MAKDLL.CFG, and the link line is that of
SRC/BUILD.LNK with this pipeline's drive paths.  Borland C++ 3.0 is required: 3.1 makes other code.
"""
from hashlib import sha256
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEDOS = Path.home().joinpath('agent/dedos')
# the original DLL from the game's distribution; read only to check its hash and by compare.py
DLL = DEDOS / 'research/nextgen-bbs/linux-live/byo-all/infinity/ELWIC.DLL'
SHA = 'feaee6545416c902c3dbdc6d6f6ad8b95107c915d9c05328f53a8af421767267'
TOOLS = {
    'BCC.EXE': 'e56c6d228191e33665802e3affd9f44803af7c19c0c5a591c28ad10ffcdada6f',
    'TLINK.EXE': 'ac0ac8b0084e06e9916ee12602aa4fcba998f7b702fc2adf4a213564288147c7',
    'IMPLIB.EXE': 'b7ce6c594c0eb82de2d1d99510a769f31436f4e34dcbdbfead8620968192213a',
}
# the original link order; INFDATA (data only) comes before INFUT2
OBJECTS = ['INF', 'INFTIME', 'INFINQ', 'INFRCO', 'INFITEM', 'INFUTL', 'INFCMDS', 'INFATTR', 'INFOUT',
           'INFPLACE', 'INFCOMP', 'INFCOMB', 'INFROUS', 'INFDATA', 'INFUT2']
IMPLIBS = [('GALIMP', 'MAJORBBS'), ('MSGIMP', 'GALMSG'), ('GSBLIMP', 'GALGSBL')]


def put(name, lines):
    (HERE / name).write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def main():
    got = sha256(DLL.read_bytes()).hexdigest()
    assert got == SHA, f'reference DLL is {got}'
    for name, want in TOOLS.items():
        got = sha256((DEDOS / 'toolchains/bc30/BIN' / name).read_bytes()).hexdigest()
        assert got == want, f'{name} is {got}'
    put('INC.CFG', ['-Im:\\;p:\\inc;s:\\;b:\\include', '-Lb:\\lib'])
    put('BUILD.LNK', ['p:\\bc3\\lib\\c0phdll +'] + [o + ' +' for o in OBJECTS[:-1]] + [
        OBJECTS[-1], 'ELWIC.DLL', 'ELWIC.MAP /m',
        'p:\\bc3\\lib\\phapi ' + ' '.join(l for l, _ in IMPLIBS) + ' /Twd /s /n',
        'm:\\elwic.def'])
    bat = ['@echo off', 'path b:\\bin']
    for o in OBJECTS:
        bat.append(f'b:\\bin\\bcc @m:\\MAKDLL.CFG @INC.CFG m:\\{o}.C > {o}.LOG')
    for i, (lib, d) in enumerate(IMPLIBS):
        bat.append(f'b:\\bin\\implib {lib}.LIB m:\\{d}.DEF {">>" if i else ">"} IMPLIB.LOG')
    bat += ['b:\\bin\\tlink @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto failed', 'echo 0 > LINK.RC', 'goto done',
            ':failed', 'echo 1 > LINK.RC', ':done', 'exit']
    put('RUN.BAT', bat)


if __name__ == '__main__':
    main()
