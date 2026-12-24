"""Low ring and holder that put a round display in place of the dial of a T65 phone.

Usage:  python3 t65_ring.py ring|houder|pasrand|alles [koepel|band] [usb-boven|usb-onder] [achter|verzonken|bovenop] > x.json
        solidcraft run x.json --out x.step --out x.3mf
The published ring and holder use:  koepel usb-boven verzonken
Axes: XY = front plane, +Y = up, +Z = towards the user, z = 0 = the LUGS of the bracket. All sizes in mm.
Origin of a value: [GEMETEN] measured on the phone, [FABRIKANT] manufacturer drawing, [FOTO]/[VIDEO] read from
a picture, [EERDER PROJECT] earlier project, [KEUZE] design choice, [SCHATTING] estimate.
Names and comments are in Dutch; README.md in this folder has a glossary.
"""
import json, math, sys
DEEL = sys.argv[1] if len(sys.argv) > 1 else "alles"
VORM = sys.argv[2] if len(sys.argv) > 2 else "koepel"   # gekozen: koepel
USB = sys.argv[3] if len(sys.argv) > 3 else "usb-boven"
STAND = sys.argv[4] if len(sys.argv) > 4 else "achter"   # scherm achter de rand, verzonken in de ring of bovenop de ring

# ---------- HOOGTE ----------
# [KEUZE] hoogtes boven de oren (bovenkant kraag = 6; de pasring was 14, de oude kiesschijf 23)
# koepel: hoogste punt bij het scherm, loopt bol af naar buiten. band: hoogste punt midden op de ring.
TOP        = {"koepel": 11.0, "band": 9.5}[VORM]   # rand bij het scherm; het glas ligt hier 1,7 onder
RAND_H     = 8.0                                   # buitenrand
BAND_TOP, BAND_R = 11.3, 33.5                      # alleen voor "band"

# ---------- TELEFOON ----------
KRAAG_BI   = 82.6   # [GEMETEN]
KRAAG_BU   = 85.6   # [GEMETEN]
KRAAG_H    = 6.0    # [GEMETEN] bovenkant kraag boven de oren
OOR_HART   = 70.0   # [GEMETEN]
OOR_HOEK   = 150.0  # [FOTO] het andere oor zit ertegenover
OOR_BINNEN = 30.5   # [FOTO] zo ver steken de oren naar binnen (straal)
PLAAT_BI   = 75.0   # [FOTO] gat in de bracketplaat

# ---------- SCHERMBOARD [FABRIKANT], hoogtes [GEMETEN] op het echte scherm ----------
GLAS_D, GLAS_DIK, PRINT_D = 48.96, 1.1, 46.0   # GLAS_DIK = uitstekende glasrand; eronder zit het smallere schermpaneel; GLAS_D nagemeten: 48,9
TOT_BUS    = [10.96, 11.16, 11.12]   # voorkant glas tot kop M2-busje, zelfde volgorde als BUSSEN (tekening: 10,40)
DIKKER     = sum(TOT_BUS)/3-10.40    # zoveel dikker dan de tekening; schuift ook print en stekkers op
TOT_PRINT  = 6.90+DIKKER
BUSSEN     = [(0.0, 20.5), (-13.75, -14.7), (13.75, -14.7)]  # van achteren gezien, USB-C rechts
USB_R      = 23.8
HEADER_Y   = -18.68
HEADER_TOT = 12.4+DIKKER   # [FOTO] voorkant glas tot kop pinheader, uit de maattekening afgemeten
STEKKER_TOT = 11.8+DIKKER  # [FOTO] idem, witte stekkers

# ---------- STAND ----------
KWARTSLAG  = -90.0  # - = rechtsom, van voren gezien
CHIP_BOVEN = {"usb-boven": 0.0, "usb-onder": 180.0}[USB]   # usb-boven bevestigd op het echte scherm

