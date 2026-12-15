from PIL import Image, ImageFont, ImageDraw

# --- PARAMÈTRES ---
TTF_PATH = "/usr/share/fonts/truetype/terminus/TerminusTTF-4.46.0.ttf"
FONT_SIZE = 12      # Taille native 10x18 (traits de 2 px d'épaisseur)
CHAR_W = 6         # Largeur exacte en taille 18
CHAR_H = 12         # Hauteur exacte en taille 18
PREFIX = "FONT_TERM"
OUTPUT_H = "FontTerminusLargeATB.h"

COLS = 16
ROWS = 14           # 16 * 14 = 224 caractères (codes 32 à 255)

CELL_W = CHAR_W + 1
ROW_H = CHAR_H + 1

IMG_W = 1 + COLS * CELL_W
IMG_H = ROWS * ROW_H

font = ImageFont.truetype(TTF_PATH, FONT_SIZE)
atlas = Image.new("L", (IMG_W, IMG_H), 0)
draw = ImageDraw.Draw(atlas)

for r in range(ROWS):
    y_top = r * ROW_H
    y_sep = y_top + CHAR_H  # Ligne de séparation EN DESSOUS des lettres

    # 1. Règle verticale sur x = 0 : 255 sur toute la hauteur CHAR_H, puis 0 sur y_sep
    for y in range(y_top, y_sep):
        atlas.putpixel((0, y), 255)
    atlas.putpixel((0, y_sep), 0)

    # 2. Dessin des 16 caractères de la rangée
    for c in range(COLS):
        idx = r * COLS + c
        code = 32 + idx
        x0 = 1 + c * CELL_W
        x1 = x0 + CHAR_W

        # Règle horizontale sur la ligne y_sep
        for x in range(x0, x1):
            atlas.putpixel((x, y_sep), 255)
        atlas.putpixel((x1, y_sep), 0)

        # Dessiner le glyphe (y_top .. y_sep-1)
        if not (127 <= code <= 159):
            ch = chr(code)
            draw.text((x0, y_top), ch, font=font, fill=255)

# Écriture brute (1 octet par pixel, sans compression RLE)
pixels = list(atlas.getdata())

with open(OUTPUT_H, "w", encoding="utf-8") as f:
    f.write(f"#ifndef {PREFIX}_H\n#define {PREFIX}_H\n\n")
    f.write(f"// Généré depuis {TTF_PATH} ({CHAR_W}x{CHAR_H}, 32..255, brut)\n")
    f.write(f"const int {PREFIX}_BM_W = {IMG_W};\n")
    f.write(f"const int {PREFIX}_BM_H = {IMG_H};\n")
    f.write(f"static const unsigned char s_{PREFIX}[] = {{\n")

    line = "    "
    for p in pixels:
        entry = f"0x{p:02X}, "
        if len(line) + len(entry) > 78:
            f.write(line + "\n")
            line = "    " + entry
        else:
            line += entry
    if line.strip():
        f.write(line + "\n")

    f.write("};\n\n#endif\n")

print(f"Généré '{OUTPUT_H}' ({IMG_W}x{IMG_H} = {len(pixels)} octets)")

