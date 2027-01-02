#!/usr/bin/env python3
# Appuie sur des touches de l'écran virtuel (DISPLAY), sans xdotool : passe par libXtst, déjà là avec Xvfb.
# python3 notes/tests/touche.py Up 2.0      -> tient la flèche du haut 2 secondes
# python3 notes/tests/touche.py w 1.5 Right 0.5
# python3 notes/tests/touche.py clic 512 423   -> clic gauche à ce point de l'écran (jeu en fenêtre : octet 72 de CONFIG.DAT à 0)
import ctypes, sys, time
x11 = ctypes.cdll.LoadLibrary("libX11.so.6")
xtst = ctypes.cdll.LoadLibrary("libXtst.so.6")
x11.XOpenDisplay.restype = ctypes.c_void_p
x11.XStringToKeysym.restype = ctypes.c_ulong
x11.XKeysymToKeycode.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
xtst.XTestFakeKeyEvent.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_int, ctypes.c_ulong]
x11.XFlush.argtypes = [ctypes.c_void_p]
affichage = x11.XOpenDisplay(None)
if not affichage:
    sys.exit("pas d'ecran (DISPLAY)")
xtst.XTestFakeMotionEvent.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_ulong]
xtst.XTestFakeButtonEvent.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_int, ctypes.c_ulong]
arguments = sys.argv[1:]
if arguments and arguments[0] == "clic":
    xtst.XTestFakeMotionEvent(affichage, -1, int(arguments[1]), int(arguments[2]), 0)
    x11.XFlush(affichage)
    time.sleep(0.2)
    xtst.XTestFakeButtonEvent(affichage, 1, 1, 0)
    x11.XFlush(affichage)
    time.sleep(0.12)
    xtst.XTestFakeButtonEvent(affichage, 1, 0, 0)
    x11.XFlush(affichage)
    time.sleep(0.2)
    arguments = []
for i in range(0, len(arguments) - 1, 2):
    code = x11.XKeysymToKeycode(affichage, x11.XStringToKeysym(arguments[i].encode()))
    xtst.XTestFakeKeyEvent(affichage, code, 1, 0)
    x11.XFlush(affichage)
    time.sleep(float(arguments[i + 1]))
    xtst.XTestFakeKeyEvent(affichage, code, 0, 0)
    x11.XFlush(affichage)
    time.sleep(0.1)
