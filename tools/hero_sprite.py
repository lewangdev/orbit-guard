"""Render the Orbit Guard title illustration. Requires Pillow."""
from pathlib import Path

from PIL import Image, ImageDraw

INK, DEEP, STEEL, BLUE, SKY, ICE = (0x0B1129, 0x172849, 0x334E75, 0x557DA2, 0x8FBCE0, 0xD9F6FF)
BROWN, COPPER, RUST, AMBER, SUN, GOLD, LIGHT, GLOW = (
    0x55213A, 0x93312D, 0xC95520, 0xF18918, 0xFFB717, 0xFFDC29, 0xFFF17A, 0xFFFFD6)
TEAL, CYAN, MINT = 0x066295, 0x13DFFE, 0xBAFFFF


def artwork():
    im = Image.new('I', (108, 72))
    d = ImageDraw.Draw(im)
    p, e = d.polygon, d.ellipse

    def line(color, *points, w=1):
        d.line(points, color, width=w)

    def disc(x, y, radius, color):
        e((x-radius, y-radius, x+radius, y+radius), color)

    # Far side tread and the underside of the hull.
    p([(17, 38), (77, 31), (95, 39), (95, 47), (89, 56),
       (79, 59), (73, 56), (49, 65), (16, 55)], INK)
    p([(31, 44), (85, 37), (79, 53), (53, 61)], STEEL)
    p([(49, 40), (81, 38), (76, 53), (50, 61)], DEEP)

    def tread(x, y):
        for n, dx in enumerate((0, 0, 0, -1, -3, -6)):
            u, v = x + dx, y + n * 3
            c = BLUE if n < 3 else STEEL
            p([(u, v), (u+11, v-4), (u+11, v-3), (u, v+1)], c)
            line(SKY if n < 3 else BLUE, (u, v), (u+10, v-4))
            line(DEEP, (u+4, v-1), (u+5, v-1))
            line(ICE if n < 3 else SKY, (u, v), (u+1, v))
    tread(83, 42)

    # Track silhouette with rounded ends, alternating shoes and recessed hubs.
    p([(3, 36), (49, 45), (62, 42), (67, 50), (67, 58),
       (60, 66), (48, 70), (41, 69), (10, 60), (3, 54), (1, 44)], INK)
    p([(3, 38), (47, 47), (53, 51), (56, 59), (53, 65), (47, 69),
       (40, 67), (10, 59), (4, 54), (2, 45)], STEEL)
    line(SKY, (3, 41), (3, 50), (5, 54), (9, 57), (41, 66), (48, 67), (53, 63))
    for x in range(10, 49, 5):
        y = 57 + (x-10)*9//33
        line(INK, (x, y), (x-1, y+3))
    for x, y in [(12, 48), (23, 51), (34, 54), (46, 57)]:
        disc(x, y, 8, INK)
        disc(x, y, 6, BLUE)
        disc(x, y+1, 5, DEEP)
        line(SKY, (x-4, y-3), (x-2, y-5), (x+2, y-5))
        disc(x, y, 3, STEEL)
        disc(x, y, 2, STEEL)
        disc(x, y, 1, SKY)
        line(ICE, (x-1, y-1), (x, y-1))
    tread(55, 53)

    # Front apron with a pair of recessed blue running lights.
    p([(49, 42), (88, 32), (87, 45), (80, 51), (63, 56), (50, 51)], BROWN)
    p([(51, 39), (86, 32), (85, 44), (80, 49), (64, 54), (51, 49)], RUST)
    p([(53, 41), (86, 32), (85, 43), (65, 50)], SUN)
    line(AMBER, (65, 51), (80, 46), w=2)
    for x, y in [(67, 46), (76, 43)]:
        p([(x, y), (x+6, y-2), (x+6, y+2), (x, y+4)], INK)
        line(CYAN, (x+1, y+1), (x+5, y))
        line(MINT, (x+1, y+2), (x+5, y+1))

    # Front deck, chamfered fenders, sunlit bevel and shaded skirt.
    p([(3, 32), (43, 20), (89, 28), (96, 35), (96, 40), (83, 44),
       (80, 41), (65, 46), (66, 50), (55, 54), (2, 40)], INK)
    p([(4, 32), (44, 21), (88, 29), (95, 35), (83, 39),
       (78, 37), (61, 43), (65, 46), (55, 50), (3, 36)], GOLD)
    p([(4, 35), (54, 48), (54, 52), (3, 39)], COPPER)
    line(AMBER, (4, 36), (53, 49), w=2)
    line(LIGHT, (4, 34), (54, 47), w=2)
    p([(54, 47), (65, 44), (65, 49), (54, 52)], AMBER)
    p([(83, 38), (95, 34), (95, 39), (83, 42)], AMBER)
    line(LIGHT, (54, 48), (65, 45))
    line(LIGHT, (83, 38), (95, 34))
    p([(11, 31), (41, 23), (81, 30), (63, 38), (44, 41)], RUST)
    p([(44, 40), (79, 30), (83, 35), (56, 43)], SUN)
    line(LIGHT, (53, 42), (82, 33), w=2)
    line(RUST, (61, 44), (79, 38))
    p([(59, 42), (80, 35), (82, 39), (64, 45)], GOLD)
    line(GLOW, (61, 42), (79, 36))
    for x, y in [(55, 48), (86, 38)]:
        line(BROWN, (x+1, y+2), (x+7, y), w=3)
        line(GLOW, (x+1, y+1), (x+6, y-1), w=2)
    for x in (7, 19, 31, 43):
        y = 35 + (x-4)//4
        line(COPPER, (x, y), (x-1, y+4))
        line(GLOW, (x+1, y), (x+2, y))
    # Aerial and turntable.
    line(INK, (17, 29), (10, 5), w=3)
    line(SKY, (17, 26), (11, 7))
    disc(10, 5, 2, INK)
    disc(10, 5, 1, CYAN)
    e((16, 25, 69, 39), DEEP)
    e((19, 24, 66, 37), COPPER)
    line(RUST, (38, 37), (49, 37), (62, 33), w=2)

    # Cast body, with a warm reflective side, a luminous roof and a front visor.
    p([(14, 17), (21, 11), (40, 6), (62, 9), (69, 14), (73, 26),
       (69, 31), (47, 39), (37, 38), (15, 32), (12, 28)], INK)
    p([(15, 17), (22, 12), (40, 7), (62, 10), (68, 15), (71, 26),
       (67, 30), (46, 37), (37, 36), (16, 31), (14, 28)], RUST)
    p([(15, 17), (38, 22), (37, 34), (16, 29)], AMBER)
    p([(16, 17), (38, 22), (38, 27), (15, 22)], SUN)
    p([(15, 17), (22, 12), (40, 7), (62, 10), (68, 15), (44, 23), (37, 23)], GOLD)
    p([(15, 17), (22, 12), (40, 7), (61, 10), (59, 12), (33, 20)], LIGHT)
    line(GLOW, (16, 17), (22, 12), (41, 7), (60, 10))
    p([(38, 22), (45, 22), (46, 36), (37, 34)], SUN)
    p([(45, 22), (67, 14), (71, 26), (67, 30), (46, 36)], GOLD)
    p([(46, 31), (70, 23), (70, 27), (64, 30), (46, 36)], SUN)
    line(LIGHT, (17, 18), (37, 22), (45, 22), (65, 15), w=2)
    line(GLOW, (37, 22), (44, 22), w=2)
    p([(46, 24), (60, 19), (62, 27), (47, 32)], BROWN)
    p([(47, 24), (59, 20), (61, 26), (48, 30)], INK)
    line(TEAL, (48, 26), (59, 22), w=2)
    line(CYAN, (48, 28), (59, 24), w=2)
    line(MINT, (49, 27), (52, 26), w=2)
    # Side lightning insignia.
    line(SUN, (25, 20), (31, 21))
    p([(26, 21), (30, 22), (27, 26), (30, 27), (21, 33), (24, 28), (20, 27)], COPPER)
    p([(26, 21), (30, 22), (26, 25), (30, 26), (21, 32), (24, 27), (20, 26)], GLOW)
    for x, y in [(17, 20), (17, 27), (34, 24), (34, 31), (41, 32)]:
        line(COPPER, (x, y), (x+1, y))
        line(LIGHT, (x, y-1), (x+1, y-1))
    # Low hatch with a raised handle.
    e((24, 5, 49, 16), COPPER)
    e((24, 4, 49, 14), AMBER)
    e((25, 3, 48, 12), LIGHT)
    e((26, 4, 47, 11), GOLD)
    line(GLOW, (25, 9), (27, 6), (32, 4), (41, 4))
    line(RUST, (32, 8), (32, 6), (40, 6), (40, 8), w=2)
    line(LIGHT, (33, 5), (40, 5))

    # Foreshortened barrel with gold facets and steel collars.
    def sleeve(x, y, dx, dy, radius, colors):
        for i in range(dx+1):
            u, v = x+i, y+round(dy*i/dx)
            e((u-radius//2-1, v-radius, u+radius//2+1, v+radius), INK)
        for i in range(dx+1):
            u, v = x+i, y+round(dy*i/dx)
            r = radius-1
            e((u-r//2, v-r, u+r//2, v+r), colors[0])
        for offset, color, weight in colors[1:]:
            line(color, (x, y+offset), (x+dx, y+dy+offset), w=weight)
    sleeve(64, 21, 7, -3, 9, (RUST, (-2, SUN, 8), (-5, LIGHT, 3), (-7, GLOW, 1)))
    sleeve(70, 18, 6, -2, 7, (DEEP, (-2, STEEL, 6), (-4, SKY, 2)))
    sleeve(75, 16, 20, -7, 6, (COPPER, (2, AMBER, 4), (-1, GOLD, 4), (-3, LIGHT, 3), (-4, GLOW, 1)))
    sleeve(91, 10, 8, -2, 7, (RUST, (1, SUN, 6), (-2, GOLD, 4), (-4, GLOW, 2)))
    e((96, 1, 105, 15), BROWN)
    e((97, 2, 105, 14), LIGHT)
    e((98, 3, 104, 13), INK)
    e((99, 5, 103, 12), DEEP)
    line(BLUE, (100, 11), (102, 11), (103, 9))

    # Outline on a separate layer to keep all internal edges pixel sharp.
    out = Image.new('I', im.size)
    mask = im.convert('L')  # Nonzero colors all saturate to 255.
    for dx, dy in ((-1, -1), (1, -1), (-1, 1), (1, 1), (0, -2), (2, 0), (0, 2), (-2, 0)):
        out.paste(INK, (dx, dy, 108+dx, 72+dy), mask)
    out.paste(im, (0, 0), mask)
    return out


def pack(rgb):
    v = (rgb >> 8 & 0xf800) | (rgb >> 5 & 0x7e0) | (rgb >> 3 & 31)
    return (v >> 8) | ((v & 255) << 8)


if __name__ == '__main__':
    hero = artwork()
    rows = ['// Generated by tools/hero_sprite.py. Byte-swapped RGB565, 0 transparent.',
            'static const uint16_t pix_hero[108*72] = {']
    for j in range(72):
        rows.append('    ' + ','.join(f'0x{pack(hero.getpixel((i,j))):04x}' for i in range(108)) + ',')
    rows.append('};\n')
    (Path(__file__).resolve().parents[1] / 'main/orbit_hero.inc').write_text('\n'.join(rows))