# ---------- VORM ----------
SPEL_KRAAG = 0.3
ACHTER     = 0.2    # achterkant ring boven de oren: de ring draagt op de kraagrand, de schroeven trekken hem aan
RING_D     = 84.0   # zichtbare rand boven de kraag, getest met de pasring
GLAS_DIEP, LUCHT, GLAS_SPEL, VENSTER_D = 1.5, 0.2, 0.4, 47.8
KUIL_N, KUIL_STAP, KUIL_START = 10, 25.7, 60.0
KUIL_D, KUIL_R, KUIL_DIEP = 13.0, 32.6, 1.6
RAND_R     = 0.5
# alleen verzonken: glas van voren in een ondiepe rand; het board gaat door het gat eronder
VERZINK, NEST_SPEL = 0.2, 0.3
KIER       = 0.1    # verzonken en bovenop: lucht onder de glasrand, zodat de zuiltjes dragen en niet het glas
SOKKEL_D   = 7.6    # bovenop: dikke voet om de verzonken M2-koppen, anders blijft er 0,2 mm wand over
FLEX_HOEKEN, FLEX_BOOG = (180.0, 0.0), 54.0   # [VIDEO] alleen verzonken: hier zitten de twee flexkabels (kant van de pinnen en van de witte stekkers); randje onder het glas weg, 54 graden = 22 mm breed
BUS_D      = 4.2                   # gat voor smeltbus M3x4x5 (4 lang, 5 dik)
BUS_OOR, BUS_KOM = 7.0, 4.8        # gatdiepte bij de oren en bij de houder, ruimte voor de punt van M3x8
OOG_D, OOG_DIK = 8.6, 4.0          # schroefogen van de houder; onder de kop blijft 4 mm staan
SCHROEF_R, SCHROEF_HOEKEN = 32.0, [72.85, 227.05, 0.0]  # tussen de kuiltjes; expres ongelijk verdeeld: past maar op een manier
KOM_RI, KOM_WAND = 25.3, 2.2
ZUIL_H, VLOER = 3.0, 2.4
HEADER_B   = 20.8
TREK, TREK_MAAT = [(4.8, -11.5), (9.4, -11.5)], (1.8, 3.2)

cmds = []
def c(cmd, **p): cmds.append({"command": cmd, "params": p})
def pol(r, a): a = math.radians(a); return [round(r*math.cos(a), 4), round(r*math.sin(a), 4)]
HK = KWARTSLAG + CHIP_BOVEN; HOEK = math.radians(HK)
def voor(x, y): x = -x; return (round(x*math.cos(HOEK)-y*math.sin(HOEK), 4), round(x*math.sin(HOEK)+y*math.cos(HOEK), 4))
def cil(d, z0, z1, x, y, op, naam, wie):
    p = dict(diameter=d, height=round(z1-z0, 4), base=[x, y, round(z0, 4)], axis="Z", operation=op, name=naam)
    p.update({"body_name": wie} if op == "new" else {"targets": [wie]}); c("solid.cylinder", **p)
def blok(x, y, a, lx, ly, z0, z1, op, naam, wie):
    c("sketch.create", plane={"origin": [x, y, round(z0, 4)], "x_dir": pol(1, a)+[0], "y_dir": pol(1, a+90)+[0]}, name=naam+"Sk")
    c("sketch.rectangle.two_point", p0=[-lx/2, -ly/2], p1=[lx/2, ly/2]); c("sketch.finish")
    p = dict(sketch=naam+"Sk", distance=round(z1-z0, 4), operation=op, name=naam)
    p.update({"body_name": wie} if op == "new" else {"targets": [wie]}); c("solid.extrude", **p)
AS = {"origin": [0, 0, 0], "dir": [0, 0, 1]}
VLAK = {"origin": [0, 0, 0], "x_dir": [1, 0, 0], "y_dir": [0, 0, 1]}
def draaivorm(pts, naam):
    c("sketch.create", plane=VLAK, name=naam+"Pr"); c("sketch.line", points=pts+[pts[0]]); c("sketch.finish")
    c("solid.revolve", sketch=naam+"Pr", axis=AS, angle=360, name=naam, body_name=naam)

ZG  = {"achter": TOP-GLAS_DIEP-LUCHT, "verzonken": TOP-VERZINK, "bovenop": TOP+GLAS_DIK+KIER}[STAND]
ZBS = [ZG-t for t in TOT_BUS]; ZB = min(ZBS)   # bovenkant van elk zuiltje, en de laagste
ZV = min(ZB-ZUIL_H, -2.6);  ZVO = ZV-VLOER
RU, RI = RING_D/2, KRAAG_BI/2-SPEL_KRAAG
RV, RK = VENSTER_D/2, GLAS_D/2+GLAS_SPEL
ZS  = KRAAG_H-SPEL_KRAAG   # schuine kant raakt precies de binnenrand van de kraag en centreert de ring
OREN = [pol(OOR_HART/2, OOR_HOEK), pol(OOR_HART/2, OOR_HOEK-180)]
SCHROEVEN = [pol(SCHROEF_R, a) for a in SCHROEF_HOEKEN]
KLEUR = []
LIP0 = TOP-GLAS_DIEP-.25; LIP1 = LIP0+RK-RV   # rand over het glas, van onderen 45 graden: geen support nodig
RN = GLAS_D/2+NEST_SPEL; ZN = ZG-GLAS_DIK-KIER   # rand en bodem van de verzonken plek
# verzonken: doorgang onder het glas met precies de vorm van ring A/C, want daar past het echte scherm doorheen; de bodem loopt rondom door, dus geen doorkijk
NEST_GAT = [[RK, ACHTER], [RK, LIP0-TOP+ZN], [RV, LIP1-TOP+ZN], [RV, LIP1+.45-TOP+ZN], [RV+.3, ZN], [RN, ZN]]
R0 = (RN if STAND == "verzonken" else RV)+.9   # hier begint de bolling
def cirkel(a, b, m):                 # middelpunt van de cirkel door drie punten
    (x1, y1), (x2, y2), (x3, y3) = a, b, m
    d = 2*(x1*(y2-y3)+x2*(y3-y1)+x3*(y1-y2)); s1, s2, s3 = x1*x1+y1*y1, x2*x2+y2*y2, x3*x3+y3*y3
    return (s1*(y2-y3)+s2*(y3-y1)+s3*(y1-y2))/d, (s1*(x3-x2)+s2*(x1-x3)+s3*(x2-x1))/d
