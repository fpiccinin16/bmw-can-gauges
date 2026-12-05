"""
Erzeugt LVGL-Schriften im Punktmatrix-Look (5 × 7 Punkte pro Zeichen, eigene Zeichnung, wahlweise fett).
Jeder Punkt ist ein Quadrat mit kleinem Abstand – wie ein klassisches LCD.

Aufruf (im Ordner firmware):
    python tools/gen_pixelfont.py
Für das runde 2,1"-Display (480 × 480). Punkt, Komma und Doppelpunkt sind schmal (3 statt 7 Spalten Vorschub).
Schreibt src/fonts/font_r_xs.c, font_r_s.c, font_r_m.c und font_r_xl.c.
"""
import os

# 5 × 7 Punkte, "#" = Punkt. Nur Grossbuchstaben – die Oberfläche schreibt Titel in Versalien.
G = {
    " ": [".....", ".....", ".....", ".....", ".....", ".....", "....."],
    "0": [".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
    "1": ["..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."],
    "2": [".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"],
    "3": ["#####", "...#.", "..#..", "...#.", "....#", "#...#", ".###."],
    "4": ["...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."],
    "5": ["#####", "#....", "####.", "....#", "....#", "#...#", ".###."],
    "6": ["..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###."],
    "7": ["#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."],
    "8": [".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."],
    "9": [".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.."],
    ".": [".....", ".....", ".....", ".....", ".....", ".##..", ".##.."],
    ",": [".....", ".....", ".....", ".....", ".##..", "..#..", ".#..."],
    "-": [".....", ".....", ".....", "#####", ".....", ".....", "....."],
    "+": [".....", "..#..", "..#..", "#####", "..#..", "..#..", "....."],
    "/": [".....", "....#", "...#.", "..#..", ".#...", "#....", "....."],
    ":": [".....", ".##..", ".##..", ".....", ".##..", ".##..", "....."],
    "%": ["##...", "##..#", "...#.", "..#..", ".#...", "#..##", "...##"],
    "°": [".##..", "#..#.", "#..#.", ".##..", ".....", ".....", "....."],
    "²": [".##..", "...#.", "..#..", ".###.", ".....", ".....", "....."],
    "(": ["...#.", "..#..", ".#...", ".#...", ".#...", "..#..", "...#."],
    ")": [".#...", "..#..", "...#.", "...#.", "...#.", "..#..", ".#..."],
    "!": ["..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.."],
    "?": [".###.", "#...#", "....#", "...#.", "..#..", ".....", "..#.."],
    "=": [".....", ".....", "#####", ".....", "#####", ".....", "....."],
    "'": ["..#..", "..#..", ".#...", ".....", ".....", ".....", "....."],
    "_": [".....", ".....", ".....", ".....", ".....", ".....", "#####"],
    "<": ["...#.", "..#..", ".#...", "#....", ".#...", "..#..", "...#."],
    ">": [".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#..."],
    "A": [".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"],
    "B": ["####.", "#...#", "#...#", "####.", "#...#", "#...#", "####."],
    "C": [".###.", "#...#", "#....", "#....", "#....", "#...#", ".###."],
    "D": ["###..", "#..#.", "#...#", "#...#", "#...#", "#..#.", "###.."],
    "E": ["#####", "#....", "#....", "####.", "#....", "#....", "#####"],
    "F": ["#####", "#....", "#....", "####.", "#....", "#....", "#...."],
    "G": [".###.", "#...#", "#....", "#.###", "#...#", "#...#", ".####"],
    "H": ["#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"],
    "I": [".###.", "..#..", "..#..", "..#..", "..#..", "..#..", ".###."],
    "J": ["..###", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.."],
    "K": ["#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"],
    "L": ["#....", "#....", "#....", "#....", "#....", "#....", "#####"],
    "M": ["#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"],
    "N": ["#...#", "#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#"],
    "O": [".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
    "P": ["####.", "#...#", "#...#", "####.", "#....", "#....", "#...."],
    "Q": [".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#"],
    "R": ["####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"],
    "S": [".####", "#....", "#....", ".###.", "....#", "....#", "####."],
    "T": ["#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."],
    "U": ["#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
    "V": ["#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.."],
    "W": ["#...#", "#...#", "#...#", "#.#.#", "#.#.#", "#.#.#", ".#.#."],
    "X": ["#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"],
    "Y": ["#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."],
    "Z": ["#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"],
    # Umlaute: volle Buchstabenhöhe, die Punkte sitzen eine Zeile darüber (8 Zeilen, ragen in den Zeilenabstand)
    "Ä": ["#...#", ".###.", "#...#", "#...#", "#####", "#...#", "#...#"],
    "Ö": ["#...#", ".###.", "#...#", "#...#", "#...#", "#...#", ".###."],
    "Ü": ["#...#", ".....", "#...#", "#...#", "#...#", "#...#", ".###."],
}
UMLAUT = {"Ä": "A", "Ö": "O", "Ü": "U"}
for u, base in UMLAUT.items():
    G[u] = [".#.#."] + G[base]
for ch, rows in G.items():
    assert len(rows) in (7, 8) and all(len(r) == 5 for r in rows), ch


NARROW = ".,:"


def embolden(rows):
    """Fett: jeder Punkt wird um einen Punkt nach rechts verdoppelt (6 Spalten breit)."""
    out = []
    for r in rows:
        r6 = r + "."
        out.append("".join("#" if r6[i] == "#" or (i > 0 and r6[i - 1] == "#") else "." for i in range(6)))
    return out


def build(name, pitch, dot, chars, bold=False):
    """pitch = Abstand der Punkte in px, dot = Kantenlänge eines Punkts in px"""
    cols = 6 if bold else 5
    w = (cols - 1) * pitch + dot
    h = 6 * pitch + dot
    adv = (cols + 1) * pitch   # 1 Punkt Abstand zwischen Zeichen
    chars = sorted(set(chars), key=ord)
    bitmaps, dsc = [], []
    idx = 0
    for ch in chars:
        rows = embolden(G[ch]) if bold else G[ch]
        gh = (len(rows) - 1) * pitch + dot
        bits = []
        for y in range(gh):
            for x in range(w):
                cx, cy = x // pitch, y // pitch
                inside = (x % pitch) < dot and (y % pitch) < dot
                bits.append(1 if inside and rows[cy][cx] == "#" else 0)
        while len(bits) % 8:
            bits.append(0)
        data = [int("".join(map(str, bits[i:i + 8])), 2) for i in range(0, len(bits), 8)]
        if ch == " ":
            dsc.append((idx, adv, 0, 0, 0, 0))
            bitmaps.append((ch, []))
            continue
        if ch in NARROW:
            dsc.append((idx, 3 * pitch, w, gh, -pitch, 0))
        else:
            dsc.append((idx, adv, w, gh, 0, 0))
        bitmaps.append((ch, data))
        idx += len(data)
    first = ord(chars[0])
    offsets = [ord(c) - first for c in chars]
    line_h = h + pitch      # ein Punkt Abstand über dem Zeichen (dort sitzen die Umlautpunkte)
    out = [f"""/* Punktmatrix-Schrift {name}: 5 × 7 Punkte, Raster {pitch} px, Punkt {dot} px.
 * Erzeugt mit tools/gen_pixelfont.py – nicht von Hand ändern. */
#ifdef LV_LVGL_H_INCLUDE_SIMPLE
#include "lvgl.h"
#else
#include "lvgl/lvgl.h"
#endif

static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {{"""]
    for ch, data in bitmaps:
        if not data:
            continue
        out.append(f"    /* U+{ord(ch):04X} */")
        for i in range(0, len(data), 16):
            out.append("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + 16]) + ",")
    out.append("    0x00\n};\n")
    out.append("static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {")
    out.append("    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserviert */,")
    for (bi, a, bw, bh, ox, oy), ch in zip(dsc, chars):
        out.append(f"    {{.bitmap_index = {bi}, .adv_w = {a * 16}, .box_w = {bw}, .box_h = {bh}, .ofs_x = {ox}, .ofs_y = {oy}}}, /* U+{ord(ch):04X} */")
    out.append("};\n")
    out.append("static const uint16_t unicode_list_0[] = {" + ", ".join(f"0x{o:x}" for o in offsets) + "};\n")
    out.append(f"""static const lv_font_fmt_txt_cmap_t cmaps[] = {{
    {{.range_start = {first}, .range_length = {offsets[-1] + 1}, .glyph_id_start = 1,
     .unicode_list = unicode_list_0, .glyph_id_ofs_list = NULL, .list_length = {len(offsets)},
     .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY}}
}};

#if LVGL_VERSION_MAJOR == 8
static lv_font_fmt_txt_glyph_cache_t cache;
#endif

static const lv_font_fmt_txt_dsc_t font_dsc = {{
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 1,
    .bpp = 1,
    .kern_classes = 0,
    .bitmap_format = 0,
#if LVGL_VERSION_MAJOR == 8
    .cache = &cache
#endif
}};

const lv_font_t {name} = {{
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,
    .line_height = {line_h},
    .base_line = 0,
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1,
    .underline_thickness = 1,
    .dsc = &font_dsc,
#if LV_VERSION_CHECK(8, 2, 0) || LVGL_VERSION_MAJOR >= 9
    .fallback = NULL,
#endif
    .user_data = NULL,
}};
""")
    return "\n".join(out)


root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "fonts")
ALL = "".join(G.keys())
# Grössen für das runde 2,1"-Display (480 × 480)
#   xs  Skalenwerte, Status       Raster 2, Punkt 2      -> 14 px hoch
#   s   Namen, Einheiten          Raster 3, Punkt 2, fett -> 20 px hoch
#   m   kleine Werte oben/unten   Raster 6, Punkt 5, fett -> 41 px hoch
#   xl  Hauptwert                 Raster 11, Punkt 9, fett -> 75 px hoch
SIZES = (("font_r_xs", 2, 2, False), ("font_r_s", 3, 2, True), ("font_r_m", 6, 5, True), ("font_r_xl", 11, 9, True))
for name, pitch, dot, bold in SIZES:
    path = os.path.join(root, name + ".c")
    open(path, "w", encoding="utf-8").write(build(name, pitch, dot, ALL, bold))
    print("geschrieben:", os.path.normpath(path))
