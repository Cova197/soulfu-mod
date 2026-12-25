#!/usr/bin/env python3
"""Contrôles rapides du projet, sans lancer le jeu.  Depuis la racine du dépôt :  python3 notes/tests/verifier.py

 1. Les octets de CONFIG.DAT ont le même nom et le même numéro dans source/soulfu.h et datadir/DEFINE.TXT,
    et deux noms ne partagent jamais le même octet.
 2. Chaque option de jeu de la liste OPTIONS a bien sa case dans Options 2 (une case oubliée = option perdue).
 3. Aucun script ni fichier C ne lit ces octets avec un numéro écrit en dur.
 4. Le moteur ne lit les options que par source/options.c.
"""
import glob, re, sys

OPTIONS = ("VSYNC SHOW_FPS SMOOTH_MOTION MOUSE_CAMERA NEW_EYES ACTION_BAR HUNGER_BAR ENEMY_HEALTH MINIMAP MUTE_BACKGROUND "
           "HIT_IMPACT AIM_ASSIST RANGED_AIM ATTACK_CANCEL ATTACK_BUFFER ATTACK_COMBO SPRINT SPLIT_SCREEN ITEM_SHARE GRAB_THROW").split()
# Scripts d'origine laissés intacts (demande de l'auteur) ou outils de développement
INTACTS = {"WMAIN.SRC", "WSPLASH.SRC", "WMONEY.SRC", "WEMACS.SRC", "WTOOLS.SRC", "LANGUAGE.SRC", "WBUBBLE.SRC", "WFADER.SRC"}
errors = []


def read(path):
    return open(path, "rb").read().decode("latin-1")


def names(path):
    return {n: int(v) for n, v in re.findall(r"^#define CFG_(\w+)\s+(\d+)", read(path), re.M)}


engine, scripts = names("source/soulfu.h"), names("datadir/DEFINE.TXT")
for name in sorted(set(engine) | set(scripts)):
    if engine.get(name) != scripts.get(name):
        errors.append(f"CFG_{name} : {engine.get(name)} dans soulfu.h, {scripts.get(name)} dans DEFINE.TXT")
seen = {}
for name, value in engine.items():
    if value in seen:
        errors.append(f"CFG_{name} et CFG_{seen[value]} utilisent le même octet {value}")
    seen[value] = name

page = read("datadir/WSETTING.SRC")
for name in OPTIONS:
    if name not in engine:
        errors.append(f"CFG_{name} n'existe plus")
    if not re.search(rf"OptionBox\([^\n]*CFG_{name}\b", page):
        errors.append(f"Options 2 : pas de case pour CFG_{name}")

for path in glob.glob("datadir/*.SRC"):
    if path.split("/")[-1] in INTACTS:
        continue
    for number, line in enumerate(read(path).split("\n"), 1):
        found = re.search(r'File(?:Read|Write)Byte\((?:file|"FILE:CONFIG\.DAT"), (\d+)[,)]', line)
        if found and int(found[1]) in seen:
            errors.append(f"{path}:{number} : octet {found[1]} en dur, écrire CFG_{seen[int(found[1])]}")
for path in glob.glob("source/*.c"):
    if path.endswith(("options.c", "soulfu.c")):
        continue
    if 'sdf_find_filetype("CONFIG"' in read(path):
        errors.append(f"{path} : lit CONFIG.DAT directement, passer par option_is_on() ou config_byte()")

print("\n".join(errors) if errors else f"OK : {len(engine)} octets nommés, {len(OPTIONS)} options avec leur case")
sys.exit(1 if errors else 0)