if VORM == "koepel":
    dx, dy = RU-R0, TOP-RAND_H; BM = (R0, TOP-(dx*dx+dy*dy)/(2*dy))
else: BM = cirkel((R0, TOP), (RU, RAND_H), (BAND_R, BAND_TOP))
BR = math.hypot(RU-BM[0], RAND_H-BM[1])
def bol(r): return BM[1]+math.sqrt(BR*BR-(r-BM[0])**2)   # hoogte van het oppervlak op straal r

if DEEL == "pasrand":             # klein proefringetje: past het glas in de verzonken rand?
    draaivorm(NEST_GAT+[[RN, TOP-.35], [RN+.3, TOP-.05], [RN+.6, TOP], [28, TOP], [28, ACHTER]], "Pasrand")
    KLEUR.append(("Pasrand", "#1B1C1D"))

if DEEL in ("ring", "alles"):     # print met de vlakke achterkant op het bed
    c("sketch.create", plane=VLAK, name="RingPr")
    if STAND == "verzonken": voorkant, gat = [[RN, ZN], [RN, TOP-.35], [RN+.3, TOP-.05], [R0, TOP]], NEST_GAT
    else: voorkant, gat = [[RV, LIP1], [RV, LIP1+.45], [RV+.3, TOP-.1], [R0, TOP]], [[RK, ACHTER], [RK, LIP0], [RV, LIP1]]
    c("sketch.line", points=voorkant)
    c("sketch.arc.center_point", center=list(BM), start=[RU, RAND_H], end=[R0, TOP])
    c("sketch.line", points=[[RU, RAND_H], [RU, ZS+RU-RI], [RI, ZS], [RI, ACHTER]]+gat)
    c("sketch.finish"); c("solid.revolve", sketch="RingPr", axis=AS, angle=360, name="Ring", body_name="Ring")
    c("solid.fillet", body="Ring", edges=[[RU, 0, RAND_H]], radius=RAND_R, name="Rand")
    RB = ((KUIL_D/2)**2+KUIL_DIEP**2)/(2*KUIL_DIEP); B = RB-KUIL_DIEP
    for i in range(KUIL_N):
        x, y = pol(KUIL_R, KUIL_START+i*KUIL_STAP)
        z = bol(KUIL_R); nr, nz = (KUIL_R-BM[0])/BR, (z-BM[1])/BR; h = math.radians(KUIL_START+i*KUIL_STAP); ux, uy = math.cos(h), math.sin(h)   # haaks op de bolling
        x, y = KUIL_R*ux, KUIL_R*uy
        N, T = [ux*nr, uy*nr, nz], [ux*nz, uy*nz, -nr]
        c("sketch.create", plane={"origin": [x, y, z], "x_dir": T, "y_dir": N}, name=f"KuilSk{i}")
        c("sketch.line", points=[[0, B-RB], [0, B], [RB, B]])
        c("sketch.arc.center_point", center=[0, B], start=[0, B-RB], end=[RB, B]); c("sketch.finish")
        c("solid.revolve", sketch=f"KuilSk{i}", axis={"origin": [x, y, z], "dir": N}, angle=360, operation="cut", targets=["Ring"], name=f"Kuil{i}")
    for i, (x, y) in enumerate(OREN+SCHROEVEN): cil(BUS_D, -1, ACHTER+(BUS_OOR if i < 2 else BUS_KOM), x, y, "cut", f"Bus{i}", "Ring")
    if STAND == "verzonken":   # flexkabels: randje onder het glas weg, tot gelijk met de wand eronder
        for i, h in enumerate(FLEX_HOEKEN):
            c("sketch.create", plane={"origin": [0, 0, 0], "x_dir": pol(1, h+FLEX_BOOG/2)+[0], "y_dir": [0, 0, 1]}, name=f"FlexPr{i}")   # de draaiing loopt met de klok mee
            c("sketch.line", points=[[23, ZN-3], [RK, ZN-3], [RK, ZN], [RN, ZN], [RN, ZN+.1], [23, ZN+.1], [23, ZN-3]]); c("sketch.finish")
            c("solid.revolve", sketch=f"FlexPr{i}", axis=AS, angle=FLEX_BOOG, operation="cut", targets=["Ring"], name=f"Flex{i}")
    KLEUR.append(("Ring", "#1B1C1D"))

