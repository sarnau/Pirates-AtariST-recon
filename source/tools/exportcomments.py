"""Export the comment above each C function definition, for Ghidra.

  python3 exportcomments.py dat > comments_dat.tsv
  python3 exportcomments.py prg > comments_prg.tsv

Writes one line per commented function: name, file, comment (the text of the
/* ... */ block without its frame, line breaks as \\n). The Ghidra script
extracted/analysis/ghidra_scripts/ApplySourceComments.java puts these at the
top of the functions' plate comments. Assembly functions are left out: their
headers in the .s files were made from the Ghidra comments in the first place.
Code only the variants have (#if FIX_BUGS, #if !COPY_PROTECTION, #if C_CODE) is left out too.
"""
import re, sys
from pathlib import Path

SRC = {'dat': Path(__file__).resolve().parent.parent / 'dat/src',
       'prg': Path(__file__).resolve().parent.parent / 'prg'}

# a comment, then a K&R function definition: [type] name(args) <parameter declarations> {
DEF = re.compile(r'/\*((?:(?!\*/).)*)\*/[ \t]*\n'
                 r'(?:#if[^\n]*\n)?'
                 r'^(?:[A-Za-z_][\w \t]*?[\s*]+)?([A-Za-z_]\w*)\s*\([^;{)]*\)[ \t]*\n'
                 r'(?:[^{;\n]*;[ \t]*(?:/\*[^\n]*\*/)?[ \t]*\n)*\{', re.M | re.S)


def clean(text):
    lines = text.split('\n')
    out = []
    for l in lines:
        l = l.rstrip()
        l = re.sub(r'^\s*\* ?', '', l) if re.match(r'^\s*\*', l) else l.strip()
        out.append(l)
    while out and not out[0]:
        out.pop(0)
    while out and not out[-1]:
        out.pop()
    return '\n'.join(out)


def variant_only(src, pos):
    """True if pos lies in code the shipped game does not have: #if FIX_BUGS, #if !COPY_PROTECTION, or the
    #else of #if COPY_PROTECTION."""
    variant = {'FIX_BUGS': True, '!COPY_PROTECTION': True, 'COPY_PROTECTION': False, '!FIX_BUGS': False,
               'C_CODE': True, '!C_CODE': False, 'C_CHECK': True}
    stack = []
    for m in re.finditer(r'^#[ \t]*(if|ifdef|ifndef|else|endif)\b([^\n]*)', src[:pos], re.M):
        d, cond = m.group(1), m.group(2).split('/*')[0].strip()
        if d.startswith('if'):
            stack.append([cond, variant.get(cond, bool(re.search(r'(?<!!)\b(?:FIX_BUGS|C_CODE|C_CHECK)\b|!COPY_PROTECTION', cond)))])
        elif d == 'else' and stack:
            c = stack[-1][0]
            stack[-1][1] = c in variant and not variant[c]
        elif d == 'endif' and stack:
            stack.pop()
    return any(v for _, v in stack)


def main(which):
    seen = set()
    for f in sorted(SRC[which].glob('*.c')):
        src = f.read_text(encoding='latin-1')
        for m in DEF.finditer(src):
            name, text = m.group(2), clean(m.group(1))
            if name in ('if', 'while', 'for', 'switch', 'return') or not text or name in seen:
                continue
            if variant_only(src, m.start(2)):
                continue
            seen.add(name)
            print(f'{name}\t{f.name}\t' + text.replace('\\', '\\\\').replace('\t', ' ').replace('\n', '\\n'))


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else 'dat')
