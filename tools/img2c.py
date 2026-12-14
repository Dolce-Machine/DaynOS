#!/usr/bin/env python3
"""Convertit une image (PNG, JPEG...) en tableau C de pixels RGB pour le noyau.

L'image est recadrée sur son contenu (les bords quasi noirs sont retirés), redimensionnée
à la largeur demandée, et les pixels presque noirs sont forcés à 0 pour se fondre
dans le fond de la console.

Usage : python3 tools/img2c.py assets/daynos.jpg 600 > logo.c
Dépendance : Pillow (sudo apt install python3-pil)
"""
import sys

from PIL import Image

SEUIL_NOIR = 16  # composantes toutes sous ce seuil -> considéré comme fond noir


def main(chemin, largeur):
    img = Image.open(chemin).convert("RGB")

    # Recadrage : boîte englobant les pixels nettement non noirs, avec une marge
    masque = img.convert("L").point(lambda v: 255 if v > SEUIL_NOIR * 2 else 0)
    boite = masque.getbbox()
    if boite:
        marge = 8
        boite = (max(boite[0] - marge, 0), max(boite[1] - marge, 0),
                 min(boite[2] + marge, img.width), min(boite[3] + marge, img.height))
        img = img.crop(boite)

    hauteur = round(img.height * largeur / img.width)
    img = img.resize((largeur, hauteur), Image.LANCZOS)

    brut = img.tobytes()  # R, V, B, R, V, B...
    octets = []
    for i in range(0, len(brut), 3):
        r, g, b = brut[i], brut[i + 1], brut[i + 2]
        if r < SEUIL_NOIR and g < SEUIL_NOIR and b < SEUIL_NOIR:
            r = g = b = 0  # supprime le bruit JPEG du fond
        octets += (r, g, b)

    print("// Généré par tools/img2c.py depuis %s : ne pas modifier à la main." % chemin)
    print('#include "logo.h"\n')
    print("const int logo_largeur = %d;" % largeur)
    print("const int logo_hauteur = %d;\n" % hauteur)
    print("// Pixels ligne par ligne, 3 octets par pixel (rouge, vert, bleu)")
    print("const uint8_t logo_pixels[%d] = {" % len(octets))
    ligne = largeur * 3
    for i in range(0, len(octets), ligne):
        print("    " + ",".join(str(v) for v in octets[i:i + ligne]) + ",")
    print("};")


if __name__ == "__main__":
    main(sys.argv[1], int(sys.argv[2]))
