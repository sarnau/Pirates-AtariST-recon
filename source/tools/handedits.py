"""Hand edits of compiler output that the original binary shows.

Some code in PIRATES.DAT is compiler output that was edited by hand before it
was assembled (resource.s is a whole module of it, kept as .s). For a C module
with only a small edit, the source stays C and the build applies the edit:
  cc -S module.c  ->  edit(text)  ->  as  ->  module.o
EDITS maps a source file name to its edit function (assembly text -> text).
"""
import re


def filesel(s: str) -> str:
    """ScanSaveFiles: the original loop shares one test of Fsfirst's and Fsnext's
    result: `trap Fsfirst; X: move.l d0,d0; bne out; body; trap Fsnext; bra X`.
    The compiler gives `... trap Fsnext; move.l d0,d0; beq body` (2 bytes more),
    and no C form we tried gives the shared test. So the bottom test becomes a
    branch back to the top one: same behaviour, the original's bytes."""
    start = s.index('ScanSaveFiles_:')
    end = s.index('unlk', start)
    body = s[start:end]
    # the top test: right after Fsfirst (trap #1 with function 78)
    m = re.search(r'(\tmoveq\t\$78, d0\n\tmove\td0, -\(a7\)\n\ttrap\t\$1\n\taddq\t\$8, a7\n)(\tmove\.l\td0, d0\n\tbne\.s\t(L\d+)\n(L\d+):\n)', body)
    assert m, 'ScanSaveFiles: top test not found'
    body_label = m.group(4)
    new_body = body.replace(m.group(0), m.group(1) + 'LSCANTEST:\n' + m.group(2), 1)
    # the bottom test: after Fsnext (trap #1 with function 79)
    bottom = f'\tmoveq\t$79, d0\n\tmove\td0, -(a7)\n\ttrap\t$1\n\taddq\t$2, a7\n\tmove.l\td0, d0\n\tbeq.s\t{body_label}\n'
    assert new_body.count(bottom) == 1, 'ScanSaveFiles: bottom test not found'
    new_body = new_body.replace(bottom, bottom.replace(f'\tmove.l\td0, d0\n\tbeq.s\t{body_label}\n',
                                                       '\tbra.s\tLSCANTEST\t/ hand edit: share the top test\n'))
    return s[:start] + new_body + s[end:]


EDITS = {'filesel.c': filesel}


def prepare(tree, files):
    """For every file with an edit: compile it with cc -S (one extra emulator boot),
    apply the edit and leave the result as src/<STEM>.S in the tree. Returns
    {file: the ST path to compile instead}."""
    todo = [f for f in files if f in EDITS]
    if not todo:
        return {}
    for f in todo:
        stem = f.rsplit('.', 1)[0]
        p = tree.path / 'obj' / f'{stem.upper()}.S'
        if p.exists():
            p.unlink()
    log = tree.batch([f'cc -S -o c:\\obj\\{f.rsplit(".", 1)[0]}.s c:\\src\\{f}' for f in todo])
    out = {}
    for f in todo:
        stem = f.rsplit('.', 1)[0]
        p = tree.path / 'obj' / f'{stem.upper()}.S'
        if not p.exists():
            raise RuntimeError(f'cc -S {f} failed:\n{log}')
        tree.put(f'src/{stem.upper()}.S', EDITS[f](p.read_text()))
        out[f] = f'c:\\src\\{stem}.s'
    return out
