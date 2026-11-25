"""Export the comment above each C function definition, for Ghidra.

  python3 exportcomments.py dat > comments_dat.tsv
  python3 exportcomments.py prg > comments_prg.tsv
  python3 exportcomments.py ccode > comments_ccode.tsv
  python3 exportcomments.py ccode-prg > comments_ccode_prg.tsv

Writes one line per commented function: name, file, comment (the text of the
/* ... */ block without its frame, line breaks as \\n). The Ghidra script
extracted/analysis/ghidra_scripts/ApplySourceComments.java puts these at the
top of the functions' plate comments. Assembly functions are left out: their
headers in the .s files were made from the Ghidra comments in the first place.
Code only the variants have (#if FIX_BUGS, #if !COPY_PROTECTION, #if C_CODE) is left out too.

The ccode mode exports the comments of the C_CODE files instead (the C versions of the ten assembly modules),
for extracted/analysis/ghidra_scripts/ApplyCCodeComments.java. One line per comment: kind, address, name, file,
text. kind 'plate' is the comment above a function (address: the one the comment starts or ends with, else
~ and the first one it names that is not another .s file's, else empty; name: the C function's); kind 'pre' is a comment inside a function that names an address of the
assembly (address: the first one it names). Static helpers whose comment names no address of their own are left
out (they have no function in Ghidra), and so are comments that are only an address and a label name.
The ccode-prg mode does the same for the loader's C_CODE files (prg/linea.c, prg/vectors.c), for PIRATES.PRG.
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


# the C files of linkdat.py's C_CODE_FILES (the .s glue files have no comments to export)
CCODE = ['seaeng.c', 'mapeng.c', 'meleeeng.c', 'asmutil.c', 'sound.c', 'mididigi.c', 'gfxprim.c', 'ikbd.c',
         'blit.c', 'lzw.c']
CCODE_PRG = ['linea.c', 'vectors.c']		# the loader's (mwcbuild.py --c-code)
ADDR = r'0x[0-9A-Fa-f]{5}\b'


def blank_comments(src):
    """src with comments and string / char literals blanked (same length), for counting braces."""
    return re.sub(r'''/\*.*?\*/|'(?:\\.|[^'\\\n])*'|"(?:\\.|[^"\\\n])*"''',
                  lambda m: re.sub(r'[^\n]', ' ', m.group(0)), src, flags=re.S)


def one_line(text):
    return ' '.join(text.split())


def ccode(which='dat'):
    for fn in CCODE if which == 'dat' else CCODE_PRG:
        src = (SRC[which] / fn).read_text(encoding='latin-1')
        code = blank_comments(src)
        headers = {}
        for m in DEF.finditer(src):
            text = clean(m.group(1))
            head = re.match(r'(' + ADDR + r')(?:\s+\w+)?:\s*', text) or re.match(r'(' + ADDR + r')[\s,]*', text)
            tail = re.search(r'\s+(' + ADDR + r')$', text)
            addr = head.group(1) if head else tail.group(1) if tail else ''
            if head:
                text = text[head.end():]
            elif tail:
                text = text[:tail.start()]
            else:	# 'RandomMod (0x2C8B2) with a stack argument': a hint, used if the name is not found
                hint = re.search(r'(?<!\.s )' + ADDR, text)
                addr = '~' + hint.group(0) if hint else ''
            line = src[src.rfind('\n', 0, m.start(2)) + 1:m.start(2)]
            headers[m.start()] = True
            if not addr and re.search(r'\bstatic\b', line):
                continue
            print(f'plate\t{addr.lower()}\t{m.group(2)}\t{fn}\t' + text.replace('\\', '\\\\').replace('\t', ' ').replace('\n', '\\n'))
        depth = 0
        last = 0
        for m in re.finditer(r'/\*((?:(?!\*/).)*)\*/', src, re.S):
            depth += code.count('{', last, m.start()) - code.count('}', last, m.start())
            last = m.start()
            if depth <= 0 or m.start() in headers:
                continue
            text = one_line(m.group(1))
            a = re.search(ADDR, text)
            if not a:
                continue
            rest = text[a.end():].lstrip(':,').strip() if a.start() == 0 else text
            named = a.start() == 0 and text[a.end():a.end() + 1] == ':'	# '0x2BEEC: parried'
            if not rest or not named and len(re.sub(ADDR, '', rest).split()) <= 1:	# '0x2BCAC FrameLoop'
                continue
            print(f'pre\t{a.group(0).lower()}\t\t{fn}\t' + rest.replace('\\', '\\\\').replace('\t', ' '))


if __name__ == '__main__':
    which = sys.argv[1] if len(sys.argv) > 1 else 'dat'
    if which == 'ccode':
        ccode()
    elif which == 'ccode-prg':
        ccode('prg')
    else:
        main(which)
