import sys, struct
sys.path.insert(0, '.')
import stx
DAT = '/Users/sarnau/Downloads/Pirates-AtariST-recon/extracted/ghidra_input/PIRATES_DAT_base10000.bin'
STX = '/Users/sarnau/Downloads/Pirates-AtariST-recon/pirates!_microprose_software_(usa)/pirates!_microprose_software_(usa).zip.DiskA.stx'
img = open(DAT, 'rb').read()
def mem(a, n): return img[a-0x10000:a-0x10000+n]
def crc(data, nwords, init, poly):
    c = init & 0xffff
    for i in range(nwords):
        w = struct.unpack_from('>H', data, 2*i)[0]
        for _ in range(16):
            c ^= (w & 0x8000); w = (w << 1) & 0xffff
            top = c & 0x8000; c = (c << 1) & 0xffff
            if top: c ^= poly
    return c
t = [t for t in stx.parse(STX)['tracks'] if t['track'] == 79][0]
sec = {s['num']: s['data'] for s in t['sectors']}
TRACE = 0x73212053            # value the loader puts in vector $24
hi, lo = TRACE >> 16, TRACE & 0xffff
ncode = struct.unpack('>H', mem(0x1f59e, 2))[0]
codecrc = crc(mem(0x1f37a, 2*ncode), ncode, hi, lo)
buf = sec[247] + sec[9] + sec[245] + sec[246]
result = crc(buf, 841, lo, codecrc)
print(f'code words {ncode}, code CRC {codecrc:04x}, disk-check result {result:04x} ({result})')
# tamper checks on the protection code
print('1d36a check: %04x (expects 574c)' % crc(mem(0x1f37a, 2*ncode), ncode, 0x8005, 0x0fff))
print('19af6 check: %04x (expects c613)' % crc(mem(0x1f37a, 2*(ncode-8)), ncode-8, 0x1234, 0x4321))
k = crc(mem(0x1f37a, 2*ncode), ncode, 0xffff, 0x8005)
w = struct.unpack('>H', mem(0x28682, 2))[0]
print('28666: CRC %04x, word at 28682 %04x -> %04x' % (k, w, (w + k) & 0xffff))
