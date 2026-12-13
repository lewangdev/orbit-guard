"""Original Orbit Guard pixel art. Regenerate with python3 tools/orbit_sprites.py."""
from math import cos, hypot, pi, sin
from pathlib import Path


def stamp(pixels, x, y, rows, palette):
    for j, row in enumerate(rows):
        assert len(row) == len(rows[0]), row
        for i, key in enumerate(row):
            if key != '.':
                pixels[y + j][x + i] = palette[key]


def canvas(n):
    return [[0] * n for _ in range(n)]


# Edge, shadow, midtone, body, light, specular, cockpit and cockpit glint.
PAINT = (
    (0x462346, 0x924120, 0xEA8124, 0xFFC428, 0xFFE766, 0xFFFECC, 0x23DBFF, 0xCBFFFF),
    (0x1D3760, 0x415F8F, 0x739DCF, 0xACD6F6, 0xDBF6FF, 0xFFFFFF, 0xFE425A, 0xFFCB75),
    (0x531C48, 0x9D153E, 0xE12349, 0xFF4254, 0xFF8882, 0xFFF3C4, 0xFFE335, 0xFFF8CB),
    (0x351E59, 0x59279C, 0x8753D8, 0xBA80FB, 0xDEB7FF, 0xFFF0FF, 0x6FFFA4, 0xE2FFCA),
)


def cart(style, phase):
    p = dict(zip('ksmbhwcg', PAINT[style]))
    p['#'] = 0x080B1C
    a = canvas(18)
    # Stamped separately so the tracks cycle independently of the body.
    for x in (0, 13):
        pattern = ['#hbb#', '#msk#', '#bbm#', '#msk#']
        rows = ['.###.', '#whh#'] + [pattern[(i + phase) % 4] for i in range(11)]
        rows += ['#mbs#', '.###.']
        stamp(a, x, 3, rows, p)
    stamp(a, 4, 0, (
        '...####...',
        '...#wh#...',
        '...#bm#...',
        '.###hm###.',
        '#whkhmkhh#',
        '#bbkhmkbm#',
        '#m#whhh#s#',
        '#khhhbbbk#',
        '#khbbbmmk#',
        '#kw####bk#',
        '#khgcccbk#',
        '#kb####mk#',
        '#kmmbbmsk#',
        '#bs####sb#',
        '#hmkkkkmm#',
        '#msmssmsk#',
        '.########.',
    ), p)
    if style == 1:
        stamp(a, 5, 7, ('khhbbbbk', 'kwbbbbmk', 'kh####mk', 'kbgcccmk', 'km####sk'), p)
    elif style == 2:
        stamp(a, 5, 7, ('skwhhbks', 'khhbbbmk', 'kb####mk', 'kbgcccmk', 'kb####mk'), p)
    elif style == 3:
        stamp(a, 3, 5, ('#whk....khh#', '#bb#whhb#bb#', '#ms#hbbm#ms#'), p)
        stamp(a, 3, 11, ('#wm#....#hm#', '#bm#bbbb#bm#', '#msk####kms#'), p)
    return a


def core():
    a = canvas(18)
    stamp(a, 0, 0, (
        '.......####.......',
        '......#wwww#......',
        '##...#wll#hy#...##',
        '#w####lbbhyy####w#',
        '#lwwww#blh##wwwwl#',
        '#blhhlb####blhhlb#',
        '.#bll#shwwhs#llb#.',
        '#wlb#swyccyws#blw#',
        '#lb#wwycgacyww#bl#',
        '.##bl#ycaaay#lb##.',
        '.#wl#sycaadys#lw#.',
        '.#b#bhsyadyshb#b#.',
        '..##l#bsyysb#l##..',
        '...##.sbwwbs.##...',
        '.....#lbhhbl#.....',
        '....#lb#ll#bl#....',
        '....##.#bb#.##....',
        '.......####.......',
    ), dict(zip('#sblhwycgad', (0x111C36, 0x385380, 0x698EC3, 0xA6C8EA,
                                  0xD5F6FF, 0xFEFFFF, 0xFFCB49, 0x35F5FE,
                                  0xDBFFFF, 0x009EEB, 0x224BB0))))
    return a


def ball(phase):
    a = canvas(30)
    # Eight two-tone facets around a fixed, reflective steel sphere.
    for j, row in enumerate(a):
        for i in range(30):
            x, y = i - 14.5, j - 14.5
            for n in range(8):
                theta = (n + phase * 0.5) * pi / 4
                u = x * cos(theta) + y * sin(theta)
                v = x * sin(theta) - y * cos(theta)
                if 7 < u and u + abs(v) * 1.63 < 15.75:
                    row[i] = (0xF6FFFF if v < 0 else 0x8BB6DD) if u > 9 else 0x395A91
            r = hypot(x, y)
            if r > 9.7:
                continue
            if r > 8.6:
                color = 0xD3FAFF if x + y < 2 else 0x518ABF
            elif r > 7.8:
                color = 0x2D4778
            else:
                horizon = y + 0.045 * x * x + 0.22 * x
                if horizon < -4:
                    color = 0xA2D6F4
                elif horizon < -1:
                    color = 0xE2FAFF
                elif horizon < 1:
                    color = 0x85B2D8
                elif horizon < 3:
                    color = 0x243761
                elif horizon < 5:
                    color = 0x375C91
                else:
                    color = 0x5898C7
                if r > 6.15 and y > 0 and x > -4:
                    color = 0x4DE5FF
                if (x + 3.3) ** 2 + (y + 3.4) ** 2 < 6.5:
                    color = 0xFFFFFF
            row[i] = color
    return a


