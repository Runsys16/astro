import sys
from PIL import Image, ImageFont, ImageDraw

# --- PARAMÈTRES À AJUSTER SELON VOS BESOINS ---
TTF_PATH = "/usr/share/fonts/truetype/terminus/TerminusTTF-4.49.2.ttf" # Chemin vers le .ttf
TTF_PATH = "/usr/share/fonts/truetype/terminus/TerminusTTF-4.46.0.ttf"
FONT_SIZE = 12          # Taille demandée à FreeType
CHAR_W = 6              # Largeur fixe d'un caractère en pixels (<= 8 pour 1 octet/ligne)
CHAR_H = 12             # Hauteur fixe d'un caractère en pixels
ARRAY_NAME = "font_terminus_8x14"
OUTPUT_H = "FontTerminus.h"

font = ImageFont.truetype(TTF_PATH, FONT_SIZE)

with open(OUTPUT_H, "w", encoding="utf-8") as f:
    f.write(f"#ifndef {ARRAY_NAME.upper()}_H\n")
    f.write(f"#define {ARRAY_NAME.upper()}_H\n\n")
    f.write(f"// Police générée depuis {TTF_PATH} ({CHAR_W}x{CHAR_H}, ISO-8859-1 0..255)\n")
    f.write(f"const int {ARRAY_NAME}_width = {CHAR_W};\n")
    f.write(f"const int {ARRAY_NAME}_height = {CHAR_H};\n\n")
    f.write(f"const unsigned char {ARRAY_NAME}[256][{CHAR_H}] = {{\n")

    for code in range(256):
        # Créer une image monochrome (1 bit) noire
        img = Image.new("1", (CHAR_W, CHAR_H), 0)
        draw = ImageDraw.Draw(img)

        # Les codes 32..255 en Latin-1 correspondent exactement aux codepoints Unicode 32..255
        if code >= 32 and not (127 <= code <= 159):
            ch = chr(code)
            # Dessiner le caractère sans anti-aliasing
            draw.text((0, 0), ch, font=font, fill=1)

        # Convertir chaque ligne en 1 octet (bit de poids fort = pixel de gauche)
        row_bytes = []
        for y in range(CHAR_H):
            byte_val = 0
            for x in range(CHAR_W):
                if img.getpixel((x, y)):
                    byte_val |= (1 << (7 - x))
            row_bytes.append(f"0x{byte_val:02X}")

        # Commentaire lisible dans le .h
        label = chr(code) if (32 <= code <= 126 or code >= 160) else "."
        if label in ["\\", "'"]:
            label = " "
        f.write(f"    {{ {', '.join(row_bytes)} }}, // {code:3d} (0x{code:02X}) '{label}'\n")

    f.write("};\n\n#endif\n")

print(f"Fichier '{OUTPUT_H}' généré avec succès !")

