# SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
# Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#
# Fabrique les données d'essai de la sandbox, dont deux archives PIÉGÉES. Elles sont écrites dans le
# dossier donné (sous build\, jamais versionné) : CLAUDE.md interdit de versionner des archives piégées.
# Seule la bibliothèque standard de Python est utilisée.
#
# Usage : python -I make_data.py <dossier>
import io
import os
import sys
import tarfile
import zipfile


def make_zip(path, entries):
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, data in entries:
            archive.writestr(zipfile.ZipInfo(name), data)


def main():
    if len(sys.argv) != 2:
        sys.exit("usage : make_data.py <dossier>")
    root = os.path.abspath(sys.argv[1])
    archives = os.path.join(root, "archives")
    many = os.path.join(root, "beaucoup")
    os.makedirs(archives, exist_ok=True)
    os.makedirs(many, exist_ok=True)

    make_zip(os.path.join(archives, "photos.zip"), [("photos/a.txt", "bonjour"), ("photos/b.txt", "salut")])
    # Piège 1 : un chemin qui sort du dossier d'extraction.
    make_zip(os.path.join(archives, "piege-chemin.zip"),
             [("ok.txt", "ok"), ("../../Users/Public/zw-piege.bat", "echo piege")])
    # Piège 2 : un nom qui créerait un flux NTFS caché (ADR-0006).
    make_zip(os.path.join(archives, "piege-flux.zip"), [("doc.txt", "visible"), ("doc.txt:secret", "cache")])

    data = b"contenu accentue"
    with tarfile.open(os.path.join(archives, "été 2026.tar.gz"), "w:gz") as archive:
        info = tarfile.TarInfo("dossier/note.txt")
        info.size = len(data)
        archive.addfile(info, io.BytesIO(data))

    # 400 fichiers : la sélection passe par un fichier de liste temporaire.
    for i in range(400):
        with open(os.path.join(many, f"fichier-avec-un-nom-assez-long-{i:03d}.txt"), "w", encoding="ascii") as f:
            f.write(str(i))
    # Message en ASCII : la console Windows n'affiche pas toujours l'UTF-8 de Python.
    print("donnees pretes :", root)


if __name__ == "__main__":
    main()
