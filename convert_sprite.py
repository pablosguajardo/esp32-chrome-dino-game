from PIL import Image

# ===============================================
# EXTRAER SOLO UNA REGION DEL SPRITE SHEET
# (Para generar sprites individuales optimizados)
# ===============================================

# ✅ Usamos directamente el sprite sheet 1x real
# gamedino_ch.png (1233x100)

# ✅ Abrimos como RGBA para detectar transparencia real
img = Image.open("gamedino_ch.png").convert("RGBA")
w, h = img.size
print("Sprite sheet 1x size:", w, "x", h)

# Coordenadas oficiales reales del PNG chico
# Primer frame run:
# Left: 848
# Top: 2
# Width: 44
# Height: 47

# ==========================================================
# GENERAR DINO RUN 1 Y RUN 2 (VALIDADOS POR VOS)
# ==========================================================

def export_dino(name, x, y, w, h):

    print("Generando:", name)

    data = []
    for yy in range(h):
        for xx in range(w):
            r, g, b, a = img.getpixel((x + xx, y + yy))
            # ✅ Transparencia real + fondo blanco del sprite sheet
            if a == 0 or (r > 240 and g > 240 and b > 240):
                rgb565 = 0xF81F
            else:
                rgb565 = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            data.append(rgb565)

    filename = name + ".h"

    with open(filename, "w", encoding="utf-8") as f:
        macro = name.upper()
        f.write(f"#ifndef {macro}_H\n")
        f.write(f"#define {macro}_H\n\n")
        f.write("#include <stdint.h>\n")
        f.write("#include <pgmspace.h>\n\n")
        f.write(f"#define {macro}_W {w}\n")
        f.write(f"#define {macro}_H {h}\n\n")
        f.write(f"const uint16_t {name}[{macro}_W * {macro}_H] PROGMEM = {{\n")

        for i, val in enumerate(data):
            if i % 12 == 0:
                f.write("  ")
            f.write(f"0x{val:04X}")
            if i != len(data) - 1:
                f.write(",")
            if i % 12 == 11:
                f.write("\n")
            else:
                f.write(" ")

        f.write("\n};\n\n#endif\n")

# ✅ EXACTAMENTE tus coordenadas confirmadas
export_dino("dino_run1", 848, 2, 44, 47)
export_dino("dino_run2", 936, 2, 44, 47)

# ✅ Tercer frame animación caminar (confirmado por vos)
# Left: 980
# Top: 2
# Width: 44
# Height: 47
export_dino("dino_run3", 980, 2, 44, 47)

# Left: 1112
# Top: 19
# Width: 59
# Height: 30
export_dino("dino_crouch1", 1112, 19, 59, 30)
export_dino("dino_crouch2", 1171, 19, 59, 30)




# ✅ Dino muerto
# Left: 1024
# Top: 2
# Width: 44
# Height: 47
export_dino("dino_dead", 1024, 2, 44, 47)

# ==========================================================
# GENERADOR AUTOMÁTICO DE 12 CACTUS (6 chicos + 6 grandes)
# ==========================================================

def export_sprite(name, x, y, w, h):

    print("Generando:", name, w, "x", h)

    data = []
    for yy in range(h):
        for xx in range(w):
            r, g, b, a = img.getpixel((x + xx, y + yy))
            if a == 0 or (r > 240 and g > 240 and b > 240):
                rgb565 = 0xF81F
            else:
                rgb565 = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            data.append(rgb565)

    filename = name + ".h"

    with open(filename, "w", encoding="utf-8") as f:
        macro = name.upper()
        f.write(f"#ifndef {macro}_H\n")
        f.write(f"#define {macro}_H\n\n")
        f.write("#include <stdint.h>\n")
        f.write("#include <pgmspace.h>\n\n")
        f.write(f"#define {macro}_W {w}\n")
        f.write(f"#define {macro}_H {h}\n\n")
        f.write(f"const uint16_t {name}[{macro}_W * {macro}_H] PROGMEM = {{\n")

        for i, val in enumerate(data):
            if i % 12 == 0:
                f.write("  ")
            f.write(f"0x{val:04X}")
            if i != len(data) - 1:
                f.write(",")
            if i % 12 == 11:
                f.write("\n")
            else:
                f.write(" ")

        f.write("\n};\n\n#endif\n")

# -------- CACTUS CHICOS (y=2, h=35) --------
small_y = 2
small_h = 35
small_coords = [
    (228,17),(245,17),(262,17),
    (279,17),(296,17),(313,17)
]

for i,(x,w) in enumerate(small_coords):
    export_sprite(f"cactus_small_{i+1}", x, small_y, w, small_h)

# -------- CACTUS GRANDES (CORRECCIÓN DEFINITIVA SEGÚN TU PNG) --------
# Confirmado:
# cactus_big_1 → 332,2  24x50
# cactus_big_2 → 357,2  24x50
#
# Patrón observado: separación horizontal de 25px
# Todos con width 24 y height 50

big_y = 2
big_h = 50

big_coords = [
    (332, 24),  # cactus_big_1
    (357, 24),  # cactus_big_2
    (382, 24),  # cactus_big_3
    (407, 24),  # cactus_big_4
    (431, 51)   # cactus_big_5 (doble cactus real)
]

for i,(x,w) in enumerate(big_coords):
    export_sprite(f"cactus_big_{i+1}", x, big_y, w, big_h)

# ==========================================================
# GENERAR PTERODÁCTILO (LDPI)
# Left: 134
# Top: 6
# Width: 46
# Height: 36
# ==========================================================

# ✅ PTERODÁCTILO FRAME 1
export_sprite("ptero_1", 134, 6, 46, 36)

# ✅ PTERODÁCTILO FRAME 2 (pegado al primero)
# Left: 180 (134 + 46)
# Top: 6
# Width: 46
# Height: 36
export_sprite("ptero_2", 180, 6, 46, 36)

# ==========================================================
# GENERAR NUBE REAL (LDPI)
# ==========================================================

export_sprite("cloud_1", 85, 2, 48, 14)

# ==========================================================
# GENERAR SUELO REAL (LDPI)
# Coordenadas oficiales:
# x=2, y=54, w=1200, h=12
# ==========================================================

export_sprite("ground_strip", 2, 54, 1200, 12)

print("✅ 11 cactus (6 chicos + 5 grandes) + nube + suelo generados correctamente")