if DEEL in ("houder", "alles"):   # print met de vloer op het bed, zonder support
    RO = KOM_RI+KOM_WAND
    draaivorm([[0, ZVO], [RO, ZVO], [RO, ACHTER], [KOM_RI, ACHTER], [KOM_RI, ZV], [0, ZV]], "Houder")
    for i, (bx, by) in enumerate(BUSSEN):
        x, y = voor(bx, by); ZB = ZBS[i]
        if ZB-3 > ZV+.01: cil(SOKKEL_D, ZVO+1, ZB-1.9, x, y, "join", f"Sokkel{i}", "Houder")
        cil(5.0, ZVO+1, ZB, x, y, "join", f"Zuil{i}", "Houder")
        cil(2.4, ZVO-1, ZB+1, x, y, "cut", f"M2gat{i}", "Houder")
        cil(4.6, ZVO-1, ZB-3, x, y, "cut", f"M2kop{i}", "Houder")          # M2x5 of M2x6
    for i, (x, y) in enumerate(SCHROEVEN):
        a = SCHROEF_HOEKEN[i]; r0 = KOM_RI+1
        blok(*pol((r0+SCHROEF_R)/2, a), a, SCHROEF_R-r0, OOG_D, ZVO, ACHTER, "join", f"Arm{i}", "Houder")
        cil(OOG_D, ZVO, ACHTER, x, y, "join", f"Oog{i}", "Houder")
        cil(3.4, ZVO-1, 1, x, y, "cut", f"M3gat{i}", "Houder")
        cil(6.4, ZVO-1, ACHTER-OOG_DIK, x, y, "cut", f"M3kop{i}", "Houder")
    blok(*voor(0, HEADER_Y), HK, HEADER_B, 6, ZVO-1, max(ZV, min(ZBS)-1.5)+.5, "cut", "HeaderGat", "Houder")
    for i, (bx, by) in enumerate(TREK): blok(*voor(bx, by), HK, *TREK_MAAT, ZVO-1, ZV+.5, "cut", f"Trek{i}", "Houder")
    KLEUR.append(("Houder", "#5F7370"))

if DEEL == "alles":   # passtukken, niet printen
    cil(GLAS_D, ZG-GLAS_DIK, ZG, 0, 0, "new", "Glas", "Glas")
    cil(PRINT_D, ZG-TOT_PRINT, ZG-GLAS_DIK, 0, 0, "new", "Board", "Board")
    for i, (bx, by) in enumerate(BUSSEN): cil(3.2, ZBS[i], ZG-TOT_PRINT, *voor(bx, by), "join", f"Bus_{i}", "Board")
    zp = ZG-TOT_PRINT
    blok(*voor(USB_R-3.7, 0), HK, 7.4, 9.0, zp-3.2, zp, "new", "USB", "USB")
    blok(*voor(0, HEADER_Y), HK, 20.4, 2.5, ZG-HEADER_TOT, zp, "new", "Header", "Header")
    for i, sx in enumerate((-6.4, 6.4)): blok(*voor(sx, 17.4), HK, 8.4, 5.0, ZG-STEKKER_TOT, zp, "new", f"Stekker{i}", f"Stekker{i}")
    draaivorm([[PLAAT_BI/2, -1.5], [KRAAG_BU/2, -1.5], [KRAAG_BU/2, KRAAG_H], [KRAAG_BI/2, KRAAG_H], [KRAAG_BI/2, 0], [PLAAT_BI/2, 0]], "Bracket")
    for i, a in enumerate((OOR_HOEK, OOR_HOEK-180)):
        blok(*pol((OOR_BINNEN+38.5)/2, a), a, 38.5-OOR_BINNEN, 10, -1.5, 0, "join", f"Oor{i}", "Bracket")
        cil(3.4, -3, 1, *OREN[i], "cut", f"Sleuf{i}", "Bracket")
    KLEUR += [("Glas", "#08090A"), ("Board", "#2456A8"), ("USB", "#C8CCD0"), ("Header", "#303030"), ("Bracket", "#DDE3E8")]

c("browser.visibility", folder="sketches", visible=False)
for b, k in KLEUR: c("appearance.assign", bodies=[b], color=k)
print(f"houder steekt {-ZVO:.1f} mm achter de oren; ring bij het scherm {TOP-KRAAG_H:.1f} en aan de rand {RAND_H-KRAAG_H:.1f} mm boven de kraag", file=sys.stderr)
json.dump({"commands": cmds}, sys.stdout, indent=1)
