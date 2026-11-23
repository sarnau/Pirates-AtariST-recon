"""Animate the Pirates! sword-fight moves from the fencing move table (Data 1, gFencingMoves).

Data 1: 16 bytes joystick -> command (keypad style 1..9, 5 = none), then 39 states x 24 bytes:
  +0..2 sprite part (MSpr 0x80 + n = player 'YOUnn', 0xA0 + n = opponent 'HIMnn')
  +3..5 / +6..8 signed x / y offset of each part     +9 pose shown (35..38 alias other poses)
  +10..18 next state for command 1..9 (bit 7: take +19 instead while the button is held)
  +20 x step (bit 7 set: +(b & 0x7f), else -b)   +21 attack bits  +22 guard mask  +23 AI move code

Placement, as MeleeStep (0x2BC96) and the sprite engine (AnimateSprites 0x2072E,
SpriteSetImage 0x20258, SpriteSetPosition 0x20372) do it:
  player (right side, facing left):  x = X - dx,  y = Y + dy
  opponent (left side, facing right): x = X + dx,  y = Y + dy
  parts 0 and 2 add a per-pose correction: x += T[pose*4 + u], y += T[pose*4 + 2 + u]
  (u = 0 for part 0, 1 for part 2; T = 0x32018 for the player, 0x320A4 for the opponent)
  the sprite is drawn at (x - 24 + hx, y - 50 + hy), hx/hy = MSpr header words +6/+8
  parts 0x13..0x17 are hidden; slots are drawn 15..0, so part 2 is at the back, part 0 in front.
The player's x moves by the state's step each frame (towards the opponent on a lunge).

usage: python3 -I fencing.py <extracted dir>   ->  images/fencing/
"""
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gifio, pngio, render_sprites as rs

ROOT = sys.argv[1] if len(sys.argv) > 1 else '.'
# commands in the fencer's own frame (joystick up -> 2, down -> 8; the player faces left, so left = forward)
NAMES = {1: 'up_back', 2: 'up', 3: 'up_forward', 4: 'back', 5: 'none',
         6: 'forward', 7: 'down_back', 8: 'down', 9: 'down_forward'}
BG = 16


def sb(b): return b - 256 if b > 127 else b


def load():
    rs.ROOT = ROOT
    spr = {}
    d = os.path.join(ROOT, 'resources', 'APIRATES', 'MSpr')
    for f in os.listdir(d):
        if f.endswith('.bin'):
            b = open(os.path.join(d, f), 'rb').read()
            w, h, pix = rs.decode_mspr(b)
            spr[int(f[:4])] = (w, h, pix, struct.unpack_from('>hh', b, 6))
    table = open(os.path.join(ROOT, 'resources', 'APIRATES', 'Data', '0001.bin'), 'rb').read()
    states = [table[16 + 24 * n:16 + 24 * n + 24] for n in range(39)]
    img = open(os.path.join(ROOT, 'ghidra_input', 'PIRATES_DAT_base10000.bin'), 'rb').read()
    adj = {'player': [sb(x) for x in img[0x32018 - 0x10000:0x32018 - 0x10000 + 4 * 39]],
           'opponent': [sb(x) for x in img[0x320A4 - 0x10000:0x320A4 - 0x10000 + 4 * 39]]}
    return spr, states, adj, rs.palette_at(0x37538)


def place(canvas, spr, states, adj, state, who, X, Y):
    pose = states[state][9]
    s = states[pose]
    bank, sign, t = (0x80, -1, adj['player']) if who == 'player' else (0xA0, 1, adj['opponent'])
    H, W = len(canvas), len(canvas[0])
    for k in (2, 1, 0):
        part = s[k]
        if 0x13 <= part <= 0x17:
            continue
        x, y = X + sign * sb(s[3 + k]), Y + sb(s[6 + k])
        if k != 1:
            u = 1 if k == 2 else 0
            x += t[pose * 4 + u]; y += t[pose * 4 + 2 + u]
        w, h, pix, (hx, hy) = spr[part + bank]
        x0, y0 = x - 24 + hx, y - 50 + hy
        for yy in range(h):
            if 0 <= y0 + yy < H:
                row, src = canvas[y0 + yy], pix[yy]
                for xx in range(w):
                    v = src[xx]
                    if v != 16 and 0 <= x0 + xx < W:
                        row[x0 + xx] = v


def step(states, state):
    b = states[state][20]
    return (b & 0x7f) if b & 0x80 else -b


def sequence(states, cmd, hold=10, release=8, button=False):
    st, seq = 0, []
    for i in range(hold + release):
        c = cmd if i < hold else 5
        nxt = states[st][9 + c]
        st = states[st][19] if (nxt & 0x80 and button) else nxt & 0x3f
        seq.append(st)
    return seq


W, H, Y = 200, 76, 112
OPP_X, PLAYER_X = 64, 148


def duel_frame(spr, states, adj, st, px):
    c = [[BG] * W for _ in range(H)]
    place(c, spr, states, adj, 0, 'opponent', OPP_X, Y)
    place(c, spr, states, adj, st, 'player', px, Y)
    return c


def main():
    out = os.path.join(ROOT, 'images', 'fencing'); os.makedirs(out, exist_ok=True)
    for f in os.listdir(out):
        os.remove(os.path.join(out, f))
    spr, states, adj, pal = load()
    pal = pal + [(40, 40, 40)]
    scale = 3
    up = lambda im, s: [[v for v in r for _ in range(s)] for r in im for _ in range(s)]
    # every pose of both fencers
    cw, ch = 96, 76
    for who, X in (('player', 60), ('opponent', 44)):
        cols = 7
        grid = [[BG] * (cw * cols) for _ in range(ch * 5)]
        for n in range(35):
            cell = [[BG] * cw for _ in range(ch)]
            place(cell, spr, states, adj, n, who, X, Y)
            gx, gy = (n % cols) * cw, (n // cols) * ch
            for y in range(ch):
                grid[gy + y][gx:gx + cw] = cell[y]
        pngio.write(os.path.join(out, f'poses_{who}.png'), up(grid, 2), pal)
    # one duel GIF per command, and a keypad grid
    seqs = {c: sequence(states, c) for c in range(1, 10) if c != 5}
    frames_by_cmd = {}
    for c, seq in seqs.items():
        px, frames = PLAYER_X, []
        for st in seq:
            px += step(states, st)
            px = max(OPP_X + 24, min(W + 10, px))
            frames.append(duel_frame(spr, states, adj, st, px))
        frames_by_cmd[c] = frames
        gifio.write(os.path.join(out, f'move_{c}_{NAMES[c]}.gif'), [up(f, scale) for f in frames], pal, [10] * len(frames))
    n = max(len(f) for f in frames_by_cmd.values())
    keypad = [[3, 2, 1], [6, 5, 4], [9, 8, 7]]          # as the joystick is pushed (forward = left)
    idle = duel_frame(spr, states, adj, 0, PLAYER_X)
    grid_frames = []
    for i in range(n):
        g = [[BG] * (W * 3) for _ in range(H * 3)]
        for r, row in enumerate(keypad):
            for ci, c in enumerate(row):
                im = idle if c == 5 else frames_by_cmd[c][min(i, len(frames_by_cmd[c]) - 1)]
                for y in range(H):
                    g[r * H + y][ci * W:(ci + 1) * W] = im[y]
        grid_frames.append(up(g, 2))
    gifio.write(os.path.join(out, 'moves_keypad.gif'), grid_frames, pal, [10] * len(grid_frames))
    print('fencing:', sorted(os.listdir(out)))


if __name__ == '__main__':
    main()
