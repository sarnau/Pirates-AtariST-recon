"""The Mark Williams C toolchain under Hatari: install it, run a batch of commands.

Run with the hatari-mcp package on the path:
  cd /Users/sarnau/Downloads/Hatari/hatari-mcp && uv run python -I <script>

  import mwcenv
  tree = mwcenv.Tree()                       # cached install in source/build/tree
  tree.put('src/vgame.c', text)              # host-side files under C:\\
  log = tree.batch(['cc -c -o c:\\obj\\vgame.o c:\\src\\vgame.c'])

batch() writes the commands into msh's PROFILE, boots once, and runs them all;
it waits for a marker object that the last command compiles, then quits. One
boot costs about 20 s; each compile a few seconds more.
"""
import shutil, time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
MWC = Path('/Users/sarnau/Hatari_C/Compiler/Mark Williams C')
MWC305 = MWC / 'Mark Williams C for the Atari ST, 3.0.5'
MWC217 = MWC / 'Mark Williams C 2.1.7 (Atari ST)'
CRT0_217 = MWC217 / 'mark_williams_1/LIB/CRTS0.O'

PROFILE_HEAD = [
    'set PATH=c:\\bin,',
    'set SUFF=,.prg,.tos,.ttp',
    'set LIBPATH=c:\\lib,c:\\bin,',
    'set TMPDIR=c:\\tmp\\',
    'set INCDIR=c:\\include\\',
]


def install(tree: Path) -> None:
    """Lay out C:\\bin, \\lib, \\include, \\tmp the way MWC 3.0.5's INSTALL.DAT does,
    with crts0.o from 2.1.7 (the start-up code the game was linked with) and
    2.1.7's libm.a kept as lib\\LIBM217.A."""
    for line in (MWC305 / 'Disk 1/INSTALL.DAT').read_text(errors='replace').splitlines():
        parts = line.split()
        if len(parts) < 3 or not parts[0].isdigit():
            continue
        disk, name, directory = parts[0], parts[1], parts[2]
        found = [p for p in (MWC305 / f'Disk {disk}').rglob('*') if p.is_file() and p.name.lower() == name.lower()]
        if found:
            dest = tree / directory.strip('\\').lower()
            dest.mkdir(parents=True, exist_ok=True)
            shutil.copy(found[0], dest / name.upper())
    for d in ('tmp', 'src', 'obj'):
        (tree / d).mkdir(exist_ok=True)
    shutil.copy(CRT0_217, tree / 'lib/CRTS0.O')
    libm = [p for p in MWC217.rglob('*') if p.is_file() and p.name.upper() == 'LIBM.A']
    if libm:
        shutil.copy(libm[0], tree / 'lib/LIBM217.A')
    (tree / 'src/MARKER.C').write_text('int marker_;\n')


class Tree:
    def __init__(self, path: Path = None, fresh: bool = False):
        # PIRATES_TREE selects a private tree, so several agents can each run their own emulator
        import os
        self.path = Path(path or os.environ.get('PIRATES_TREE') or ROOT / 'source/build/tree')
        if fresh and self.path.exists():
            shutil.rmtree(self.path)
        if not (self.path / 'bin/CC.TTP').exists():
            self.path.mkdir(parents=True, exist_ok=True)
            install(self.path)

    def put(self, rel: str, content) -> Path:
        p = self.path / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(content, (bytes, bytearray)):
            p.write_bytes(content)
        else:
            p.write_text(content)
        return p

    def batch(self, commands, timeout_s: float = 600.0) -> str:
        """Run shell commands in msh, one boot. Returns the console output."""
        from hatari_mcp import server as h
        marker = self.path / 'obj/MARKER.O'
        if marker.exists():
            marker.unlink()
        lines = PROFILE_HEAD + list(commands) + ['cc -c -o c:\\obj\\marker.o c:\\src\\marker.c']
        (self.path / 'bin/PROFILE').write_text('\r\n'.join(lines) + '\r\n')
        h.start()
        try:
            h.set_turbo(True)
            h.mount_gemdos(str(self.path))
            h.run_program('C:\\BIN\\MSH.PRG', wait=False)
            t0 = time.time()
            while not marker.exists() and time.time() - t0 < timeout_s:
                time.sleep(1)
            time.sleep(1)
            out = h.console_output()
        finally:
            h.quit()
        if not marker.exists():
            out += f'\n[batch timed out after {timeout_s:.0f} s]'
        return out