ICONS = (
    ('...www....', '..wwwww...', '..wwwwww..', '...wwwwww.',
     '....wwwwww', '...ww.wwww', '..ww...ww.', '.ww.......', 'ww........', 'ww........'),
    ('.wwwwwww.', 'wwwwwwwww', 'ww.....ww', 'ww.......', '.wwwwww..',
     '..wwwwww.', '.......ww', 'ww.....ww', 'wwwwwwwww', '.wwwwwww.'),
    ('...wwww...', '.wwwwwwww.', '.ww.w..ww.', 'ww..w...ww', 'ww..w...ww',
     'ww..www.ww', 'ww......ww', '.ww....ww.', '.wwwwwwww.', '...wwww...'),
    ('.www..www.', 'wwwwwwwwww', 'wggwwwwwww', 'wgwwwwwwww', 'wwwwwwwwww',
     '.wwwwwwww.', '..wwwwww..', '...wwww...', '....ww....'),
)
RIMS = (
    (0x146259, 0x039678, 0x42FFD9, 0xCBFFF2, 0xFFEF9E),
    (0x983C18, 0xCB690C, 0xFFD22A, 0xFFFFAC, 0xFFFFEA),
    (0x12398F, 0x006CD0, 0x4EE8FF, 0xCDFFFF, 0xFFFFFF),
    (0x941654, 0xE12E68, 0xFF80AD, 0xFFE3EE, 0xFFFFEA),
)


def drop(style):
    a = canvas(16)
    p = dict(zip('sbrgw', RIMS[style]))
    stamp(a, 0, 0, (
        '..ggggggrrrrrr..', '.gggggrrrrrrrrr.', 'ggssssssssssssrr',
        *(['grsbbbbbbbbbbsrr'] * 5), *(['rrsbbbbbbbbbbsrr'] * 4),
        'rrssssssssssssrr', 'rrssssssssssssrr', '.rrrrrrrrrrrrrr.', '..rrrrrrrrrrrr..',
    ), p)
    icon = ICONS[style]
    stamp(a, 3, 4, icon, dict(w=p['s'], g=p['s']))
    stamp(a, 3, 3, icon, dict(p, g=0xFF9BA7))
    return a


def tile(steel=False):
    a = canvas(8)
    if steel:
        rows = ('whhhhhh#', 'hwwwwbm#', 'hwlllbm#', 'hwlblbm#',
                'hwlllbm#', 'hbbbbmm#', 'hmmmmms#', '########')
        palette = dict(zip('whlbms#', (0xF3FFFF, 0xB1D9F4, 0x95B6D8, 0x7194BD,
                                        0x506993, 0x35486A, 0x192640)))
    else:
        rows = ('ohhhhhh#', 'hbbbbbm#', 'mssssss#', '########',
                'hhh#ohhh', 'bbm#hbbb', 'sss#msss', '########')
        palette = dict(zip('ohbms#', (0xFFAB68, 0xF37C47, 0xCA4327, 0xA13527,
                                      0x802533, 0x391B29)))
    stamp(a, 0, 0, rows, palette)
    return a


def rgb565(rgb):
    word = ((rgb >> 8) & 0xF800) | ((rgb >> 5) & 0x07E0) | ((rgb >> 3) & 0x1F)
    return (word >> 8) | ((word & 255) << 8)


def emit(data, depth, size, indent=''):
    if depth:
        rows = [emit(item, depth - 1, size, indent + '    ') for item in data]
    else:
        assert len(data) == size and all(len(row) == size for row in data)
        rows = [indent + '    ' + ','.join(f'0x{rgb565(px):04x}' for px in row) for row in data]
    return indent + '{\n' + ',\n'.join(rows) + ',\n' + indent + '}'


def generate():
    out = ['// Generated by tools/orbit_sprites.py. LCD byte-swapped RGB565. Zero is transparent.\n']
    assets = [
        ('cart', 18, (4, 2), [[cart(i, j) for j in range(2)] for i in range(4)]),
        ('core', 18, (), core()),
        ('ball', 30, (2,), [ball(i) for i in range(2)]),
        ('drop', 16, (4,), [drop(i) for i in range(4)]),
        ('brick', 8, (), tile()),
        ('steel', 8, (), tile(True)),
    ]
    for name, size, shape, data in assets:
        dims = ''.join(f'[{n}]' for n in shape)
        out.append(f'static const uint16_t pix_{name}{dims}[{size}*{size}] = '
                   + emit(data, len(shape), size) + ';\n')
    (Path(__file__).resolve().parents[1] / 'main/orbit_sprites.inc').write_text('\n'.join(out))


if __name__ == '__main__':
    generate()
