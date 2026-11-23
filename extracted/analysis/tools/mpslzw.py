"""MPS Labs LZW decompressor, a direct port of PIRATES.DAT 0x303A0 (LZW_Decompress).

Bit stream: big-endian 16-bit words, codes taken least-significant-bit first.
The low byte of the first word is the maximum code width (11 in Pirates!); its high
byte is already the first 8 data bits. Codes start at 9 bits; no clear code: when the
dictionary is full at the maximum width it is reset to the 256 literals. An odd final
byte is read as 8 more bits. Like the original, the very first code (and the first after
a reset) also creates a dictionary entry whose prefix is the previous code.

usage: python3 -I mpslzw.py <in> <out> [offset] [length]
"""
import sys


class LZWError(ValueError):
    pass


def decompress(src, length=None):
    if length is None:
        length = len(src)
    end = length & ~1
    odd = length & 1
    pos = 0
    word = (src[0] << 8) | src[1]; pos = 2
    maxbits = word & 0xff
    avail = 8                                   # unused high bits left in `word`
    prefix = [-1] * 2048
    suffix = list(range(256)) + [0] * (2048 - 256)
    out = bytearray()
    prev = 0                                    # fp-4 in the original (uninitialised there)
    last = 0                                    # d2: first byte of the last string
    while True:
        # (re)initialise the dictionary
        for i in range(2048):
            prefix[i] = -1
            suffix[i] = i if i < 256 else 0
        nbits, nxt, mask, limit = 9, 256, 511, 512
        while True:
            bits = (word >> (16 - avail)) & 0xffff if avail < 16 else word
            while avail < nbits:
                if pos >= end:
                    if odd:
                        odd = 0
                        word = src[pos]; pos += 1
                        bits |= (word << avail) & 0xffff
                        avail += 8
                        continue
                    return bytes(out)
                word = (src[pos] << 8) | src[pos + 1]; pos += 2
                bits |= (word << avail) & 0xffff
                avail += 16
            avail -= nbits
            code = bits & mask
            cur = code
            if code > nxt:
                raise LZWError(f'bad code {code} (next {nxt}) at input byte {pos}')
            stack = []
            if code == nxt:                     # KwKwK
                stack.append(last)
                code = prev
            while prefix[code] != -1:
                stack.append(suffix[code])
                code = prefix[code]
            last = suffix[code]
            out.append(last)
            out.extend(reversed(stack))
            prefix[nxt] = prev
            suffix[nxt] = last
            prev = cur
            nxt += 1
            if nxt < limit:
                continue
            nbits += 1
            limit <<= 1
            mask = limit - 1
            if nbits > maxbits:
                break                           # dictionary full: reset


if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read()
    off = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0
    n = int(sys.argv[4], 0) if len(sys.argv) > 4 else len(d) - off
    out = decompress(d[off:off + n], n)
    open(sys.argv[2], 'wb').write(out)
    print(f'{n} -> {len(out)} bytes')
