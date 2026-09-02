OPTION BASE 0
$UNSTABLE:TYPEFIELDS

' Formule 07 - okomentovana verze bez diakritiky.
' Komentare popisuji konstanty, datove typy, rutiny a hlavni bloky.
' Vse je psane ASCII, aby to IDE bez diakritiky nezmrsilo.



' Napojeni na GLU knihovnu pro perspektivu a kameru v OpenGL.
DECLARE DYNAMIC LIBRARY "glu32"
    SUB gluPerspective (BYVAL fovy AS DOUBLE, BYVAL aspect AS DOUBLE, BYVAL zNear AS DOUBLE, BYVAL zFar AS DOUBLE)
    SUB gluLookAt (BYVAL eyeX AS DOUBLE, BYVAL eyeY AS DOUBLE, BYVAL eyeZ AS DOUBLE, BYVAL centerX AS DOUBLE, BYVAL centerY AS DOUBLE, BYVAL centerZ AS DOUBLE, BYVAL upX AS DOUBLE, BYVAL upY AS DOUBLE, BYVAL upZ AS DOUBLE)
END DECLARE


' Zakladni rozmery okna a kresleni pozadi.
CONST SCR_W = 1024 ' sirka okna hry v pixelech.
CONST SCR_H = 768 ' vyska okna hry v pixelech.

CONST GROUND_HORIZON_Y = .385 ' poloha horizontu zeme v 2D pozadi obrazovky.
CONST GROUND_TEXTURE_START_Y = .455 ' odkud se zacina kreslit detailnejsi textura travy.
CONST GROUND_FAR_BAND_Y = .520 ' hranice vzdalenjsiho travnateho pasu na pozadi.


' Indexy vsech textur v poli tex().
CONST TEX_ROAD = 0 ' index textury asfaltu.
CONST TEX_GRASS = 1 ' index textury travy.
CONST TEX_CURB = 2 ' index textury obrubniku.
CONST TEX_TREE = 3 ' index textury stromu.
CONST TEX_COCKPIT = 4 ' index textury kokpitu / volantu.
CONST TEX_WHEEL = 5 ' index textury kola.
CONST TEX_BANNER0 = 6 ' index prvni reklamni textury billboardu.
CONST TEX_BANNER1 = 7 ' index druhe reklamni textury billboardu.
CONST TEX_BANNER2 = 8 ' index treti reklamni textury billboardu.
CONST TEX_BANNER3 = 9 ' index ctvrte reklamni textury billboardu.
CONST TEX_BANNER4 = 10 ' index pate reklamni textury billboardu.
CONST TEX_BANNER5 = 11 ' index seste reklamni textury billboardu.
CONST TEX_SIGN_WARN = 12 ' index textury vystrazne znacky.
CONST TEX_SIGN_400_L = 13 ' index znacky 400 m se sipkou doleva.
CONST TEX_SIGN_400_R = 14 ' index znacky 400 m se sipkou doprava.
CONST TEX_SIGN_300_L = 15 ' index znacky 300 m se sipkou doleva.
CONST TEX_SIGN_300_R = 16 ' index znacky 300 m se sipkou doprava.
CONST TEX_SIGN_200_L = 17 ' index znacky 200 m se sipkou doleva.
CONST TEX_SIGN_200_R = 18 ' index znacky 200 m se sipkou doprava.
CONST TEX_SIGN_100_L = 19 ' index znacky 100 m se sipkou doleva.
CONST TEX_SIGN_100_R = 20 ' index znacky 100 m se sipkou doprava.
CONST TEX_HOUSE0 = 21 ' index textury kancelarske budovy.
CONST TEX_HOUSE1 = 22 ' index textury obytneho domu.
CONST TEX_HOUSE2 = 23 ' index textury hotelu / mixed-use domu.
CONST TEX_HOUSE3 = 24 ' index textury nizsiho domu / radovky.
CONST TEX_ROCK = 25 ' index proceduralni textury skalniho elipsoidu tunelu.
CONST TEX_COUNT = 26 ' celkovy pocet slotu textur v poli tex().


' Nastaveni generatoru trate a jejiho tvaru.
CONST TRACK_NODE_COUNT = 72 ' pocet ridicich bodu generatoru trate.
CONST TRACK_STEPS_PER_NODE = 12 ' pocet interpolacnich kroku mezi ridicimi body.
CONST TRACK_MAX_POINTS = TRACK_NODE_COUNT * TRACK_STEPS_PER_NODE ' maximalni pocet bodu vygenerovane stredove cary trate.

CONST TRACK_GENERATOR_SEED = 0 ' 0 = random each run; set a number for repeatable track ' seed generatoru; 0 znamena nahodna trat pri kazdem spusteni.
CONST TRACK_BUILD_ATTEMPTS = 4 ' kolikrat se zkusi najit pouzitelna trat.
CONST TRACK_STYLE_FAST = 1 ' identifikator rychleho stylu trate.
CONST TRACK_STYLE_TECHNICAL = 2 ' identifikator technickeho stylu trate.
CONST TRACK_STYLE_HILLY = 3 ' identifikator kopcoviteho stylu trate.
CONST TRACK_GENERATOR_STYLE = TRACK_STYLE_HILLY ' aktivni styl generatoru trate.
CONST TRACK_RADIUS_X = 1280.0 ' zakladni polomer trate v ose X.
CONST TRACK_RADIUS_Z = 930.0 ' zakladni polomer trate v ose Z.
CONST TRACK_RADIUS_VARIATION = 210.0 ' nahodna zmena polomeru trate pri generovani.


' Parametry kresleni silnice a kam se az kresli.
CONST ROAD_Y_BIAS = .04 ' maly vyskovy posun asfaltu proti z-fightingu.
CONST CURB_Y_BIAS = .07 ' maly vyskovy posun obrubniku proti z-fightingu.
CONST ROAD_MAX_GRADE = .085 ' maximalni povoleny sklon sousednich bodu silnice.

CONST ROAD_SEG_BACK = 14 ' kolik segmentu se kresli za autem.
CONST ROAD_SEG_FRONT = 260 ' kolik segmentu se kresli pred autem.
CONST ROAD_DRAW_SIDE_LIMIT = 330.0 ' bocni limit kresleni segmentu silnice.
CONST ROAD_DRAW_FORWARD = 920.0 ' predni limit kresleni segmentu silnice.
CONST ROAD_TEX_REPEAT_SCALE = .055 ' mensi opakovani asfaltu omezuje aliasing/crawling bez mipmap v OpenGL 1.1.
CONST ROAD_CURVE_WIDEN_START = .045 ' od jak silne krivosti se zacnou zatacky rozsirivat.
CONST ROAD_CURVE_WIDEN_GAIN = 7.8 ' kolik dodatecne sirky dostane pulka vozovky v zatacce.
CONST ROAD_CURVE_WIDEN_MAX = 2.1 ' maximalni pridane rozsirenI jedne poloviny vozovky v zatacce.
CONST ROAD_EMBANKMENT_MIN = 1.2 ' od jake vysky nad terenem se kresli betonovy sesup.
CONST ROAD_EMBANKMENT_RUN = 6.4 ' vodorovny dosah betonoveho sesupu od obrubniku do travy.
CONST ROAD_RUNOFF_CURVE_MIN = .055 ' od jake krivosti se kresli viditelna unikova zona.
CONST ROAD_RUNOFF_GAIN = 58.0 ' prevod krivosti trate na sirku unikove zony.
CONST ROAD_RUNOFF_MAX = 24.0 ' maximalni sirka unikove zony v zatacce.
CONST ROAD_RUNOFF_INNER_PAD = .82 ' odstup unikove zony od obrubniku.


' Parametry minimapy.
CONST MINIMAP_X = 16.0 ' leva pozice minimapy na obrazovce.
CONST MINIMAP_Y = 16.0 ' horni pozice minimapy na obrazovce.
CONST MINIMAP_SIZE = 190.0 ' velikost minimapy v pixelech.
CONST MINIMAP_PAD = 12.0 ' vnitrni okraj minimapy.
CONST MINIMAP_CAR_R = 5.5 ' polomer bodu auta na minimape.
CONST MINIMAP_HEIGHT_DOT_STEP = 6 ' krok vzorku pro vyskovou mapu na minimape.
CONST MINIMAP_HEIGHT_DOT_R = 1.15 ' polomer bodu vyskovych vzorku na minimape.


' Maximalni pocty objektu v jednotlivych polich.
CONST MAX_TREES = 260 ' maximalni pocet stromu kolem trate.
CONST MAX_SCENERY = 152 ' maximalni pocet dekorativnich objektu u trate.
CONST MAX_PARK_AREAS = 6 ' maximalni pocet parkovist.
CONST MAX_PARK_VEH = 96 ' maximalni pocet aut a nakladaku na parkovistich.
CONST MAX_TRACK_STANDS = 7 ' maximalni pocet velkych tribun u trate.
CONST MAX_COLLIDERS = 512 ' maximalni pocet koliznich boxu pro budovy, domy, tribuny a arealy.
CONST MAX_CITY_TOWERS = 34 ' maximalni pocet vzdalenych mestskych budov.
CONST MAX_TRACK_LIFE = 128 ' maximalni pocet doplnkovych objektu u trate.
CONST MAX_MARSHALS = 36 ' pocet viditelnych tratovych marsalu s vlajkami.
CONST MARSHAL_WAVE_POINTS = 6 ' pocet predpocitanych uzlu vlajky.
CONST MAX_LAKES = 7 ' maximalni pocet jezer.
CONST MAX_LAKE_BOATS = 24 ' maximalni pocet lodi na jezerech.
CONST PI_VAL = 3.14159265 ' konstanta pi pro trigonometricke vypocty.


' Render-cache vrstvy: staticke objekty pouzivaji display-list sablony,
' dynamicka silnice sklada viditelne quady do klientskych poli pro glDrawArrays.
CONST STATIC_LIST_COUNT = 4
CONST STATIC_LIST_BLOCK_SIDES = 0
CONST STATIC_LIST_BLOCK_TOP = 1
CONST STATIC_LIST_VSPRITE = 2
CONST STATIC_LIST_HQUAD = 3
CONST GLREF_LIST_BLOCK_SIDES = 41001
CONST GLREF_LIST_BLOCK_TOP = 41002
CONST GLREF_LIST_VSPRITE = 41003
CONST GLREF_LIST_HQUAD = 41004
CONST ROAD_MESH_COUNT = 5
CONST ROAD_MESH_ASPHALT = 0
CONST ROAD_MESH_CURB_RED = 1
CONST ROAD_MESH_CURB_WHITE = 2
CONST ROAD_MESH_CENTER = 3
CONST ROAD_MESH_SLOPE = 4
CONST ROAD_MESH_START_CAP = (ROAD_SEG_BACK + ROAD_SEG_FRONT + 8) * 12
CONST DEG_PER_RAD = 57.2957795

' Chunked static world renderer. Heavy static decoration is built once into
' OpenGL 1.1 display lists grouped by track chunk and LOD.
CONST SCENE_CHUNK_COUNT = TRACK_NODE_COUNT
CONST SCENE_CHUNK_LOD_COUNT = 3
CONST SCENE_LOD_NEAR = 0
CONST SCENE_LOD_MID = 1
CONST SCENE_LOD_FAR = 2
CONST SCENE_CHUNK_BACK = 3
CONST SCENE_CHUNK_FRONT = 14
CONST SCENE_OBJ_DATA_STRIDE = 12
CONST SCENE_OBJ_BUILDING = 1
CONST SCENE_OBJ_BILLBOARD = 2
CONST SCENE_OBJ_STAND = 3
CONST SCENE_OBJ_TREECARD = 4
CONST SCENE_OBJ_GARAGE = 5
CONST GLREF_SCENE_BASE = 42000
CONST GLREF_TUNNEL_ROCK = 42360
CONST SCENE_BUILDINGS_PER_SIDE = 2
CONST SCENE_BILLBOARDS_PER_SIDE = 2
CONST SCENE_TREECARDS_PER_SIDE = 1
CONST SCENE_BILLBOARD_ROAD_CLEAR = 1.15
CONST SCENE_BILLBOARD_PANEL_BASE = .95

' Performance switches. The chunked display-list renderer already covers most
' decorative buildings, billboards, stands and trees. Drawing the old CPU
' legacy decoration on top of it doubles the per-frame load and can starve
' one-core QB64PE input/sound updates. Set selected values back to -1 only
' for diagnostics or slower but denser rendering.
CONST PERF_DRAW_LEGACY_CITY = 0
CONST PERF_DRAW_LEGACY_PARKING = 0
CONST PERF_DRAW_LEGACY_STANDS = 0
CONST PERF_DRAW_LEGACY_TREES = 0
CONST PERF_DRAW_LEGACY_SCENERY = 0


' Parametry parkovist, tribun a zivych objektu kolem trate.
CONST PARKING_HALF_LEN = 30.0 ' polovina delky parkoviste.
CONST PARKING_HALF_WID = 16.0 ' polovina sirky parkoviste.
CONST PARKING_ROWS = 6 ' pocet radku bunek parkoviste.
CONST PARKING_COLS = 12 ' pocet sloupcu bunek parkoviste.
CONST PARKING_CENTER_EXTRA = 54.0 ' vzdalenost stredu parkoviste od okraje trate.
CONST PARKING_TRACK_CLEAR = 22.0 ' minimalni odstup parkoviste od vozovky.
CONST PARKING_MAX_RELIEF = 8.5 ' maximalni vyskovy rozdil terenu pro parkoviste.
CONST PARKING_SKIN_BIAS = .02 ' maly vyskovy posun parkoviste nad teren.
CONST PARKING_MIN_SPAN = 240.0 ' minimalni vzdalenost mezi dvema parkovisti.
CONST PARKING_MIN_TRACK_GAP = 126 ' minimalni odstup parkovist podle indexu na trati.
CONST STAND_MIN_SPAN = 210.0 ' minimalni vzdalenost mezi velkymi tribunamy.
CONST STAND_MIN_TRACK_GAP = 78 ' minimalni odstup tribun podle indexu na trati.
CONST STAND_HALF_LEN = 26.0 ' polovina delky velke tribuny.
CONST STAND_BASE_DEPTH = 13.5 ' hloubka betonoveho podstavce tribuny od trati.
CONST STAND_FRONT_GAP = 5.5 ' mezera mezi trati a predkem tribuny.
CONST STAND_MAX_RELIEF = 6.2 ' maximalni vyskovy rozdil terenu pro tribunu.
CONST STAND_SEAT_ROWS = 8 ' pocet rad sedadel ve velke tribune.
CONST STAND_BASE_HEIGHT = 3.6 ' vyska betonoveho podstavce tribuny.
CONST STAND_HEIGHT_SCALE = 2.0 ' nasobek vysky rad sedadel a divaku v tribune.
CONST STAND_FENCE_HEIGHT = 3.4 ' vyska ochranneho drateneho plotu pred tribunou.
CONST STAND_FENCE_POST_STEP = 4.2 ' roztec sloupku ochranneho plotu u tribuny.
CONST STAND_FENCE_GAP = 2.3 ' jak daleko pred tribunu smerem k trati stoji plot.
CONST MARSHAL_TRACK_CLEAR = 5.2 ' odstup marsala od vnejsiho okraje vozovky.
CONST MARSHAL_FLAG_W = 6.2 ' sirka velke vlajky marsala.
CONST MARSHAL_FLAG_H = 3.4 ' vyska velke vlajky marsala.
CONST MARSHAL_DRAW_FORWARD = 980.0 ' kam az pred autem kreslit marsaly.
CONST TRACK_LIFE_CAMTOWER = 1 ' typ objektu: kamerova vez.
CONST TRACK_LIFE_CRANE = 2 ' typ objektu: televizni jerab.
CONST TRACK_LIFE_ARCH = 3 ' typ objektu: reklamni oblouk pres trat.
CONST TRACK_LIFE_PADDOCK = 4 ' typ objektu: servisni budova / paddock.
CONST TRACK_LIFE_HELI = 5 ' typ objektu: vrtulnik.
CONST TRACK_LIFE_BALLOON = 6 ' typ objektu: balon.
CONST TRACK_LIFE_LIGHT = 7 ' typ objektu: svetelny stozar.
CONST TRACK_LIFE_SAFETYCAR = 8 ' typ objektu: bezpecnostni auto.
CONST TRACK_LIFE_AMBULANCE = 9 ' typ objektu: sanitka.
CONST GRASS_SPEED_MAX = 27.91 ' maximalni rychlost auta na trave v internich jednotkach, cca 60 km/h.


' Typy scenickych objektu: cedule, prapory a reklamni mantinely.
CONST OBJ_SIGN_400_L = 1 ' typ scenickeho objektu: cedule 400 m vlevo.
CONST OBJ_SIGN_400_R = 2 ' typ scenickeho objektu: cedule 400 m vpravo.
CONST OBJ_SIGN_300_L = 3 ' typ scenickeho objektu: cedule 300 m vlevo.
CONST OBJ_SIGN_300_R = 4 ' typ scenickeho objektu: cedule 300 m vpravo.
CONST OBJ_SIGN_200_L = 5 ' typ scenickeho objektu: cedule 200 m vlevo.
CONST OBJ_SIGN_200_R = 6 ' typ scenickeho objektu: cedule 200 m vpravo.
CONST OBJ_SIGN_100_L = 7 ' typ scenickeho objektu: cedule 100 m vlevo.
CONST OBJ_SIGN_100_R = 8 ' typ scenickeho objektu: cedule 100 m vpravo.
CONST OBJ_SIGN_WARN = 9 ' typ scenickeho objektu: vystrazna znacka.
CONST OBJ_FLAG = 10 ' typ scenickeho objektu: prapor.
CONST OBJ_BARRIER0 = 11 ' typ scenickeho objektu: prvni banner mantinel.
CONST OBJ_BARRIER1 = 12 ' typ scenickeho objektu: druhy banner mantinel.
CONST OBJ_BARRIER2 = 13 ' typ scenickeho objektu: treti banner mantinel.
CONST OBJ_BARRIER3 = 14 ' typ scenickeho objektu: ctvrty banner mantinel.
CONST OBJ_BARRIER4 = 15 ' typ scenickeho objektu: paty banner mantinel.
CONST OBJ_BARRIER5 = 16 ' typ scenickeho objektu: sesty banner mantinel.


' Kolize a kresleni betonovych podpor, mantinelu a startovni brany.
CONST SUPPORT_MIN_HEIGHT = 2.6 ' minimalni vyska silnice nad zemi pro kresleni betonove podpory.
CONST SUPPORT_WALL_THICK = 1.05 ' tloustka bocni betonove steny pod silnici.
CONST SUPPORT_BASE_SINK = .35 ' zapusteni zakladny podpory do terenu.
CONST SUPPORT_COLLISION_PAD = .55 ' bezpecnostni rezerva kolize betonove steny.
CONST SUPPORT_ROOF_BLOCK = .70 ' vyskova rezerva, aby beton pod silnici neblokoval horni plochou.
CONST SUPPORT_COLLISION_SPEED_LOSS = .35 ' kolik rychlosti se ztrati pri narazu do betonove podpory.
CONST BARRIER_COLLISION_PAD = 1.25 ' kolizni rezerva mantinelu u vozovky.
CONST BARRIER_SPEED_LOSS = .22 ' kolik rychlosti se ztrati pri narazu do mantinelu.
CONST BARRIER_REENTRY_INSET = .65 ' o kolik se auto vraci zpet na asfalt po narazu do mantinelu.
CONST BARRIER_STUCK_CUT = 4.5 ' mez pro zkraceni rychlosti pri uviznuti u mantinelu.
CONST START_GATE_POST_HEIGHT = 7.8 ' zakladni vyska sloupu startovni brany.
CONST START_GATE_POST_HALF_W = .38 ' polovina sirky sloupu startovni brany.
CONST START_GATE_CROSS_H = 1.05 ' vyska horniho pricniku startovni brany.
CONST START_GATE_SIDE_PAD = 1.8 ' bocni odstup sloupu startovni brany od vozovky.


' Rezimy vrstev silnice, mostu a podjezdu.
CONST ROAD_NORMAL = 0 ' rezim silnice: bezny usek.
CONST ROAD_BRIDGE = 1 ' rezim silnice: most / vyvyseny usek.
CONST ROAD_UNDERPASS = 2 ' rezim silnice: podjezd / nizsi usek.

' Jizdni rezim auta je zamcena vrstva povrchu.  Jakmile auto vjede
' na most nebo do tunelu, nesmi se prepnut na jinou vrstvu, dokud
' aktualni zonu neopusti.
CONST DRIVE_NORMAL = 0
CONST DRIVE_BRIDGE = 1
CONST DRIVE_TUNNEL = 2
CONST MAX_DRIVE_ZONES = 12
CONST DRIVE_ZONE_SIDE_PAD = 1.35

CONST BRIDGE_A_START = 36 ' zacatek rucne definovaneho mostniho profilu.
CONST BRIDGE_A_END = 62 ' konec rucne definovaneho mostniho profilu.
CONST UNDERPASS_A_START = 266 ' zacatek rucne definovaneho podjezdu.
CONST UNDERPASS_A_END = 286 ' konec rucne definovaneho podjezdu.
CONST BRIDGE_RAMP_SEGMENTS = 16 ' pocet segmentu rampy pri prechodu na most nebo podjezd.
CONST BRIDGE_RAISE_HEIGHT = 10.0 ' vyska zvednuti mostu.
CONST MIN_BRIDGE_CLEARANCE = 6.0 ' minimalni svetla vyska pro krizeni vrstev trate.
CONST ROAD_LAYER_HEIGHT_WEIGHT = 45.0 ' vaha vysky pri hledani nejblizsi vrstvy silnice.
CONST BRIDGE_DECK_THICKNESS = .85 ' tloustka mostovky.
CONST BRIDGE_DECK_SIDE_PAD = .95 ' bocni presah mostovky za silnici.
CONST BRIDGE_BARRIER_COLLISION_PAD = .25 ' kolizni rezerva mostniho mantinelu.
CONST BRIDGE_BARRIER_HEIGHT_LOCK = 3.2 ' vyskova tolerance pro kolizi mostniho mantinelu.
CONST BRIDGE_BARRIER_SPEED_LOSS = .45 ' kolik rychlosti se ztrati pri narazu do mostniho mantinelu.
CONST BRIDGE_PILLAR_GROUND_BIAS = .08 ' maly vyskovy posun pileru mostu od zeme.

' Proceduralni vodni krizeni hlavni trate.  Prvni krok neni kompletni
' generator sveta, ale bezpecny vodni pas + rovna mostovka + zamcena
' jizdni zona.
CONST GEN_RIVER_BRIDGE_ON = -1
CONST GEN_RIVER_BRIDGE_MIN_MARGIN = 84
CONST GEN_RIVER_BRIDGE_SPAN_MIN = 30
CONST GEN_RIVER_BRIDGE_SPAN_EXTRA = 24
CONST GEN_RIVER_BRIDGE_RAMP = 20
CONST GEN_RIVER_BRIDGE_CLEAR = 9.5
CONST GEN_RIVER_HALF_LEN_MIN = 105.0
CONST GEN_RIVER_HALF_LEN_EXTRA = 90.0
CONST GEN_RIVER_HALF_WID_MIN = 18.0
CONST GEN_RIVER_HALF_WID_EXTRA = 34.0
CONST TUNNEL_PROFILE_RAMP = 18

' Skutecny skalni elipsoid nad tunelem.  Nejde o samostatna portalova cela:
' generator vytvori jedno velke nepravidelne teleso, zapusti ho do travy a
' tunelova vozovka vede prurazem skrz nej.  Bok elipsoidu zustava souvisly,
' takze pri pohledu z boku neni videt zadna tunelova dira.
CONST TUNNEL_HILL_ON = -1
CONST TUNNEL_HILL_RAMP = TRACK_STEPS_PER_NODE * 2
CONST TUNNEL_HILL_TOP_MIN = 20.0
CONST TUNNEL_HILL_TOP_EXTRA = 18.0
CONST TUNNEL_HILL_SIDE = 82.0
CONST TUNNEL_HILL_WALL_PAD = 3.80
CONST TUNNEL_HILL_ROOF_SKIN = 2.40
CONST TUNNEL_PORTAL_ROCK_SIDE = 46.0
CONST TUNNEL_PORTAL_ROCK_TOP = 25.0
CONST TUNNEL_WALL_FOOT_SINK = .55
CONST TUNNEL_ROCK_L_STEPS = 56
CONST TUNNEL_ROCK_RING_STEPS = 48
CONST TUNNEL_ROCK_END_PAD = 70.0 ' historicky nepouzivat jako presah pres portal; rock je kratsi nez betonovy tunel.
CONST TUNNEL_ROCK_MOUTH_LEN = 42.0 ' betonovy tunel viditelne vycniva ven ze skaly na obou koncich.
CONST TUNNEL_ROCK_SIDE_MIN = 126.0
CONST TUNNEL_ROCK_SIDE_EXTRA = 48.0
CONST TUNNEL_ROCK_Y_MIN = 48.0
CONST TUNNEL_ROCK_Y_EXTRA = 22.0
CONST TUNNEL_ROCK_SINK = 9.5
CONST TUNNEL_ROCK_TEX_SCALE = .060
CONST TUNNEL_ROCK_COLLISION_PAD = 1.15
CONST TUNNEL_ROCK_PUSH_PAD = 2.25
CONST TUNNEL_ROCK_HOLE_PAD = 24.00 ' stary siroky servisni rozmer; nesmi se pouzivat pro rezani cele skaly.
CONST TUNNEL_ROCK_HOLE_FLOOR = 26.00 ' stary siroky servisni rozmer; nesmi se pouzivat pro rezani cele skaly.
CONST TUNNEL_ROCK_HOLE_ROOF = 24.00 ' stary siroky servisni rozmer; nesmi se pouzivat pro rezani cele skaly.
CONST TUNNEL_ROCK_MOUTH_CUT_DEPTH = 12.0 ' povrch elipsoidu se maze jen u dvou skutecnych usti tunelu.
CONST TUNNEL_ROCK_MOUTH_SIDE_PAD = 2.2 ' rezerva otvoru kolem betonoveho portalu; nevyhryzava bok skaly.
CONST TUNNEL_ROCK_MOUTH_FLOOR = 2.0 ' rezerva pod vozovkou jen v usti tunelu.
CONST TUNNEL_ROCK_MOUTH_ROOF = 2.4 ' rezerva nad stropem jen v usti tunelu.
CONST TUNNEL_ROCK_SHELL_RECESS = 7.0 ' betonova roura se nekresli az na povrch skaly, aby z boku nelezla ven.
CONST TUNNEL_ROCK_STATIC_TREES = 18 ' drobne staticke stromy pouze na povrchu skaly, ne v prujezdu.
CONST TUNNEL_ROCK_PORTAL_RING = 8 ' pocet pasu skalniho rezu kolem otvoru.
CONST TUNNEL_ROCK_FACE_COLS = 28 ' hustota kamenne masky okolo usti.
CONST TUNNEL_ROCK_FACE_ROWS = 20
CONST TUNNEL_ROCK_FACE_OUT_PAD = 30.0 ' rozsah skalni celni masky do stran.
CONST TUNNEL_ROCK_FACE_UP_PAD = 24.0
CONST TUNNEL_ROCK_FACE_DOWN_PAD = 16.0
CONST TUNNEL_ROCK_OBJECT_PAD = 72.0 ' tvrda ochranna rezerva: ve skale a kolem tunelu nesmi vznikat domy/cedule/objekty.
CONST TUNNEL_ROCK_TUBE_PAD = 58.0 ' rezerva kolem cele tunelove roury pro zakaz dekoraci.

' Prvni testovaci tunel. Zatim rucne definovana geometrie; generator trate
' a automaticke hledani kopcu/podjezdu se pripoji az v dalsim kroku.
CONST TUNNEL_TEST_ON = -1 ' -1 = kreslit a kolidovat testovaci tunel, 0 = vypnuto.
CONST TUNNEL_A_START = TRACK_STEPS_PER_NODE * 9 ' prvni bod testovaciho tunelu.
CONST TUNNEL_A_END = TRACK_STEPS_PER_NODE * 15 ' posledni bod testovaciho tunelu.
CONST TUNNEL_SIDE_PAD = 1.15 ' bocni odstup steny od okraje vozovky.
CONST TUNNEL_WALL_H = 6.20 ' vyska steny tunelu nad vozovkou.
CONST TUNNEL_ROOF_BIAS = .12 ' mala rezerva proti z-fightingu u stropu.
CONST TUNNEL_PORTAL_SIDE_W = 1.30 ' sirka bocniho betonoveho ramu portalu.
CONST TUNNEL_PORTAL_BEAM_H = .95 ' vyska horniho pricniku portalu.
CONST TUNNEL_COLLISION_PAD = .42 ' rezerva auta proti tunelove stene.
CONST TUNNEL_SPEED_LOSS = .28 ' kolik rychlosti zustane po narazu do steny tunelu.
CONST TUNNEL_STUCK_CUT = 3.8 ' pod touto rychlosti se auto po narazu zastavi.
CONST TUNNEL_LAMP_STEP = 4 ' rozestup stropnich svetel v bodech trate.
CONST TUNNEL_LAMP_HALF_W = 2.25 ' polovina sirky svetelneho panelu na stropu.
CONST TUNNEL_VENT_STEP = 11 ' rozestup tmavych ventilacnich panelu na stropu.
CONST TUNNEL_SIGN_STEP = 17 ' rozestup prosvetlenych dopravnich znacek u stropu.
CONST TUNNEL_SOS_STEP = 18 ' rozestup SOS panelu na stenach tunelu.
CONST TUNNEL_PANEL_STEP = 4 ' rozestup svislych spar betonovych panelu.
CONST TUNNEL_REFL_STEP = 3 ' rozestup nizkych reflexnich prvku na stenach.
CONST TUNNEL_DARK_ON = -1 ' -1 = pri prujezdu tunelem kreslit jemne tmaveni obrazu.
CONST TUNNEL_DARK_ALPHA = .34 ' maximalni alfa tmaveho overlaye v tunelu.
CONST TUNNEL_FADE_RISE = 2.9 ' rychlost stmivani pri vjezdu do tunelu.
CONST TUNNEL_FADE_FALL = 1.7 ' rychlost zesvetleni pri vyjezdu z tunelu.
CONST TUNNEL_ECHO_ON = -1 ' -1 = pridat malou ozvenu motoru v tunelu.
CONST TUNNEL_ECHO_CAP = 8820 ' velikost kruhoveho bufferu ozveny motoru; zhruba 200 ms pri 44.1 kHz.
CONST TUNNEL_ECHO_NEAR_MIX = .24 ' sila kratke prvni odrazene ozveny v tunelu.
CONST TUNNEL_ECHO_FAR_MIX = .46 ' sila delsi hlavni ozveny v tunelu.
CONST TUNNEL_ECHO_FEEDBACK = .34 ' navrat casti ozveny zpet do bufferu.
CONST TUNNEL_ECHO_DRY_CUT = .10 ' lehke stazeni primeho motoru, aby ozvena byla slyset.
CONST TUNNEL_HEADLIGHT_ON = -1 ' -1 = v tunelu kreslit falesny svetelny kuzel pred formuli.
CONST TUNNEL_HEADLIGHT_LEN = 42.0 ' dosvit falesnych svetlometu v metrech/souradnicich trate.
CONST TUNNEL_HEADLIGHT_NEAR = 3.2 ' zacatek kuzelu pred autem; nechava prostor pred kokpitem.
CONST TUNNEL_HEADLIGHT_CORE = 1.55 ' polovina sirky jasnejsiho stredu kuzelu.
CONST TUNNEL_HEADLIGHT_FAR_W = 6.8 ' polovina sirky kuzelu na konci dosvitu.
CONST TUNNEL_HEADLIGHT_ALPHA = .34 ' sila hlavniho kuzelu na vozovce.
CONST TUNNEL_HEADLIGHT_WALL_A = .17 ' sila bocniho odlesku na stenach tunelu.
CONST TUNNEL_GL_LIGHT_ON = -1 ' -1 = uvnitr tunelu zapnout opatrny fixed-pipeline OpenGL lighting test.
CONST TUNNEL_GL_AMBIENT = .20 ' zakladni ambientni prisvetleni tunelovych ploch.
CONST TUNNEL_GL_HEAD_DIFF = 1.25 ' sila blizsiho svetla od formule / kamery.
CONST TUNNEL_GL_LAMP_DIFF = .82 ' sila druheho svetla simulujiciho nejblizsi stropni lampu.
CONST TUNNEL_GL_SPEC = .22 ' jemny specular pro tunelove plochy; drzet nizko aby to nebyla plastova roura.
CONST TUNNEL_GL_VIS_BOOST = -1 ' -1 = pritvrdit barvy tunelu pri zapnutem GL lighting, aby byl efekt zretelny.
CONST TUNNEL_GL_COLOR_GAIN = .20 ' sila viditelneho barevneho boostu navazaneho na GL lighting.
CONST TUNNEL_GL_NEAR_LEN = 54.0 ' delka zony pred formuli, kde se GL boost nejsilneji projevi.


' Fyzika auta, zem, silnice a zvuk motoru.
CONST SCENERY_GROUND_BIAS = .03 ' maly vyskovy posun ceduli a dekoraci od zeme.
CONST CAR_GRAVITY = 44.0 ' gravitacni zrychleni auta mimo vozovku nebo pri padu.
CONST CAR_ROAD_SNAP_UP = 1.2 ' maximalni zvednuti auta na silnici pri prilepeni k povrchu.
CONST CAR_ROAD_SNAP_DOWN = .90 ' maximalni snizeni auta na silnici pri prilepeni k povrchu.
CONST CAR_GROUND_BIAS = .05 ' mala rezerva, aby auto nelezele presne v terenu.
CONST CAR_ROAD_UNDER_GUARD = .18 ' vyskova pojistka proti propadnuti pod silnici.
CONST CAR_ROAD_RECLAIM_PAD = .35 ' rezerva pro zpetne pritazeni auta na asfalt.
CONST CAR_ROAD_REJOIN_STEP_MAX = 1.25 ' maximalni vyskovy rozdil pro navrat z travy primo na asfalt.
CONST CAR_OFFROAD_EDGE_PAD = .18 ' mala hystereze: az za timto okrajem se auto odpoji od asfaltu.
CONST CAR_OFFROAD_DROP_MIN = 8.0 ' minimalni svisla rychlost dolu po opusteni vozovky.
CONST CAR_FALL_SPEED_MAX = 42.0 ' maximalni svisla rychlost padu auta.

CONST HILL_SPEED_EFFECT = 90.0 ' vliv sklonu na zrychleni nebo zpomaleni auta.
CONST PITCH_SAMPLE_DIST = 24.0 ' vzdalenost vzorku pro vypocet naklonu auta.

CONST ENGINE_SAMPLE_RATE = 44100.0 ' vzorkovaci frekvence generovaneho zvuku motoru.
CONST ENGINE_IDLE_RPM = 3000.0 ' volnobezne otacky motoru.
CONST ENGINE_MAX_RPM = 14000.0 ' maximalni otacky motoru.
CONST ENGINE_CYLINDERS = 10.0 ' pocet valcu pouzity pro charakter zvuku.
CONST ENGINE_BUFFER_TARGET = .120 ' cilova delka zvukoveho bufferu.
CONST ENGINE_VOLUME = .18 ' hlasitost motoru.
CONST ENGINE_SPEED_RISE = .72 ' rychlost nabehu zvukove rychlosti motoru.
CONST ENGINE_SPEED_FALL = 2.0 ' rychlost poklesu zvukove rychlosti motoru.
CONST SPEED_KMH_FACTOR = 2.15 ' prevod interni rychlosti na km/h pro HUD.
CONST GEAR_REVERSE = -1 ' interni hodnota zpatecky.
CONST GEAR_NEUTRAL = 0 ' interni hodnota neutralu.
CONST GEAR_FIRST = 1 ' prvni dopredny prevod.
CONST GEAR_LAST = 8 ' nejvyssi dopredny prevod formule.
CONST GEAR_REVERSE_RATIO = 360.0 ' prevodovy pomer zpatecky pro vypocet otacek.
CONST RPM_GAUGE_MIN_ANGLE = 140.0 ' zacatek oblouku analogoveho otackomeru ve stupnich.
CONST RPM_GAUGE_MAX_ANGLE = 400.0 ' konec oblouku analogoveho otackomeru ve stupnich.



' Type Vec3: jednoduchy 3D vektor pro souradnice nebo smery.
TYPE Vec3
    x AS SINGLE ' souradnice nebo slozka X.
    y AS SINGLE ' souradnice nebo slozka Y.
    z AS SINGLE ' souradnice nebo slozka Z.
END TYPE


' Type TextureInfo: metadata jedne OpenGL textury a jejiho zdrojoveho obrazku.
TYPE TextureInfo
    glId AS _UNSIGNED LONG ' OpenGL identifikator textury.
    imgHandle AS LONG ' QB64 obrazek, ze ktereho se textura nahraje.
    w AS LONG ' sirka textury.
    h AS LONG ' vyska textury.
    hasAlpha AS _BYTE ' zda textura pouziva pruhlednost.
    repeatTex AS _BYTE ' zda se textura opakuje.
    loaded AS _BYTE ' zda uz byla textura nahrana do OpenGL.
END TYPE


' Type TrackNode: ridici bod generatoru trate pred interpolaci.
TYPE TrackNode
    x AS SINGLE ' ridici bod trate X.
    z AS SINGLE ' ridici bod trate Z.
    widthVal AS SINGLE
    heightVal AS SINGLE
END TYPE


' Type TrackPoint: hotovy bod stredove cary trate vcetne smeru, normaly a vysky.
TYPE TrackPoint
    x AS SINGLE ' poloha bodu stredove cary X.
    y AS SINGLE ' vyska vozovky v tomto bodu.
    groundY AS SINGLE ' vyska travnateho terenu pod bodem.
    z AS SINGLE ' poloha bodu stredove cary Z.
    halfWidth AS SINGLE ' polovina sirky vozovky.
    nx AS SINGLE ' normalovy smer od stredu vozovky X.
    nz AS SINGLE ' normalovy smer od stredu vozovky Z.
    tx AS SINGLE ' tangentni smer trate X.
    tz AS SINGLE ' tangentni smer trate Z.
    distVal AS SINGLE
    curveVal AS SINGLE ' predpocitana sila zatacky pro vizualni vrstvy.
    turnDir AS LONG ' predpocitana vnejsi strana zatacky pro unikove zony.
    runoffWidth AS SINGLE ' predpocitana sirka unikove zony.
    bridgeMode AS LONG ' rezim useku: normalni, most nebo podjezd.
END TYPE


' Type DriveZone: zamcena jizdni zona mostu nebo tunelu.
TYPE DriveZone
    active AS _BYTE
    zoneId AS LONG
    zoneMode AS LONG
    startIndex AS LONG
    endIndex AS LONG
    lockY AS SINGLE
END TYPE


' Type TunnelRock: jedno proceduralni skalni teleso, kterym vede tunel.
TYPE TunnelRock
    active AS _BYTE
    listReady AS _BYTE
    listId AS _UNSIGNED LONG
    centerX AS SINGLE
    centerY AS SINGLE
    centerZ AS SINGLE
    dirX AS SINGLE
    dirZ AS SINGLE
    faceX AS SINGLE
    faceZ AS SINGLE
    radLen AS SINGLE
    radSide AS SINGLE
    radY AS SINGLE
    startX AS SINGLE
    startZ AS SINGLE
    endX AS SINGLE
    endZ AS SINGLE
    roadY AS SINGLE
    roadHalf AS SINGLE
    phaseA AS SINGLE
    phaseB AS SINGLE
END TYPE


' Type TreeObject: jeden strom v okoli trate.
TYPE TreeObject
    widthVal AS SINGLE ' sirka stromu.
    heightVal AS SINGLE ' vyska stromu.
    active AS _BYTE ' zda je strom pouzit.
END TYPE


' Type SceneryObject: cedule, prapor nebo reklamni mantinel u trate.
TYPE SceneryObject
    kindVal AS LONG ' typ cedule, praporu nebo banneru.
    pathIndex AS LONG ' index bodu trate, ke kteremu objekt patri.
    sideSign AS SINGLE ' strana od trate: -1 nebo 1.
    offsetVal AS SINGLE ' vzdalenost od stredu trate.
    widthVal AS SINGLE ' sirka objektu.
    heightVal AS SINGLE ' vyska objektu.
    active AS _BYTE ' zda je objekt aktivni.
END TYPE


' Type ParkingArea: jedno vygenerovane parkoviste na trave.
TYPE ParkingArea
    active AS _BYTE ' zda je parkoviste aktivni.
    centerX AS SINGLE ' stred parkoviste X.
    centerY AS SINGLE ' vyska parkoviste.
    centerZ AS SINGLE ' stred parkoviste Z.
    dirX AS SINGLE ' delkovy smer parkoviste X.
    dirZ AS SINGLE ' delkovy smer parkoviste Z.
    latX AS SINGLE ' pricny smer parkoviste X.
    latZ AS SINGLE ' pricny smer parkoviste Z.
    faceX AS SINGLE ' smer, kterym doplnky parkoviste celi k trati X.
    faceZ AS SINGLE ' smer, kterym doplnky parkoviste celi k trati Z.
    trackX AS SINGLE ' referencni bod trate X.
    trackZ AS SINGLE ' referencni bod trate Z.
    halfLen AS SINGLE ' polovina delky parkoviste.
    halfWid AS SINGLE ' polovina sirky parkoviste.
    rows AS LONG ' pocet radku kreslene mrizky.
    cols AS LONG ' pocet sloupcu kreslene mrizky.
    refIndex AS LONG ' referencni index na trati.
    sideSign AS SINGLE ' strana od trate.
END TYPE


' Type ParkingVehicle: auto nebo nakladak stojici na parkovisti.
TYPE ParkingVehicle
    active AS _BYTE ' zda je vozidlo aktivni.
    areaIndex AS LONG ' index parkoviste, kam vozidlo patri.
    x AS SINGLE ' poloha vozidla X.
    y AS SINGLE ' poloha vozidla Y.
    z AS SINGLE ' poloha vozidla Z.
    dirX AS SINGLE ' smer vozidla X.
    dirZ AS SINGLE ' smer vozidla Z.
    latX AS SINGLE ' pricny smer vozidla X.
    latZ AS SINGLE ' pricny smer vozidla Z.
    lenVal AS SINGLE ' delka vozidla.
    widVal AS SINGLE ' sirka vozidla.
    bodyH AS SINGLE ' vyska karoserie.
    roofH AS SINGLE ' vyska kabiny nebo strechy.
    cabLen AS SINGLE ' delka kabiny nakladaku.
    bodyR AS SINGLE ' cervena slozka barvy.
    bodyG AS SINGLE ' zelena slozka barvy.
    bodyB AS SINGLE ' modra slozka barvy.
    truckVal AS _BYTE ' zda jde o nakladak.
END TYPE


' Type TrackGrandstand: velka tribuna u trate.
TYPE TrackGrandstand
    active AS _BYTE
    centerX AS SINGLE
    centerY AS SINGLE
    centerZ AS SINGLE
    dirX AS SINGLE
    dirZ AS SINGLE
    faceX AS SINGLE
    faceZ AS SINGLE
    halfLen AS SINGLE
    baseDepth AS SINGLE
    seatRows AS LONG
    refIndex AS LONG
    sideSign AS SINGLE
END TYPE


' Type TrackMarshal: tratovy marsal s velkou vlajkou.
TYPE TrackMarshal
    active AS _BYTE
    pathIndex AS LONG
    sideSign AS SINGLE
    x AS SINGLE
    y AS SINGLE
    z AS SINGLE
    dirX AS SINGLE
    dirZ AS SINGLE
    faceX AS SINGLE
    faceZ AS SINGLE
    flagKind AS LONG
    flagPhase(MARSHAL_WAVE_POINTS - 1) _STATIC AS SINGLE
    flagAmp(MARSHAL_WAVE_POINTS - 1) _STATIC AS SINGLE
    flagDrop(MARSHAL_WAVE_POINTS - 1) _STATIC AS SINGLE
    flagColor(2) _STATIC AS SINGLE
END TYPE


' Type WorldCollider: orientovany kolizni box pro budovy, tribuny a arealy.
TYPE WorldCollider
    active AS _BYTE ' zda je kolizni box aktivni.
    centerX AS SINGLE ' stred kolizniho boxu X.
    centerZ AS SINGLE ' stred kolizniho boxu Z.
    dirX AS SINGLE ' delkovy smer boxu X.
    dirZ AS SINGLE ' delkovy smer boxu Z.
    lenVal AS SINGLE ' delka boxu.
    widVal AS SINGLE ' sirka boxu.
    minY AS SINGLE ' spodni vyska kolize.
    maxY AS SINGLE ' horni vyska kolize.
END TYPE


' Type CityTower: vzdaleny mestsky dum nebo vezak.
TYPE CityTower
    active AS _BYTE
    x AS SINGLE
    z AS SINGLE
    lenVal AS SINGLE
    widVal AS SINGLE
    hVal AS SINGLE
    colR AS SINGLE
    colG AS SINGLE
    colB AS SINGLE
END TYPE


' Type TrackLifeObject: doplnkovy objekt kolem trate: jerab, oblouk, paddock, svetlo atd.
TYPE TrackLifeObject
    active AS _BYTE
    kindVal AS LONG
    x AS SINGLE
    y AS SINGLE
    z AS SINGLE
    dirX AS SINGLE
    dirZ AS SINGLE
    faceX AS SINGLE
    faceZ AS SINGLE
    lenVal AS SINGLE
    widVal AS SINGLE
    hVal AS SINGLE
    colR AS SINGLE
    colG AS SINGLE
    colB AS SINGLE
    auxA AS SINGLE
    auxB AS SINGLE
END TYPE


' Type LakeObject: jedno vygenerovane jezero mimo trat.
TYPE LakeObject
    active AS _BYTE
    centerX AS SINGLE
    centerY AS SINGLE
    centerZ AS SINGLE
    dirX AS SINGLE
    dirZ AS SINGLE
    faceX AS SINGLE
    faceZ AS SINGLE
    halfLen AS SINGLE
    halfWid AS SINGLE
END TYPE


' Type LakeBoat: jedna hranata lod na hladine jezera.
TYPE LakeBoat
    active AS _BYTE
    lakeIndex AS LONG
    x AS SINGLE
    y AS SINGLE
    z AS SINGLE
    dirX AS SINGLE
    dirZ AS SINGLE
    lenVal AS SINGLE
    widVal AS SINGLE
    bodyH AS SINGLE
    colR AS SINGLE
    colG AS SINGLE
    colB AS SINGLE
END TYPE


' StaticDrawCache drzi display-list jmena a male staticke pole statistik.
' _StaticField je zamerne pouzite pro fixni metadata render-cache.
TYPE StaticDrawCache
    ready AS _BYTE
    listId(STATIC_LIST_COUNT - 1) _STATIC AS _UNSIGNED LONG
    statVal(7) _STATIC AS LONG
END TYPE


' DynDrawMesh je dynamicky mesh pro geometrii, ktera se meni podle pozice auta.
' _DynamicField drzi promenne klientskych GL poli: x/y/z a u/v.
TYPE DynDrawMesh
    vertCount AS LONG
    vertCap AS LONG
    texOn AS _BYTE
    v(0) _DYNAMIC AS SINGLE
    t(0) _DYNAMIC AS SINGLE
END TYPE


' SceneChunk drzi masivni statickou dekoraci rozdelenou podle useku trate.
' listId je fixni male pole display-listu pro LOD, objektove seznamy jsou
' dynamicka vnorena pole. Vlastni geometrii pak GL prehraje pres glCallList.
TYPE SceneChunk
    ready AS _BYTE
    built AS _BYTE
    centerX AS SINGLE
    centerY AS SINGLE
    centerZ AS SINGLE
    radius AS SINGLE
    firstPoint AS LONG
    objCount AS LONG
    objCap AS LONG
    listId(SCENE_CHUNK_LOD_COUNT - 1) _STATIC AS _UNSIGNED LONG
    buildStat(7) _STATIC AS LONG
    objKind(0) _DYNAMIC AS LONG
    objTex(0) _DYNAMIC AS LONG
    objData(0) _DYNAMIC AS SINGLE
END TYPE


' Dopredne deklarace Sub rutin. Skutecny popis je jeste u kazde implementace niz.
Declare Sub InitDemo ()
Declare Sub InitTrackNodes ()
Declare Sub BuildGeneratedTrack ()
Declare Sub BuildTrackPath ()
Declare Sub SmoothRoadProfile ()
Declare Sub ClampRoadGrade ()
Declare Sub BuildGroundProfile ()
Declare Sub BuildTrackFrames ()
Declare Sub ApplyCurveRoadWidening ()
Declare Sub InitRoadLevels ()
Declare Sub ApplyBridgeProfiles ()
Declare Sub ApplyTunnelTerrain ()
Declare Sub InitTunnelRock ()
Declare Sub PlaceTunnelRock ()
Declare Sub GenerateRockEllipsoid ()
Declare Sub BuildTunnelRockList ()
Declare Sub TunnelRockPrismHit (worldX As Single, worldY As Single, worldZ As Single, hitVal As _Byte)
Declare Sub TunnelTubeHit (worldX As Single, worldY As Single, worldZ As Single, hitVal As _Byte)
Declare Sub RockPointBlocked (pxVal As Single, pzVal As Single, padVal As Single, hitVal As _Byte)
Declare Sub RockObjBlocked (cxVal As Single, czVal As Single, dirX As Single, dirZ As Single, lenVal As Single, widVal As Single, padVal As Single, hitVal As _Byte)
Declare Sub ClearRockZoneObjects ()
Declare Sub TunnelRockQuadBlocked (worldX0 As Single, worldY0 As Single, worldZ0 As Single, worldX1 As Single, worldY1 As Single, worldZ1 As Single, worldX2 As Single, worldY2 As Single, worldZ2 As Single, worldX3 As Single, worldY3 As Single, worldZ3 As Single, hitVal As _Byte)
Declare Sub RockLocalPos (pxVal As Single, pzVal As Single, longVal As Single, sideVal As Single)
Declare Sub TunnelRockVertex (longAng As Single, ringAng As Single, viewX As Single, viewY As Single, viewZ As Single, texU As Single, texV As Single)
Declare Sub TunnelRockPoint (longAng As Single, ringAng As Single, worldX As Single, worldY As Single, worldZ As Single, texU As Single, texV As Single)
Declare Sub TunnelRockCutHit (longAng As Single, ringAng As Single, hitVal As _Byte)
Declare Sub TunnelRockWorldCutHit (worldX As Single, worldY As Single, worldZ As Single, hitVal As _Byte)
Declare Sub TunnelRockQuadCutHit (longAng0 As Single, ringAng0 As Single, longAng1 As Single, ringAng1 As Single, hitVal As _Byte)
Declare Sub TunnelRockFaceIndex (sideSign As Long, faceIndex As Long)
Declare Sub DrawTunnelRockCutAt (pointIndex As Long)
Declare Sub DrawRockMouthFace (sideSign As Long)
Declare Sub DrawRockStaticTrees ()
Declare Sub TunnelHillFactor (pointIndex As Long, factorVal As Single)
Declare Sub ApplyGeneratedRiverBridge ()
Declare Sub InitDriveZones ()
Declare Sub AddDriveZone (zoneMode As Long, startIndex As Long, endIndex As Long, lockY As Single)
Declare Sub FindDriveZoneById (zoneId As Long, slotIndex As Long)
Declare Sub FindNearestTrackSpan (pxVal As Single, pzVal As Single, startIndex As Long, endIndex As Long, sideDist As Single, halfVal As Single, roadYVal As Single, nearestIndex As Long)
Declare Sub FindDriveZoneAtCar (sideDist As Single, halfVal As Single, roadYVal As Single, nearIndex As Long, zoneId As Long, zoneMode As Long)
Declare Sub UpdateDriveZone (oldX As Single, oldZ As Single)
Declare Sub ValidateTrackCrossings ()
Declare Sub SegmentCrossTest (axVal As Single, azVal As Single, bxVal As Single, bzVal As Single, cxVal As Single, czVal As Single, dxVal As Single, dzVal As Single, hitVal As _Byte, tA As Single, tB As Single)
Declare Sub CalcCatmull (aVal As Single, bVal As Single, cVal As Single, dVal As Single, tVal As Single, outVal As Single)
Declare Sub CalcYawFromDelta (dxVal As Single, dzVal As Single, yawVal As Single)
Declare Sub FindNearestTrack (pxVal As Single, pzVal As Single, sideDist As Single, halfVal As Single, roadYVal As Single, nearestIndex As Long)
Declare Sub FindNearestTrackXZ (pxVal As Single, pzVal As Single, sideDist As Single, halfVal As Single, roadYVal As Single, nearestIndex As Long)
Declare Sub GetRoadHeightAtWorld (pxVal As Single, pzVal As Single, roadYVal As Single)
Declare Sub GetGroundHeightAtWorld (pxVal As Single, pzVal As Single, groundYVal As Single)
Declare Sub CheckUnderSupport (pxVal As Single, pzVal As Single, pyVal As Single, hitVal As _Byte, outIndex As Long)
Declare Sub KeepCarAboveRoad (roadYVal As Single, groundYVal As Single)
Declare Sub HardBlockSupport (oldX As Single, oldY As Single, oldZ As Single, oldSpeed As Single, oldVertSpeed As Single, roadYVal As Single, groundYVal As Single)
Declare Sub ResolveBarrierCollision (oldX As Single, oldY As Single, oldZ As Single, oldSpeed As Single, oldVertSpeed As Single)
Declare Sub MoveCarToRoadEdge (sideSign As Single, insetVal As Single)
Declare Sub ResetCarToRoad ()
Declare Sub WorldToLocal (worldX As Single, worldZ As Single, localX As Single, forwardVal As Single)
Declare Sub WorldToView (worldX As Single, worldZ As Single, viewX As Single, viewZ As Single)
Declare Sub UpdateGame (dt As Single)
Declare Sub UpdateEngineSound (dt As Single)
Declare Sub GetGearRatio (gearVal As Long, ratioVal As Double)
Declare Sub UpdateLapCounter ()
Declare Sub InitEngineSound ()
Declare Sub InitFonts ()
Declare Sub InitScenery ()
Declare Sub InitParking ()
Declare Sub CheckParkingArea (cxVal As Single, czVal As Single, dirX As Single, dirZ As Single, halfLen As Single, halfWid As Single, okVal As _Byte, lotY As Single, reliefVal As Single)
Declare Sub SetupParkingVehicles (lotIndex As Long)
Declare Sub AddParkVehicle (lotIndex As Long, cxVal As Single, cyVal As Single, czVal As Single, dirX As Single, dirZ As Single, lenVal As Single, widVal As Single, bodyH As Single, roofH As Single, cabLen As Single, truckVal As _Byte, bodyR As Single, bodyG As Single, bodyB As Single)
Declare Sub AddParkingLotColliders (lotIndex As Long)
Declare Sub InitTrackGrandstands ()
Declare Sub InitCitySkyline ()
Declare Sub InitTrackLife ()
Declare Sub InitMarshals ()
Declare Sub InitLakes ()
Declare Sub InitRailBridge ()
Declare Sub AddTrackLifeObj (kindVal As Long, xVal As Single, yVal As Single, zVal As Single, dirX As Single, dirZ As Single, faceX As Single, faceZ As Single, lenVal As Single, widVal As Single, hVal As Single, colR As Single, colG As Single, colB As Single, auxA As Single, auxB As Single)
Declare Sub CheckStandArea (cxVal As Single, czVal As Single, dirX As Single, dirZ As Single, faceX As Single, faceZ As Single, halfLen As Single, halfDepth As Single, okVal As _Byte, standY As Single, reliefVal As Single)
Declare Sub AddTrackStandColliders (standIndex As Long)
Declare Sub AddWorldCollider (cxVal As Single, czVal As Single, dirX As Single, dirZ As Single, lenVal As Single, widVal As Single, minY As Single, maxY As Single)
Declare Sub ResolveFacilityCollision (oldX As Single, oldY As Single, oldZ As Single, oldSpeed As Single, oldVertSpeed As Single)
Declare Sub ResolveTunnelCollision (oldX As Single, oldY As Single, oldZ As Single, oldSpeed As Single, oldVertSpeed As Single)
Declare Sub ResolveRockCollision (oldX As Single, oldY As Single, oldZ As Single, oldSpeed As Single, oldVertSpeed As Single)
Declare Sub UpdateTunnelFX (dt As Single)
Declare Sub AddSceneObj (kindVal As Long, pathIndex As Long, sideSign As Single, offsetVal As Single, widthVal As Single, heightVal As Single)
Declare Sub GetCurveInfo (pointIndex As Long, curveVal As Single, turnDir As Long)
Declare Sub AddCurveSignSet (apexIndex As Long, turnDir As Long)

Declare Sub CreateTexSlot (slotIndex As Long, w As Long, h As Long, hasAlpha As _Byte, repeatTex As _Byte)
Declare Sub MakeRoadImage (imgHandle As Long)
Declare Sub MakeGrassImage (imgHandle As Long)
Declare Sub MakeRockImage (imgHandle As Long)
Declare Sub MakeCurbImage (imgHandle As Long)
Declare Sub MakeTreeImage (imgHandle As Long)
Declare Sub MakeCockpitImage (imgHandle As Long)
Declare Sub MakeWheelImage (imgHandle As Long)
Declare Sub MakeBannerImage (imgHandle As Long, textVal As String, bgR As Long, bgG As Long, bgB As Long)
Declare Sub MakeSignImage (imgHandle As Long, textVal As String, arrowDir As Long, warnVal As _Byte)
Declare Sub MakeHouseImage (imgHandle As Long, styleVal As Long)
Declare Sub EnsureTextures ()
Declare Sub UploadTexture (slotIndex As Long)
Declare Sub InitRenderData ()
Declare Sub EnsureRenderCache ()
Declare Sub ClearDynMesh (meshIndex As Long)
Declare Sub DynMeshReserve (meshIndex As Long, newCap As Long, useTex As _Byte)
Declare Sub DynMeshAddVert (meshIndex As Long, xVal As Single, yVal As Single, zVal As Single, uVal As Single, vVal As Single)
Declare Sub DynMeshAddQuad (meshIndex As Long, x0 As Single, y0 As Single, z0 As Single, x1 As Single, y1 As Single, z1 As Single, x2 As Single, y2 As Single, z2 As Single, x3 As Single, y3 As Single, z3 As Single, u0 As Single, tv0 As Single, u1 As Single, tv1 As Single, u2 As Single, tv2 As Single, u3 As Single, tv3 As Single)
Declare Sub DrawDynMeshArrays (meshIndex As Long, textured As _Byte, texSlot As Long)
Declare Sub BuildRoadMeshes ()
Declare Sub DrawTunnelTerrain ()
Declare Sub DrawTunnelShell ()
Declare Sub DrawTunnelDetailAt (pointIndex As Long, nextIndex As Long, slotVal As Long)
Declare Sub DrawTunnelPortalAt (pointIndex As Long)
Declare Sub DrawTunnelScreenFade ()
Declare Sub DrawTunnelHeadlight ()
Declare Sub SetupTunnelGLLights ()
Declare Sub TeardownTunnelGLLights ()
Declare Sub ShowLoadStep (msgVal As String)
Declare Sub ResetGLFrameState ()
Declare Sub InitSceneChunks ()
Declare Sub ObjFootGround (cxVal As Single, czVal As Single, dirX As Single, dirZ As Single, lenVal As Single, widVal As Single, minGround As Single, maxGround As Single)
Declare Sub ResetSceneChunk (chunkIndex As Long)
Declare Sub AddChunkObj (chunkIndex As Long, kindVal As Long, texSlot As Long, xVal As Single, yVal As Single, zVal As Single, dirX As Single, dirZ As Single, lenVal As Single, widVal As Single, hVal As Single, colR As Single, colG As Single, colB As Single, auxVal As Single)
Declare Sub BuildNextSceneChunkList ()
Declare Sub BuildSceneChunkLists (chunkIndex As Long)
Declare Sub EmitChunkSolidPass (chunkIndex As Long, lodVal As Long)
Declare Sub EmitChunkTexturedPass (chunkIndex As Long, lodVal As Long, texSlot As Long)
Declare Sub EmitChunkObjSolid (kindVal As Long, dataPos As Long, lodVal As Long, chunkIndex As Long)
Declare Sub EmitChunkObjTextured (kindVal As Long, dataPos As Long, lodVal As Long, chunkIndex As Long)
Declare Sub EmitBlockWorld (cxVal As Single, cyVal As Single, czVal As Single, dirX As Single, dirZ As Single, lenVal As Single, widVal As Single, hVal As Single, colR As Single, colG As Single, colB As Single)
Declare Sub EmitTopWorld (cxVal As Single, cyVal As Single, czVal As Single, dirX As Single, dirZ As Single, lenVal As Single, widVal As Single, colR As Single, colG As Single, colB As Single)
Declare Sub EmitTexWallWorld (x0 As Single, z0 As Single, x1 As Single, z1 As Single, y0 As Single, y1 As Single, flipTex As _Byte)
Declare Sub EmitTexBoxWorld (cxVal As Single, cyVal As Single, czVal As Single, dirX As Single, dirZ As Single, lenVal As Single, widVal As Single, hVal As Single)
Declare Sub EmitBillboardWorld (cxVal As Single, cyVal As Single, czVal As Single, dirX As Single, dirZ As Single, widthVal As Single, heightVal As Single, flipTex As _Byte)
Declare Sub EmitTreeCardWorld (cxVal As Single, cyVal As Single, czVal As Single, dirX As Single, dirZ As Single, widthVal As Single, heightVal As Single)
Declare Sub EmitStandWorld (cxVal As Single, cyVal As Single, czVal As Single, dirX As Single, dirZ As Single, lenVal As Single, widVal As Single, hVal As Single, lodVal As Long, sideSign As Single)
Declare Sub EmitTrackFence (cxVal As Single, cyVal As Single, czVal As Single, dirX As Single, dirZ As Single, faceX As Single, faceZ As Single, lenVal As Single)
Declare Sub SetDriveCamera ()
Declare Sub SetWorldCamera ()
Declare Sub UpdateSceneViewChunk ()
Declare Sub DrawWorldSceneChunks ()
Declare Sub DrawLoadingGL ()

Declare Sub DrawGroundBase ()
Declare Sub DrawSkyLife ()
Declare Sub DrawWorld ()
Declare Sub DrawStaticSceneObjects ()
Declare Sub DrawDynamicSceneObjects ()
Declare Sub DrawMarshals ()
Declare Sub DrawMarshalPost (marshalIndex As Long)
Declare Sub DrawRoadAndCurbs ()
Declare Sub DrawRunoffZones ()
Declare Sub DrawRoadSupports ()
Declare Sub DrawTrackFence (cxVal As Single, cyVal As Single, czVal As Single, dirX As Single, dirZ As Single, faceX As Single, faceZ As Single, lenVal As Single)
Declare Sub DrawBridgeParts ()
Declare Sub DrawStartGate ()
Declare Sub DrawPitArea ()
Declare Sub DrawParkingLot ()
Declare Sub DrawLotExtras (lotIndex As Long)
Declare Sub DrawTrackGrandstands ()
Declare Sub DrawCitySkyline ()
Declare Sub CityFootprintGround (cxVal As Single, czVal As Single, lenVal As Single, widVal As Single, minGround As Single, maxGround As Single)
Declare Sub DrawCityTower (towerIndex As Long, groundYVal As Single)
Declare Sub DrawRailBridge ()
Declare Sub DrawTrackLife ()
Declare Sub DrawLakes ()
Declare Sub DrawLake (lakeIndex As Long)
Declare Sub DrawLakeBoat (boatIndex As Long)
Declare Sub DrawTrackLifeObj (slotIndex As Long)
Declare Sub DrawTrackGrandstand (standIndex As Long)
Declare Sub DrawParkVehicle (slotIndex As Long)
Declare Sub DrawBlock3D (cxVal As Single, cyVal As Single, czVal As Single, dirX As Single, dirZ As Single, lenVal As Single, widVal As Single, hVal As Single, colR As Single, colG As Single, colB As Single)
Declare Sub DrawTexWall (x0 As Single, z0 As Single, x1 As Single, z1 As Single, y0 As Single, y1 As Single, texSlot As Long)
Declare Sub DrawTexBox (cxVal As Single, cyVal As Single, czVal As Single, dirX As Single, dirZ As Single, lenVal As Single, widVal As Single, hVal As Single, texSlot As Long)
Declare Sub DrawTrees ()
Declare Sub DrawSceneryObjects ()
Declare Sub DrawCockpit ()
Declare Sub DrawCockpitDash ()
Declare Sub DrawRightTach ()
Declare Sub DrawRearMirrors ()
Declare Sub DrawOneMirror (mirrorX As Long, mirrorY As Long, mirrorW As Long, mirrorH As Long, sideSign As Single)
Declare Sub DrawMirrorFrame (mirrorX As Long, mirrorY As Long, mirrorW As Long, mirrorH As Long, labelVal As String)
Declare Sub DrawMirrorRoad (mirrorX As Long, mirrorY As Long, mirrorW As Long, mirrorH As Long, sideSign As Single)
Declare Sub DrawMirrorTunnel (mirrorX As Long, mirrorY As Long, mirrorW As Long, mirrorH As Long, sideSign As Single)
Declare Sub MirrorRoadBandPoint (mirrorX As Long, mirrorY As Long, mirrorW As Long, mirrorH As Long, sideSign As Single, worldX As Single, worldZ As Single, rowNorm As Single, sxVal As Single, syVal As Single)
Declare Sub MirrorProject (mirrorX As Long, mirrorY As Long, mirrorW As Long, mirrorH As Long, sideSign As Single, worldX As Single, worldZ As Single, worldY As Single, sxVal As Single, syVal As Single, visibleVal As _Byte)
Declare Sub DrawMirrorVehicle (mirrorX As Long, mirrorY As Long, mirrorW As Long, mirrorH As Long, sideSign As Single, worldX As Single, worldZ As Single, worldY As Single, carW As Single, rVal As Single, gVal As Single, bVal As Single)
Declare Sub DrawRPMScale2D (xVal As Single, yVal As Single, wVal As Single, hVal As Single)
Declare Sub DrawQuad2D (x0 As Single, y0 As Single, x1 As Single, y1 As Single, rVal As Single, gVal As Single, bVal As Single, aVal As Single)
Declare Sub DrawSegmentRect2D (xVal As Single, yVal As Single, wVal As Single, hVal As Single)
Declare Sub DrawDigit7 (xVal As Single, yVal As Single, sizeVal As Single, digitVal As Long)
Declare Sub DrawNumber7 (xVal As Single, yVal As Single, sizeVal As Single, numVal As Long, minDigits As Long)
Declare Sub DrawGlyph2D (xVal As Single, yVal As Single, sizeVal As Single, glyphVal As String)
Declare Sub DrawText2D (xVal As Single, yVal As Single, sizeVal As Single, textVal As String)
Declare Sub DrawGear2D (xVal As Single, yVal As Single, sizeVal As Single)
Declare Sub DrawNeedle2D (cxVal As Single, cyVal As Single, angVal As Single, lenVal As Single)
Declare Sub DrawMiniMap ()
Declare Sub DrawStuckPrompt ()
Declare Sub DrawFilledCircle2D (cxVal As Single, cyVal As Single, radiusVal As Single)


' Sdilena globalni data hry. QB64PE je pouziva napric vsemi Sub rutinami.
DIM SHARED tex(0 TO TEX_COUNT - 1) AS TextureInfo
DIM SHARED trackNode(0 TO TRACK_NODE_COUNT - 1) AS TrackNode
REDIM SHARED trackPath(0 TO 0) AS TrackPoint
DIM SHARED trackCount AS LONG
DIM SHARED trackLength AS SINGLE
DIM SHARED gTrackCrossingCount AS LONG
DIM SHARED gTrackBadCrossingCount AS LONG
DIM SHARED gTrackSeed AS LONG
DIM SHARED gDriveZone(0 TO MAX_DRIVE_ZONES - 1) AS DriveZone
DIM SHARED gDriveZoneCount AS LONG
DIM SHARED gRiverBridgeOn AS _BYTE
DIM SHARED gRiverBridgeIndex AS LONG
DIM SHARED gRiverCenterX AS SINGLE
DIM SHARED gRiverCenterY AS SINGLE
DIM SHARED gRiverCenterZ AS SINGLE
DIM SHARED gRiverDirX AS SINGLE
DIM SHARED gRiverDirZ AS SINGLE
DIM SHARED gRiverFaceX AS SINGLE
DIM SHARED gRiverFaceZ AS SINGLE
DIM SHARED gRiverHalfLen AS SINGLE
DIM SHARED gRiverHalfWid AS SINGLE
DIM SHARED gTunnelHillOn AS _BYTE
DIM SHARED gTunnelHillPeak AS SINGLE
DIM SHARED gTunnelRock AS TunnelRock

DIM SHARED treeObj(0 TO MAX_TREES - 1) AS TreeObject
DIM SHARED treePathIndex(0 TO MAX_TREES - 1) AS LONG
DIM SHARED treeSideSign(0 TO MAX_TREES - 1) AS SINGLE
DIM SHARED treeOffsetExtra(0 TO MAX_TREES - 1) AS SINGLE
DIM SHARED sceneObj(0 TO MAX_SCENERY - 1) AS SceneryObject
DIM SHARED parkArea(0 TO MAX_PARK_AREAS - 1) AS ParkingArea
DIM SHARED parkVeh(0 TO MAX_PARK_VEH - 1) AS ParkingVehicle
DIM SHARED trackStand(0 TO MAX_TRACK_STANDS - 1) AS TrackGrandstand
DIM SHARED trackMarshal(0 TO MAX_MARSHALS - 1) AS TrackMarshal
DIM SHARED worldCollider(0 TO MAX_COLLIDERS - 1) AS WorldCollider
DIM SHARED cityTower(0 TO MAX_CITY_TOWERS - 1) AS CityTower
DIM SHARED trackLife(0 TO MAX_TRACK_LIFE - 1) AS TrackLifeObject
DIM SHARED lakeObj(0 TO MAX_LAKES - 1) AS LakeObject
DIM SHARED lakeBoat(0 TO MAX_LAKE_BOATS - 1) AS LakeBoat
DIM SHARED gDrawCache AS StaticDrawCache
REDIM SHARED gDynMesh(0 TO ROAD_MESH_COUNT - 1) AS DynDrawMesh
REDIM SHARED gSceneChunk(0 TO SCENE_CHUNK_COUNT - 1) AS SceneChunk
DIM SHARED gSceneDataReady AS _BYTE
DIM SHARED gSceneReady AS _BYTE
DIM SHARED gSceneBuildIndex AS LONG
DIM SHARED gSceneViewChunk AS LONG
DIM SHARED gSceneViewInit AS _BYTE
DIM SHARED gLoadMessage AS STRING
DIM SHARED railOn AS _BYTE
DIM SHARED railIdx AS LONG
DIM SHARED railX AS SINGLE
DIM SHARED railY AS SINGLE
DIM SHARED railZ AS SINGLE
DIM SHARED railDX AS SINGLE
DIM SHARED railDZ AS SINGLE
DIM SHARED railNX AS SINGLE
DIM SHARED railNZ AS SINGLE
DIM SHARED railLen AS SINGLE

DIM SHARED screenHandle AS LONG
DIM SHARED gReady AS _BYTE
DIM SHARED gUploaded AS _BYTE
DIM SHARED gTotalTime AS SINGLE
DIM SHARED gGlFrame AS LONG
DIM SHARED gTitleTimer AS SINGLE

DIM SHARED gCarWorldX AS SINGLE
DIM SHARED gCarWorldY AS SINGLE
DIM SHARED gCarVertSpeed AS SINGLE
DIM SHARED gCarWorldZ AS SINGLE
DIM SHARED gCarSpeed AS SINGLE
DIM SHARED gCarYaw AS SINGLE
DIM SHARED gCarPitch AS SINGLE
DIM SHARED gCarRoadX AS SINGLE
DIM SHARED gCarX AS SINGLE
DIM SHARED gCarVX AS SINGLE
DIM SHARED gSteerVisual AS SINGLE
DIM SHARED gCarOnRoad AS _BYTE
DIM SHARED gCarDriveMode AS LONG
DIM SHARED gCarDriveZoneId AS LONG
DIM SHARED gCarDriveYLock AS SINGLE
DIM SHARED gNearestIndex AS LONG
DIM SHARED gRoadHalf AS SINGLE

DIM SHARED gCurrentGear AS LONG
DIM SHARED gEngineRPM AS DOUBLE
DIM SHARED gEngineSpeed AS DOUBLE
DIM SHARED gEngineLimiter AS _BYTE
DIM SHARED gThrottle AS _BYTE
DIM SHARED gLapCount AS LONG
DIM SHARED gPrevTrackIndex AS LONG
DIM SHARED gLapReady AS _BYTE
DIM SHARED gStuckTimer AS SINGLE
DIM SHARED gStuckPrompt AS _BYTE
DIM SHARED gEnginePhase1 AS DOUBLE
DIM SHARED gEnginePhase2 AS DOUBLE
DIM SHARED gEnginePhase3 AS DOUBLE
DIM SHARED gEngineSampleCount AS LONG
DIM SHARED gTunnelFX AS SINGLE
DIM SHARED gTunnelEchoPos AS LONG
DIM SHARED gTunnelEchoBuf(0 TO TUNNEL_ECHO_CAP - 1) AS SINGLE
DIM SHARED gFontBanner AS LONG
DIM SHARED gFontSign AS LONG

DIM oldTime AS SINGLE
DIM nowTime AS SINGLE
DIM dt AS SINGLE
DIM titleGear AS STRING

RANDOMIZE TIMER

screenHandle = _NEWIMAGE(SCR_W, SCR_H, 32)
SCREEN screenHandle

InitDemo

' Po CPU loading obrazovkach uz nechceme, aby QB64 2D surface
' obcas problikl pres OpenGL frame. Od teto chvile kresli monitor
' vyhradne Sub _GL. HUD, cockpit i loading progress uz jsou OpenGL.
_GLRENDER _ONLY
_AUTODISPLAY

' Main loop must not block on a manual _Display every tick. OpenGL presents
' automatically again after _AutoDisplay; this keeps input and sound service
' from being tied to a forced present wait.
gReady = -1
oldTime = TIMER

DO
    nowTime = TIMER

    IF nowTime >= oldTime THEN
        dt = nowTime - oldTime
    ELSE
        dt = (86400 - oldTime) + nowTime
    END IF

    IF dt > .1 THEN dt = .1

    oldTime = nowTime
    gTotalTime = gTotalTime + dt

    IF gSceneReady THEN
        UpdateGame dt
        UpdateEngineSound dt

        gTitleTimer = gTitleTimer + dt
        IF gTitleTimer >= .25 THEN
            gTitleTimer = 0

            SELECT CASE gCurrentGear
                CASE GEAR_REVERSE
                    titleGear = "R"
                CASE GEAR_NEUTRAL
                    titleGear = "N"
                CASE ELSE
                    titleGear = LTRIM$(STR$(gCurrentGear))
            END SELECT

            _TITLE "QB64PE Formula generated spline v0.51 no flat mouth | seed " + LTRIM$(STR$(gTrackSeed)) + " | gear " + titleGear + " | speed " + LTRIM$(STR$(INT(ABS(gCarSpeed) * SPEED_KMH_FACTOR))) + " km/h | RPM " + LTRIM$(STR$(INT(gEngineRPM))) + " | lap " + LTRIM$(STR$(gLapCount)) + " | ESC exits"
            IF gTrackBadCrossingCount > 0 THEN _TITLE "TRACK CROSSING ERROR: " + LTRIM$(STR$(gTrackBadCrossingCount)) + " invalid level crossings | ESC exits"
        END IF
    END IF

    _LIMIT 60
LOOP UNTIL _KEYDOWN(27)


END




' Sub ShowLoadStep: textovy vypis behem CPU faze nacitani bez LOCATE.

SUB ShowLoadStep (msgVal AS STRING)
    gLoadMessage = msgVal
    _DEST screenHandle
    CLS , _RGB32(8, 14, 22)
    _PRINTSTRING (32, 32), "QB64PE Formula loading"
    _PRINTSTRING (32, 64), msgVal
    _DISPLAY
    _TITLE msgVal
END SUB



' Sub ResetGLFrameState: sjednoti GL stav na zacatku kazdeho frame.
' Chrani pred prosvitanim stareho QB64 2D bufferu, zbylym scissorem,
' blendem, alpha-testem nebo zapnutymi client arrays z predchoziho pruchodu.

SUB ResetGLFrameState
    _GLVIEWPORT 0, 0, SCR_W, SCR_H
    _GLDISABLE _GL_SCISSOR_TEST
    _GLDISABLE _GL_BLEND
    _GLDISABLE _GL_ALPHA_TEST
    _GLDISABLE _GL_TEXTURE_2D
    _GLDISABLECLIENTSTATE _GL_VERTEX_ARRAY
    _GLDISABLECLIENTSTATE _GL_TEXTURE_COORD_ARRAY
    _GLDEPTHMASK _GL_TRUE
    _GLCOLOR4F 1, 1, 1, 1
    _GLLINEWIDTH 1
END SUB



' Sub SetDriveCamera: puvodni kamera pro geometrii prepoctenou pres WorldToView.

SUB SetDriveCamera
    DIM camY AS SINGLE
    DIM lookY AS SINGLE
    DIM upTilt AS SINGLE

    _GLMATRIXMODE _GL_MODELVIEW
    _GLLOADIDENTITY

    camY = 1.15
    IF ABS(gCarX) > gRoadHalf THEN camY = camY + SIN(gTotalTime * 48.0) * .025

    upTilt = -gSteerVisual * .055
    lookY = .62 + gCarPitch * 12.0

    gluLookAt 0, camY, 5.0, 0, lookY, -8.0, upTilt, 1, 0
END SUB



' Sub SetWorldCamera: world-space kamera pro chunk display-listy.

SUB SetWorldCamera
    DIM camY AS SINGLE
    DIM lookY AS SINGLE
    DIM upTilt AS SINGLE
    DIM fwdX AS SINGLE
    DIM fwdZ AS SINGLE
    DIM rightX AS SINGLE
    DIM rightZ AS SINGLE

    _GLMATRIXMODE _GL_MODELVIEW
    _GLLOADIDENTITY

    camY = 1.15
    IF ABS(gCarX) > gRoadHalf THEN camY = camY + SIN(gTotalTime * 48.0) * .025

    upTilt = -gSteerVisual * .055
    lookY = .62 + gCarPitch * 12.0

    fwdX = SIN(gCarYaw)
    fwdZ = COS(gCarYaw)
    rightX = COS(gCarYaw)
    rightZ = -SIN(gCarYaw)

    ' WorldToView maps the track world as a left-handed game space into
    ' OpenGL eye space. gluLookAt alone would mirror the horizontal axis
    ' for geometry kept in world coordinates, so the chunked scenery moved
    ' to the wrong side while turning. This pair matches the old WorldToView
    ' handedness: use an inverted up vector for gluLookAt, then restore the
    ' vertical axis in eye space.
    _GLSCALEF 1, -1, 1
    gluLookAt gCarWorldX, gCarWorldY + camY, gCarWorldZ, gCarWorldX + fwdX * 13.0, gCarWorldY + lookY, gCarWorldZ + fwdZ * 13.0, -rightX * upTilt, -1, -rightZ * upTilt
END SUB



' Sub DrawLoadingGL: jednoducha GL obrazovka pri kompilaci display-list chunku.

SUB DrawLoadingGL
    DIM progressVal AS SINGLE
    DIM barW AS SINGLE

    IF SCENE_CHUNK_COUNT > 0 THEN
        progressVal = gSceneBuildIndex / SCENE_CHUNK_COUNT
    ELSE
        progressVal = 1
    END IF
    IF progressVal < 0 THEN progressVal = 0
    IF progressVal > 1 THEN progressVal = 1

    _GLVIEWPORT 0, 0, SCR_W, SCR_H
    _GLCLEARCOLOR .03, .05, .08, 1
    _GLCLEAR _GL_COLOR_BUFFER_BIT OR _GL_DEPTH_BUFFER_BIT

    _GLMATRIXMODE _GL_PROJECTION
    _GLLOADIDENTITY
    _GLORTHO 0, SCR_W, SCR_H, 0, -1, 1
    _GLMATRIXMODE _GL_MODELVIEW
    _GLLOADIDENTITY

    _GLDISABLE _GL_DEPTH_TEST
    _GLDISABLE _GL_TEXTURE_2D
    _GLDISABLE _GL_BLEND

    _GLCOLOR3F .12, .16, .22
    _GLBEGIN _GL_QUADS
    _GLVERTEX2F 180, SCR_H * .5 - 18
    _GLVERTEX2F SCR_W - 180, SCR_H * .5 - 18
    _GLVERTEX2F SCR_W - 180, SCR_H * .5 + 18
    _GLVERTEX2F 180, SCR_H * .5 + 18
    _GLEND

    barW = (SCR_W - 380) * progressVal
    _GLCOLOR3F .80, .82, .70
    _GLBEGIN _GL_QUADS
    _GLVERTEX2F 190, SCR_H * .5 - 9
    _GLVERTEX2F 190 + barW, SCR_H * .5 - 9
    _GLVERTEX2F 190 + barW, SCR_H * .5 + 9
    _GLVERTEX2F 190, SCR_H * .5 + 9
    _GLEND
END SUB



' Sub InitSceneChunks: vygeneruje masivni statickou dekoraci podle chunku trate.

SUB InitSceneChunks
    DIM chunkIndex AS LONG
    DIM sideIndex AS LONG
    DIM slotIndex AS LONG
    DIM pointIndex AS LONG
    DIM sideSign AS SINGLE
    DIM objX AS SINGLE
    DIM objY AS SINGLE
    DIM objZ AS SINGLE
    DIM offVal AS SINGLE
    DIM lenVal AS SINGLE
    DIM widVal AS SINGLE
    DIM hVal AS SINGLE
    DIM texSlot AS LONG
    DIM auxVal AS SINGLE
    DIM colR AS SINGLE
    DIM colG AS SINGLE
    DIM colB AS SINGLE
    DIM panelLift AS SINGLE
    DIM roadDeckY AS SINGLE
    DIM objMinY AS SINGLE
    DIM objMaxY AS SINGLE

    FOR chunkIndex = 0 TO SCENE_CHUNK_COUNT - 1
        ResetSceneChunk chunkIndex
        pointIndex = (chunkIndex * TRACK_STEPS_PER_NODE) MOD trackCount
        gSceneChunk(chunkIndex).centerX = trackPath(pointIndex).x
        gSceneChunk(chunkIndex).centerY = trackPath(pointIndex).y
        gSceneChunk(chunkIndex).centerZ = trackPath(pointIndex).z
        gSceneChunk(chunkIndex).radius = 210.0
        gSceneChunk(chunkIndex).firstPoint = pointIndex
        FOR slotIndex = 0 TO SCENE_CHUNK_LOD_COUNT - 1
            gSceneChunk(chunkIndex).listId(slotIndex) = GLREF_SCENE_BASE + chunkIndex * SCENE_CHUNK_LOD_COUNT + slotIndex
        NEXT

        FOR sideIndex = 0 TO 1
            IF sideIndex = 0 THEN
                sideSign = -1
            ELSE
                sideSign = 1
            END IF

            FOR slotIndex = 0 TO SCENE_BUILDINGS_PER_SIDE - 1
                pointIndex = (chunkIndex * TRACK_STEPS_PER_NODE + slotIndex * 3 + sideIndex * 5) MOD trackCount
                offVal = trackPath(pointIndex).halfWidth + 74.0 + slotIndex * 32.0 + RND * 26.0
                objX = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sideSign + trackPath(pointIndex).tx * (RND * 46.0 - 23.0)
                objZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sideSign + trackPath(pointIndex).tz * (RND * 46.0 - 23.0)
                lenVal = 12.0 + RND * 22.0
                widVal = 10.0 + RND * 18.0
                hVal = 8.0 + RND * 36.0
                ObjFootGround objX, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, lenVal + 8.0, widVal + 8.0, objMinY, objMaxY
                objY = objMaxY
                texSlot = TEX_HOUSE0 + ((chunkIndex + slotIndex + sideIndex) AND 3)
                colR = .42 + RND * .32
                colG = .42 + RND * .32
                colB = .42 + RND * .32
                AddChunkObj chunkIndex, SCENE_OBJ_BUILDING, texSlot, objX, objY, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, lenVal, widVal, hVal, colR, colG, colB, objMinY
                AddWorldCollider objX, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, lenVal + 2.0, widVal + 2.0, objMinY - .5, objY + hVal + .8
            NEXT

            FOR slotIndex = 0 TO SCENE_BILLBOARDS_PER_SIDE - 1
                pointIndex = (chunkIndex * TRACK_STEPS_PER_NODE + slotIndex * 4 + sideIndex * 7 + 2) MOD trackCount
                offVal = trackPath(pointIndex).halfWidth + 24.0 + slotIndex * 10.0
                objX = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sideSign
                objZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sideSign
                GetGroundHeightAtWorld objX, objZ, objY
                lenVal = 13.0 + (slotIndex MOD 3) * 4.0
                hVal = 5.0 + (slotIndex MOD 2) * 1.4
                texSlot = TEX_BANNER0 + ((chunkIndex + slotIndex + sideIndex) MOD 6)
                auxVal = sideSign
                panelLift = 0
                roadDeckY = trackPath(pointIndex).y
                IF trackPath(pointIndex).bridgeMode = ROAD_BRIDGE OR roadDeckY - objY >= SUPPORT_MIN_HEIGHT THEN
                    panelLift = roadDeckY + SCENE_BILLBOARD_ROAD_CLEAR - (objY + SCENE_BILLBOARD_PANEL_BASE)
                    IF panelLift < 0 THEN panelLift = 0
                END IF

                ' widVal stores the panel lift for elevated road sections. The billboard
                ' legs still start on the grass and grow up to the lifted panel.
                AddChunkObj chunkIndex, SCENE_OBJ_BILLBOARD, texSlot, objX, objY + .2, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, lenVal, panelLift, hVal, 1, 1, 1, auxVal
            NEXT

            FOR slotIndex = 0 TO SCENE_TREECARDS_PER_SIDE - 1
                pointIndex = (chunkIndex * TRACK_STEPS_PER_NODE + slotIndex * 5 + sideIndex * 9 + 1) MOD trackCount
                offVal = trackPath(pointIndex).halfWidth + 42.0 + slotIndex * 22.0 + RND * 18.0
                objX = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sideSign
                objZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sideSign
                GetGroundHeightAtWorld objX, objZ, objY
                lenVal = 2.6 + RND * 2.2
                hVal = 5.0 + RND * 4.5
                AddChunkObj chunkIndex, SCENE_OBJ_TREECARD, TEX_TREE, objX, objY + .04, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, lenVal, .4, hVal, 1, 1, 1, sideSign
            NEXT
        NEXT

        IF (chunkIndex MOD 3) = 0 THEN
            pointIndex = (chunkIndex * TRACK_STEPS_PER_NODE + 4) MOD trackCount
            IF (chunkIndex AND 1) = 0 THEN
                sideSign = -1
            ELSE
                sideSign = 1
            END IF
            offVal = trackPath(pointIndex).halfWidth + 48.0 + RND * 16.0
            objX = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sideSign
            objZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sideSign
            GetGroundHeightAtWorld objX, objZ, objY
            lenVal = 42.0 + RND * 22.0
            widVal = 16.0 + RND * 6.0
            hVal = 11.0 + RND * 5.0
            AddChunkObj chunkIndex, SCENE_OBJ_STAND, 0, objX, objY + .05, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, lenVal, widVal, hVal, .58, .58, .60, sideSign
            AddWorldCollider objX, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, lenVal + 1.0, widVal + 1.0, objY - .2, objY + hVal + 1.0
        END IF

        IF (chunkIndex MOD 5) = 0 THEN
            pointIndex = (chunkIndex * TRACK_STEPS_PER_NODE + 7) MOD trackCount
            sideSign = 1
            IF (chunkIndex AND 2) <> 0 THEN sideSign = -1
            offVal = trackPath(pointIndex).halfWidth + 92.0 + RND * 34.0
            objX = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sideSign
            objZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sideSign
            lenVal = 38.0 + RND * 18.0
            widVal = 18.0 + RND * 12.0
            hVal = 7.0 + RND * 6.0
            ObjFootGround objX, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, lenVal + 8.0, widVal + 8.0, objMinY, objMaxY
            objY = objMaxY
            AddChunkObj chunkIndex, SCENE_OBJ_GARAGE, TEX_HOUSE3, objX, objY, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, lenVal, widVal, hVal, .36, .39, .42, objMinY
            AddWorldCollider objX, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, lenVal + 1.2, widVal + 1.2, objMinY - .5, objY + hVal + .8
        END IF

        gSceneChunk(chunkIndex).ready = -1
    NEXT

    gSceneDataReady = -1
    gSceneReady = 0
    gSceneBuildIndex = 0
    gLoadMessage = "Generating display lists..."
END SUB



' Sub ObjFootGround: vzorkuje teren pod orientovanym chunk objektem.
' Pouziva max jako skutecnou rovinu objektu a min jako spodek zakladu.

SUB ObjFootGround (cxVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, minGround AS SINGLE, maxGround AS SINGLE)
    DIM sampleIndex AS LONG
    DIM pxVal AS SINGLE
    DIM pzVal AS SINGLE
    DIM groundVal AS SINGLE
    DIM offLong AS SINGLE
    DIM offSide AS SINGLE
    DIM halfLen AS SINGLE
    DIM halfWid AS SINGLE
    DIM latX AS SINGLE
    DIM latZ AS SINGLE

    halfLen = lenVal * .5
    halfWid = widVal * .5
    latX = -dirZ
    latZ = dirX
    minGround = 1000000.0
    maxGround = -1000000.0

    FOR sampleIndex = 0 TO 8
        SELECT CASE sampleIndex
            CASE 0
                offLong = 0: offSide = 0
            CASE 1
                offLong = -halfLen: offSide = -halfWid
            CASE 2
                offLong = halfLen: offSide = -halfWid
            CASE 3
                offLong = halfLen: offSide = halfWid
            CASE 4
                offLong = -halfLen: offSide = halfWid
            CASE 5
                offLong = -halfLen: offSide = 0
            CASE 6
                offLong = halfLen: offSide = 0
            CASE 7
                offLong = 0: offSide = -halfWid
            CASE ELSE
                offLong = 0: offSide = halfWid
        END SELECT

        pxVal = cxVal + dirX * offLong + latX * offSide
        pzVal = czVal + dirZ * offLong + latZ * offSide
        GetGroundHeightAtWorld pxVal, pzVal, groundVal
        IF groundVal < minGround THEN minGround = groundVal
        IF groundVal > maxGround THEN maxGround = groundVal
    NEXT

    IF minGround > maxGround THEN
        GetGroundHeightAtWorld cxVal, czVal, groundVal
        minGround = groundVal
        maxGround = groundVal
    END IF
END SUB



' Sub ResetSceneChunk: vycisti jeden chunk a jeho dynamicka vnorena pole.

SUB ResetSceneChunk (chunkIndex AS LONG)
    DIM statIndex AS LONG

    IF chunkIndex < 0 OR chunkIndex >= SCENE_CHUNK_COUNT THEN EXIT SUB

    gSceneChunk(chunkIndex).ready = 0
    gSceneChunk(chunkIndex).built = 0
    gSceneChunk(chunkIndex).objCount = 0
    gSceneChunk(chunkIndex).objCap = 0
    gSceneChunk(chunkIndex).radius = 0
    FOR statIndex = 0 TO SCENE_CHUNK_LOD_COUNT - 1
        gSceneChunk(chunkIndex).listId(statIndex) = 0
    NEXT
    FOR statIndex = 0 TO 7
        gSceneChunk(chunkIndex).buildStat(statIndex) = 0
    NEXT
    REDIM gSceneChunk(chunkIndex).objKind(0 To 0) AS LONG
    REDIM gSceneChunk(chunkIndex).objTex(0 To 0) AS LONG
    REDIM gSceneChunk(chunkIndex).objData(0 To SCENE_OBJ_DATA_STRIDE - 1) AS SINGLE
END SUB



' Sub AddChunkObj: prida staticky objekt do dynamickych poli chunku.

SUB AddChunkObj (chunkIndex AS LONG, kindVal AS LONG, texSlot AS LONG, xVal AS SINGLE, yVal AS SINGLE, zVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, hVal AS SINGLE, colR AS SINGLE, colG AS SINGLE, colB AS SINGLE, auxVal AS SINGLE)
    DIM newCap AS LONG
    DIM dataPos AS LONG
    DIM objSlot AS LONG
    DIM blockVal AS _BYTE

    RockObjBlocked xVal, zVal, dirX, dirZ, lenVal, widVal, TUNNEL_ROCK_OBJECT_PAD, blockVal
    IF blockVal THEN EXIT SUB

    IF chunkIndex < 0 OR chunkIndex >= SCENE_CHUNK_COUNT THEN EXIT SUB

    IF gSceneChunk(chunkIndex).objCount >= gSceneChunk(chunkIndex).objCap THEN
        newCap = gSceneChunk(chunkIndex).objCap * 2
        IF newCap < 16 THEN newCap = 16
        REDIM _RETAIN gSceneChunk(chunkIndex).objKind(0 To newCap - 1) AS LONG
        REDIM _RETAIN gSceneChunk(chunkIndex).objTex(0 To newCap - 1) AS LONG
        REDIM _RETAIN gSceneChunk(chunkIndex).objData(0 To newCap * SCENE_OBJ_DATA_STRIDE - 1) AS SINGLE
        gSceneChunk(chunkIndex).objCap = newCap
    END IF

    objSlot = gSceneChunk(chunkIndex).objCount
    dataPos = objSlot * SCENE_OBJ_DATA_STRIDE
    gSceneChunk(chunkIndex).objKind(objSlot) = kindVal
    gSceneChunk(chunkIndex).objTex(objSlot) = texSlot
    gSceneChunk(chunkIndex).objData(dataPos + 0) = xVal
    gSceneChunk(chunkIndex).objData(dataPos + 1) = yVal
    gSceneChunk(chunkIndex).objData(dataPos + 2) = zVal
    gSceneChunk(chunkIndex).objData(dataPos + 3) = dirX
    gSceneChunk(chunkIndex).objData(dataPos + 4) = dirZ
    gSceneChunk(chunkIndex).objData(dataPos + 5) = lenVal
    gSceneChunk(chunkIndex).objData(dataPos + 6) = widVal
    gSceneChunk(chunkIndex).objData(dataPos + 7) = hVal
    gSceneChunk(chunkIndex).objData(dataPos + 8) = colR
    gSceneChunk(chunkIndex).objData(dataPos + 9) = colG
    gSceneChunk(chunkIndex).objData(dataPos + 10) = colB
    gSceneChunk(chunkIndex).objData(dataPos + 11) = auxVal
    gSceneChunk(chunkIndex).objCount = gSceneChunk(chunkIndex).objCount + 1
END SUB



' Sub BuildNextSceneChunkList: kompiluje jeden chunk za frame behem nacitani.

SUB BuildNextSceneChunkList
    IF gSceneDataReady = 0 THEN EXIT SUB
    IF gSceneReady THEN EXIT SUB

    IF gSceneBuildIndex < SCENE_CHUNK_COUNT THEN
        gLoadMessage = "Generating buildings, stands and billboards " + LTRIM$(STR$(gSceneBuildIndex + 1)) + "/" + LTRIM$(STR$(SCENE_CHUNK_COUNT))
        _TITLE gLoadMessage
        BuildSceneChunkLists gSceneBuildIndex
        gSceneBuildIndex = gSceneBuildIndex + 1
    ELSE
        gSceneReady = -1
        gLoadMessage = "Starting race..."
        _TITLE gLoadMessage
    END IF
END SUB



' Sub BuildSceneChunkLists: vytvori LOD display-listy jednoho chunku.

SUB BuildSceneChunkLists (chunkIndex AS LONG)
    DIM lodVal AS LONG
    DIM texSlot AS LONG

    IF chunkIndex < 0 OR chunkIndex >= SCENE_CHUNK_COUNT THEN EXIT SUB
    IF gSceneChunk(chunkIndex).ready = 0 THEN EXIT SUB

    FOR lodVal = 0 TO SCENE_CHUNK_LOD_COUNT - 1
        _GLNEWLIST gSceneChunk(chunkIndex).listId(lodVal), _GL_COMPILE

        _GLDISABLE _GL_TEXTURE_2D
        _GLDISABLE _GL_BLEND
        _GLDISABLE _GL_ALPHA_TEST
        EmitChunkSolidPass chunkIndex, lodVal

        _GLCOLOR3F 1, 1, 1

        _GLENABLE _GL_TEXTURE_2D
        _GLENABLE _GL_ALPHA_TEST
        _GLALPHAFUNC _GL_GREATER, .25
        _GLBINDTEXTURE _GL_TEXTURE_2D, tex(TEX_TREE).glId
        EmitChunkTexturedPass chunkIndex, lodVal, TEX_TREE

        _GLDISABLE _GL_ALPHA_TEST
        FOR texSlot = TEX_BANNER0 TO TEX_BANNER5
            _GLENABLE _GL_TEXTURE_2D
            _GLBINDTEXTURE _GL_TEXTURE_2D, tex(texSlot).glId
            EmitChunkTexturedPass chunkIndex, lodVal, texSlot
        NEXT

        FOR texSlot = TEX_HOUSE0 TO TEX_HOUSE3
            _GLENABLE _GL_TEXTURE_2D
            _GLBINDTEXTURE _GL_TEXTURE_2D, tex(texSlot).glId
            EmitChunkTexturedPass chunkIndex, lodVal, texSlot
        NEXT

        _GLDISABLE _GL_ALPHA_TEST
        _GLDISABLE _GL_TEXTURE_2D
        _GLENDLIST
    NEXT

    gSceneChunk(chunkIndex).built = -1
END SUB



' Sub EmitChunkSolidPass: netexturovana cast chunku.

SUB EmitChunkSolidPass (chunkIndex AS LONG, lodVal AS LONG)
    DIM objSlot AS LONG
    DIM dataPos AS LONG

    FOR objSlot = 0 TO gSceneChunk(chunkIndex).objCount - 1
        dataPos = objSlot * SCENE_OBJ_DATA_STRIDE
        EmitChunkObjSolid gSceneChunk(chunkIndex).objKind(objSlot), dataPos, lodVal, chunkIndex
    NEXT
END SUB



' Sub EmitChunkTexturedPass: texturovana cast chunku seskupena podle textury.

SUB EmitChunkTexturedPass (chunkIndex AS LONG, lodVal AS LONG, texSlot AS LONG)
    DIM objSlot AS LONG
    DIM dataPos AS LONG

    FOR objSlot = 0 TO gSceneChunk(chunkIndex).objCount - 1
        IF gSceneChunk(chunkIndex).objTex(objSlot) = texSlot THEN
            dataPos = objSlot * SCENE_OBJ_DATA_STRIDE
            EmitChunkObjTextured gSceneChunk(chunkIndex).objKind(objSlot), dataPos, lodVal, chunkIndex
        END IF
    NEXT
END SUB



' Sub EmitChunkObjSolid: netexturovane doplnky jednoho objektu.

SUB EmitChunkObjSolid (kindVal AS LONG, dataPos AS LONG, lodVal AS LONG, chunkIndex AS LONG)
    DIM xVal AS SINGLE
    DIM yVal AS SINGLE
    DIM zVal AS SINGLE
    DIM dirX AS SINGLE
    DIM dirZ AS SINGLE
    DIM lenVal AS SINGLE
    DIM widVal AS SINGLE
    DIM hVal AS SINGLE
    DIM colR AS SINGLE
    DIM colG AS SINGLE
    DIM colB AS SINGLE
    DIM sideSign AS SINGLE

    xVal = gSceneChunk(chunkIndex).objData(dataPos + 0)
    yVal = gSceneChunk(chunkIndex).objData(dataPos + 1)
    zVal = gSceneChunk(chunkIndex).objData(dataPos + 2)
    dirX = gSceneChunk(chunkIndex).objData(dataPos + 3)
    dirZ = gSceneChunk(chunkIndex).objData(dataPos + 4)
    lenVal = gSceneChunk(chunkIndex).objData(dataPos + 5)
    widVal = gSceneChunk(chunkIndex).objData(dataPos + 6)
    hVal = gSceneChunk(chunkIndex).objData(dataPos + 7)
    colR = gSceneChunk(chunkIndex).objData(dataPos + 8)
    colG = gSceneChunk(chunkIndex).objData(dataPos + 9)
    colB = gSceneChunk(chunkIndex).objData(dataPos + 10)
    sideSign = gSceneChunk(chunkIndex).objData(dataPos + 11)

    SELECT CASE kindVal
        CASE SCENE_OBJ_BUILDING
            IF sideSign < yVal - .05 THEN EmitBlockWorld xVal, sideSign - .28, zVal, dirX, dirZ, lenVal + 7.0, widVal + 7.0, yVal - sideSign + .35, .30, .30, .31
            IF lodVal = SCENE_LOD_FAR THEN
                EmitBlockWorld xVal, yVal, zVal, dirX, dirZ, lenVal, widVal, hVal, colR * .70, colG * .70, colB * .70
            ELSE
                EmitTopWorld xVal, yVal + hVal, zVal, dirX, dirZ, lenVal, widVal, colR * .55, colG * .55, colB * .55
            END IF
        CASE SCENE_OBJ_BILLBOARD
            IF lodVal <> SCENE_LOD_FAR THEN
                EmitBlockWorld xVal - dirX * lenVal * .46, yVal - .55, zVal - dirZ * lenVal * .46, dirX, dirZ, .35, .35, hVal + 1.35 + widVal, .10, .10, .10
                EmitBlockWorld xVal + dirX * lenVal * .46, yVal - .55, zVal + dirZ * lenVal * .46, dirX, dirZ, .35, .35, hVal + 1.35 + widVal, .10, .10, .10
            END IF
        CASE SCENE_OBJ_STAND
            EmitStandWorld xVal, yVal, zVal, dirX, dirZ, lenVal, widVal, hVal, lodVal, sideSign
        CASE SCENE_OBJ_GARAGE
            IF sideSign < yVal - .05 THEN EmitBlockWorld xVal, sideSign - .28, zVal, dirX, dirZ, lenVal + 7.0, widVal + 7.0, yVal - sideSign + .35, .29, .29, .30
            IF lodVal = SCENE_LOD_FAR THEN
                EmitBlockWorld xVal, yVal, zVal, dirX, dirZ, lenVal, widVal, hVal, colR, colG, colB
            ELSE
                EmitTopWorld xVal, yVal + hVal, zVal, dirX, dirZ, lenVal, widVal, .22, .24, .26
            END IF
    END SELECT
END SUB



' Sub EmitChunkObjTextured: texturovana plocha jednoho objektu.

SUB EmitChunkObjTextured (kindVal AS LONG, dataPos AS LONG, lodVal AS LONG, chunkIndex AS LONG)
    DIM xVal AS SINGLE
    DIM yVal AS SINGLE
    DIM zVal AS SINGLE
    DIM dirX AS SINGLE
    DIM dirZ AS SINGLE
    DIM lenVal AS SINGLE
    DIM widVal AS SINGLE
    DIM hVal AS SINGLE
    DIM sideSign AS SINGLE

    xVal = gSceneChunk(chunkIndex).objData(dataPos + 0)
    yVal = gSceneChunk(chunkIndex).objData(dataPos + 1)
    zVal = gSceneChunk(chunkIndex).objData(dataPos + 2)
    dirX = gSceneChunk(chunkIndex).objData(dataPos + 3)
    dirZ = gSceneChunk(chunkIndex).objData(dataPos + 4)
    lenVal = gSceneChunk(chunkIndex).objData(dataPos + 5)
    widVal = gSceneChunk(chunkIndex).objData(dataPos + 6)
    hVal = gSceneChunk(chunkIndex).objData(dataPos + 7)
    sideSign = gSceneChunk(chunkIndex).objData(dataPos + 11)

    SELECT CASE kindVal
        CASE SCENE_OBJ_BUILDING, SCENE_OBJ_GARAGE
            IF lodVal <> SCENE_LOD_FAR THEN EmitTexBoxWorld xVal, yVal, zVal, dirX, dirZ, lenVal, widVal, hVal
        CASE SCENE_OBJ_BILLBOARD
            IF lodVal <> SCENE_LOD_FAR OR lenVal >= 16.0 THEN EmitBillboardWorld xVal, yVal + .75 + widVal, zVal, dirX, dirZ, lenVal, hVal, sideSign < 0
        CASE SCENE_OBJ_TREECARD
            IF lodVal <> SCENE_LOD_FAR THEN EmitTreeCardWorld xVal, yVal, zVal, dirX, dirZ, lenVal, hVal
    END SELECT
END SUB



' Sub EmitBlockWorld: orientovany kvadr ve svetovych souradnicich.

SUB EmitBlockWorld (cxVal AS SINGLE, cyVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, hVal AS SINGLE, colR AS SINGLE, colG AS SINGLE, colB AS SINGLE)
    DIM latX AS SINGLE
    DIM latZ AS SINGLE
    DIM hLen AS SINGLE
    DIM hWid AS SINGLE
    DIM x0 AS SINGLE
    DIM z0 AS SINGLE
    DIM x1 AS SINGLE
    DIM z1 AS SINGLE
    DIM x2 AS SINGLE
    DIM z2 AS SINGLE
    DIM x3 AS SINGLE
    DIM z3 AS SINGLE
    DIM y0 AS SINGLE
    DIM y1 AS SINGLE

    IF lenVal <= 0 OR widVal <= 0 OR hVal <= 0 THEN EXIT SUB

    latX = -dirZ
    latZ = dirX
    hLen = lenVal * .5
    hWid = widVal * .5
    y0 = cyVal
    y1 = cyVal + hVal

    x0 = cxVal - dirX * hLen - latX * hWid: z0 = czVal - dirZ * hLen - latZ * hWid
    x1 = cxVal + dirX * hLen - latX * hWid: z1 = czVal + dirZ * hLen - latZ * hWid
    x2 = cxVal + dirX * hLen + latX * hWid: z2 = czVal + dirZ * hLen + latZ * hWid
    x3 = cxVal - dirX * hLen + latX * hWid: z3 = czVal - dirZ * hLen + latZ * hWid

    _GLCOLOR3F colR * .72, colG * .72, colB * .72
    _GLBEGIN _GL_QUADS
    _GLVERTEX3F x0, y0, z0: _GLVERTEX3F x1, y0, z1: _GLVERTEX3F x1, y1, z1: _GLVERTEX3F x0, y1, z0
    _GLVERTEX3F x1, y0, z1: _GLVERTEX3F x2, y0, z2: _GLVERTEX3F x2, y1, z2: _GLVERTEX3F x1, y1, z1
    _GLVERTEX3F x2, y0, z2: _GLVERTEX3F x3, y0, z3: _GLVERTEX3F x3, y1, z3: _GLVERTEX3F x2, y1, z2
    _GLVERTEX3F x3, y0, z3: _GLVERTEX3F x0, y0, z0: _GLVERTEX3F x0, y1, z0: _GLVERTEX3F x3, y1, z3
    _GLEND

    _GLCOLOR3F colR, colG, colB
    _GLBEGIN _GL_QUADS
    _GLVERTEX3F x0, y1, z0: _GLVERTEX3F x1, y1, z1: _GLVERTEX3F x2, y1, z2: _GLVERTEX3F x3, y1, z3
    _GLEND
END SUB



' Sub EmitTopWorld: jen strecha/top plocha world kvadru.

SUB EmitTopWorld (cxVal AS SINGLE, cyVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, colR AS SINGLE, colG AS SINGLE, colB AS SINGLE)
    DIM latX AS SINGLE
    DIM latZ AS SINGLE
    DIM hLen AS SINGLE
    DIM hWid AS SINGLE

    latX = -dirZ
    latZ = dirX
    hLen = lenVal * .5
    hWid = widVal * .5

    _GLCOLOR3F colR, colG, colB
    _GLBEGIN _GL_QUADS
    _GLVERTEX3F cxVal - dirX * hLen - latX * hWid, cyVal, czVal - dirZ * hLen - latZ * hWid
    _GLVERTEX3F cxVal + dirX * hLen - latX * hWid, cyVal, czVal + dirZ * hLen - latZ * hWid
    _GLVERTEX3F cxVal + dirX * hLen + latX * hWid, cyVal, czVal + dirZ * hLen + latZ * hWid
    _GLVERTEX3F cxVal - dirX * hLen + latX * hWid, cyVal, czVal - dirZ * hLen + latZ * hWid
    _GLEND
END SUB



' Sub EmitTexWallWorld: texturovana svisla world stena, textura musi byt bindnuta.

SUB EmitTexWallWorld (x0 AS SINGLE, z0 AS SINGLE, x1 AS SINGLE, z1 AS SINGLE, y0 AS SINGLE, y1 AS SINGLE, flipTex AS _BYTE)
    _GLCOLOR3F 1, 1, 1
    _GLBEGIN _GL_QUADS
    IF flipTex THEN
        _GLTEXCOORD2F 1, 1: _GLVERTEX3F x0, y0, z0
        _GLTEXCOORD2F 0, 1: _GLVERTEX3F x1, y0, z1
        _GLTEXCOORD2F 0, 0: _GLVERTEX3F x1, y1, z1
        _GLTEXCOORD2F 1, 0: _GLVERTEX3F x0, y1, z0
    ELSE
        _GLTEXCOORD2F 0, 1: _GLVERTEX3F x0, y0, z0
        _GLTEXCOORD2F 1, 1: _GLVERTEX3F x1, y0, z1
        _GLTEXCOORD2F 1, 0: _GLVERTEX3F x1, y1, z1
        _GLTEXCOORD2F 0, 0: _GLVERTEX3F x0, y1, z0
    END IF
    _GLEND
END SUB



' Sub EmitTexBoxWorld: ctyri texturovane fasady world kvadru.

SUB EmitTexBoxWorld (cxVal AS SINGLE, cyVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, hVal AS SINGLE)
    DIM latX AS SINGLE
    DIM latZ AS SINGLE
    DIM hLen AS SINGLE
    DIM hWid AS SINGLE
    DIM x0 AS SINGLE
    DIM z0 AS SINGLE
    DIM x1 AS SINGLE
    DIM z1 AS SINGLE
    DIM x2 AS SINGLE
    DIM z2 AS SINGLE
    DIM x3 AS SINGLE
    DIM z3 AS SINGLE

    latX = -dirZ
    latZ = dirX
    hLen = lenVal * .5
    hWid = widVal * .5

    x0 = cxVal - dirX * hLen - latX * hWid: z0 = czVal - dirZ * hLen - latZ * hWid
    x1 = cxVal + dirX * hLen - latX * hWid: z1 = czVal + dirZ * hLen - latZ * hWid
    x2 = cxVal + dirX * hLen + latX * hWid: z2 = czVal + dirZ * hLen + latZ * hWid
    x3 = cxVal - dirX * hLen + latX * hWid: z3 = czVal - dirZ * hLen + latZ * hWid

    EmitTexWallWorld x0, z0, x1, z1, cyVal, cyVal + hVal, 0
    EmitTexWallWorld x1, z1, x2, z2, cyVal, cyVal + hVal, 0
    EmitTexWallWorld x2, z2, x3, z3, cyVal, cyVal + hVal, 0
    EmitTexWallWorld x3, z3, x0, z0, cyVal, cyVal + hVal, 0
END SUB



' Sub EmitBillboardWorld: staticky world billboard.

SUB EmitBillboardWorld (cxVal AS SINGLE, cyVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, widthVal AS SINGLE, heightVal AS SINGLE, flipTex AS _BYTE)
    DIM hLen AS SINGLE

    hLen = widthVal * .5
    EmitTexWallWorld cxVal - dirX * hLen, czVal - dirZ * hLen, cxVal + dirX * hLen, czVal + dirZ * hLen, cyVal, cyVal + heightVal, flipTex
END SUB



' Sub EmitTreeCardWorld: strom jako texturovana karta v chunk display-listu.

SUB EmitTreeCardWorld (cxVal AS SINGLE, cyVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, widthVal AS SINGLE, heightVal AS SINGLE)
    DIM hLen AS SINGLE

    hLen = widthVal * .5
    EmitTexWallWorld cxVal - dirX * hLen, czVal - dirZ * hLen, cxVal + dirX * hLen, czVal + dirZ * hLen, cyVal, cyVal + heightVal, 0
END SUB



' Sub EmitStandWorld: LOD tribuna s bocnimi stenami a levnym davem.

SUB EmitStandWorld (cxVal AS SINGLE, cyVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, hVal AS SINGLE, lodVal AS LONG, sideSign AS SINGLE)
    DIM latX AS SINGLE
    DIM latZ AS SINGLE
    DIM rowIndex AS LONG
    DIM rowCount AS LONG
    DIM rowW AS SINGLE
    DIM rowY AS SINGLE
    DIM rowShift AS SINGLE
    DIM sideWallH AS SINGLE
    DIM crowdSlot AS LONG
    DIM crowdCount AS LONG
    DIM crowdStep AS SINGLE
    DIM crowdShift AS SINGLE
    DIM patchLen AS SINGLE
    DIM patchH AS SINGLE
    DIM crowdR AS SINGLE
    DIM crowdG AS SINGLE
    DIM crowdB AS SINGLE

    latX = -dirZ * sideSign
    latZ = dirX * sideSign

    IF lodVal = SCENE_LOD_FAR THEN
        EmitBlockWorld cxVal, cyVal, czVal, dirX, dirZ, lenVal, widVal, hVal * .55, .38, .38, .42
        EmitBlockWorld cxVal, cyVal + hVal * .56, czVal, dirX, dirZ, lenVal * .86, widVal * .32, .45, .56, .16, .12
        EXIT SUB
    END IF

    EmitBlockWorld cxVal, cyVal, czVal, dirX, dirZ, lenVal, widVal, hVal * .22, .45, .45, .48

    sideWallH = hVal * .70
    IF lodVal = SCENE_LOD_NEAR THEN sideWallH = hVal * .82

    ' End walls. Without these the grandstand looked like a floating stair comb.
    EmitBlockWorld cxVal - dirX * (lenVal * .5 - .42), cyVal + hVal * .22, czVal - dirZ * (lenVal * .5 - .42), latX, latZ, widVal * .96, .84, sideWallH, .31, .31, .35
    EmitBlockWorld cxVal + dirX * (lenVal * .5 - .42), cyVal + hVal * .22, czVal + dirZ * (lenVal * .5 - .42), latX, latZ, widVal * .96, .84, sideWallH, .31, .31, .35

    ' Low front safety wall and rear wall.
    EmitBlockWorld cxVal + latX * (-widVal * .46), cyVal + hVal * .24, czVal + latZ * (-widVal * .46), dirX, dirZ, lenVal * .94, .55, hVal * .22, .16, .16, .17
    EmitBlockWorld cxVal + latX * (widVal * .46), cyVal + hVal * .34, czVal + latZ * (widVal * .46), dirX, dirZ, lenVal * .94, .70, hVal * .60, .12, .12, .13

    IF lodVal = SCENE_LOD_NEAR THEN
        rowCount = 6
        crowdCount = 9
        patchH = .72
    ELSE
        rowCount = 4
        crowdCount = 5
        patchH = .55
    END IF
    IF rowCount < 1 THEN rowCount = 1
    IF crowdCount < 1 THEN crowdCount = 1

    rowW = widVal / rowCount
    crowdStep = lenVal * .78 / crowdCount
    patchLen = crowdStep * .52

    FOR rowIndex = 0 TO rowCount - 1
        rowY = cyVal + hVal * .22 + rowIndex * (hVal * .10)
        rowShift = -widVal * .42 + rowIndex * rowW
        EmitBlockWorld cxVal + latX * rowShift, rowY, czVal + latZ * rowShift, dirX, dirZ, lenVal * .92, rowW * .72, .55, .72, .12 + rowIndex * .04, .10

        FOR crowdSlot = 0 TO crowdCount - 1
            crowdShift = -lenVal * .39 + (crowdSlot + .5) * crowdStep
            SELECT CASE (rowIndex + crowdSlot) MOD 6
                CASE 0
                    crowdR = .86: crowdG = .12: crowdB = .10
                CASE 1
                    crowdR = .10: crowdG = .25: crowdB = .88
                CASE 2
                    crowdR = .90: crowdG = .78: crowdB = .12
                CASE 3
                    crowdR = .10: crowdG = .70: crowdB = .26
                CASE 4
                    crowdR = .90: crowdG = .90: crowdB = .90
                CASE ELSE
                    crowdR = .18: crowdG = .18: crowdB = .20
            END SELECT

            EmitBlockWorld cxVal + dirX * crowdShift + latX * (rowShift + rowW * .10), rowY + .58, czVal + dirZ * crowdShift + latZ * (rowShift + rowW * .10), dirX, dirZ, patchLen, rowW * .20, patchH, crowdR, crowdG, crowdB
        NEXT
    NEXT

    EmitTrackFence cxVal + latX * (-widVal * .5 - STAND_FENCE_GAP), cyVal + .08, czVal + latZ * (-widVal * .5 - STAND_FENCE_GAP), dirX, dirZ, latX, latZ, lenVal * .98
END SUB



' Sub EmitTrackFence: jednoduchy drateny plot pred tribunou v display-listu.

SUB EmitTrackFence (cxVal AS SINGLE, cyVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, faceX AS SINGLE, faceZ AS SINGLE, lenVal AS SINGLE)
    DIM postIndex AS LONG
    DIM postCount AS LONG
    DIM lineIndex AS LONG
    DIM lineCount AS LONG
    DIM shiftVal AS SINGLE
    DIM postStep AS SINGLE
    DIM lineStep AS SINGLE

    IF lenVal < 2.0 THEN EXIT SUB

    postStep = STAND_FENCE_POST_STEP
    postCount = INT(lenVal / postStep + .5)
    IF postCount < 2 THEN postCount = 2
    lineStep = postStep * .5
    lineCount = INT(lenVal / lineStep + .5)
    IF lineCount < 3 THEN lineCount = 3

    EmitBlockWorld cxVal, cyVal + 1.00, czVal, dirX, dirZ, lenVal, .10, .12, .54, .54, .56
    EmitBlockWorld cxVal, cyVal + STAND_FENCE_HEIGHT - .12, czVal, dirX, dirZ, lenVal, .10, .12, .58, .58, .60

    FOR postIndex = 0 TO postCount
        shiftVal = -lenVal * .5 + postIndex * (lenVal / postCount)
        EmitBlockWorld cxVal + dirX * shiftVal, cyVal, czVal + dirZ * shiftVal, faceX, faceZ, .14, .14, STAND_FENCE_HEIGHT, .46, .46, .48
    NEXT

    FOR lineIndex = 0 TO lineCount
        shiftVal = -lenVal * .5 + lineIndex * (lenVal / lineCount)
        EmitBlockWorld cxVal + dirX * shiftVal, cyVal + .18, czVal + dirZ * shiftVal, faceX, faceZ, .03, .03, STAND_FENCE_HEIGHT - .36, .36, .36, .38
    NEXT
END SUB



' Sub UpdateSceneViewChunk: stabilizuje zakladni chunk pro kresleni.
' Bez hystereze muze gNearestIndex na hranici segmentu preskakovat tam a
' zpet, coz vzdalenym budovam dela bliknuti dovnitr/ven.

SUB UpdateSceneViewChunk
    DIM rawChunk AS LONG
    DIM localStep AS LONG
    DIM nextChunk AS LONG
    DIM prevChunk AS LONG
    DIM diffVal AS LONG

    IF gSceneReady = 0 THEN EXIT SUB

    rawChunk = gNearestIndex \ TRACK_STEPS_PER_NODE
    IF rawChunk < 0 THEN rawChunk = 0
    IF rawChunk >= SCENE_CHUNK_COUNT THEN rawChunk = rawChunk MOD SCENE_CHUNK_COUNT
    localStep = gNearestIndex - rawChunk * TRACK_STEPS_PER_NODE

    IF gSceneViewInit = 0 THEN
        gSceneViewChunk = rawChunk
        gSceneViewInit = -1
        EXIT SUB
    END IF

    nextChunk = gSceneViewChunk + 1
    IF nextChunk >= SCENE_CHUNK_COUNT THEN nextChunk = 0
    prevChunk = gSceneViewChunk - 1
    IF prevChunk < 0 THEN prevChunk = SCENE_CHUNK_COUNT - 1

    IF rawChunk = nextChunk THEN
        IF localStep >= 7 THEN gSceneViewChunk = nextChunk
    ELSEIF rawChunk = prevChunk THEN
        IF localStep <= 4 THEN gSceneViewChunk = prevChunk
    ELSEIF rawChunk <> gSceneViewChunk THEN
        diffVal = ABS(rawChunk - gSceneViewChunk)
        IF diffVal > SCENE_CHUNK_COUNT \ 2 THEN diffVal = SCENE_CHUNK_COUNT - diffVal
        IF diffVal > 2 THEN gSceneViewChunk = rawChunk
    END IF
END SUB



' Sub DrawWorldSceneChunks: vykresli jen okoli aktualniho chunku trate.

SUB DrawWorldSceneChunks
    DIM relIndex AS LONG
    DIM chunkIndex AS LONG
    DIM lodVal AS LONG
    DIM absRel AS LONG
    DIM drawChunk AS LONG

    IF gSceneReady = 0 THEN EXIT SUB

    UpdateSceneViewChunk
    drawChunk = gSceneViewChunk

    _GLDISABLE _GL_BLEND
    _GLDEPTHMASK _GL_TRUE

    FOR relIndex = -SCENE_CHUNK_BACK TO SCENE_CHUNK_FRONT
        chunkIndex = drawChunk + relIndex
        DO WHILE chunkIndex < 0
            chunkIndex = chunkIndex + SCENE_CHUNK_COUNT
        LOOP
        DO WHILE chunkIndex >= SCENE_CHUNK_COUNT
            chunkIndex = chunkIndex - SCENE_CHUNK_COUNT
        LOOP

        absRel = ABS(relIndex)
        IF absRel <= 3 THEN
            lodVal = SCENE_LOD_NEAR
        ELSEIF absRel <= 8 THEN
            lodVal = SCENE_LOD_MID
        ELSE
            lodVal = SCENE_LOD_FAR
        END IF

        IF gSceneChunk(chunkIndex).built THEN _GLCALLLIST gSceneChunk(chunkIndex).listId(lodVal)
    NEXT

    _GLDISABLE _GL_ALPHA_TEST
    _GLDISABLE _GL_TEXTURE_2D
END SUB



' Sub InitEngineSound: pripravi zvukovy buffer a zakladni stav syntetickeho motoru.

SUB InitEngineSound
    gCurrentGear = GEAR_FIRST
    gEngineRPM = ENGINE_IDLE_RPM
    gEngineSpeed = 0
    gEngineLimiter = 0
    gThrottle = 0
    gEnginePhase1 = 0
    gEnginePhase2 = 0
    gEnginePhase3 = 0
    gEngineSampleCount = 0
    gTunnelFX = 0
    gTunnelEchoPos = 0
    gTunnelHillOn = 0
    gTunnelHillPeak = 0
    gTunnelRock.active = 0
END SUB



' Sub GetGearRatio: vrati prevodovy pomer pro R/N/1..8.

SUB GetGearRatio (gearVal AS LONG, ratioVal AS DOUBLE)
    SELECT CASE gearVal
        CASE 1
            ratioVal = 220.0
        CASE 2
            ratioVal = 180.0
        CASE 3
            ratioVal = 150.0
        CASE 4
            ratioVal = 125.0
        CASE 5
            ratioVal = 105.0
        CASE 6
            ratioVal = 92.0
        CASE 7
            ratioVal = 84.0
        CASE 8
            ratioVal = 77.0
        CASE ELSE
            ratioVal = 0.0
    END SELECT
END SUB



' Sub InitFonts: nacte nebo nastavi fonty pouzite pro HUD, cedule a billboardy.

SUB InitFonts
    gFontBanner = _LOADFONT("C:\Windows\Fonts\arial.ttf", 28)
    IF gFontBanner <= 0 THEN gFontBanner = _LOADFONT("arial.ttf", 28)

    gFontSign = _LOADFONT("C:\Windows\Fonts\arialbd.ttf", 52)
    IF gFontSign <= 0 THEN gFontSign = _LOADFONT("C:\Windows\Fonts\arial.ttf", 52)
    IF gFontSign <= 0 THEN gFontSign = _LOADFONT("arial.ttf", 52)
END SUB



' Sub UpdateEngineSound: prubezne doplnuje zvuk motoru podle rychlosti a plynu.

SUB UpdateEngineSound (dt AS SINGLE)
    DIM ratioVal AS DOUBLE
    DIM rpmVal AS DOUBLE
    DIM freq1 AS DOUBLE
    DIM freq2 AS DOUBLE
    DIM freq3 AS DOUBLE
    DIM sampleVal AS DOUBLE
    DIM mixVal AS DOUBLE
    DIM speedAbsVal AS DOUBLE
    DIM followStep AS DOUBLE
    DIM targetSpeed AS DOUBLE
    DIM dryVal AS DOUBLE
    DIM delayedVal AS DOUBLE
    DIM echoWrite AS DOUBLE
    DIM echoFX AS DOUBLE
    DIM echoNearVal AS DOUBLE
    DIM echoNearPos AS LONG

    IF gCurrentGear < GEAR_REVERSE THEN gCurrentGear = GEAR_REVERSE
    IF gCurrentGear > GEAR_LAST THEN gCurrentGear = GEAR_LAST

    IF gCurrentGear = GEAR_REVERSE THEN
        ratioVal = GEAR_REVERSE_RATIO
    ELSE
        GetGearRatio gCurrentGear, ratioVal
    END IF

    targetSpeed = ABS(gCarSpeed)

    IF targetSpeed > gEngineSpeed THEN
        followStep = dt * ENGINE_SPEED_RISE
    ELSE
        followStep = dt * ENGINE_SPEED_FALL
    END IF

    IF followStep > 1.0 THEN followStep = 1.0
    gEngineSpeed = gEngineSpeed + (targetSpeed - gEngineSpeed) * followStep

    speedAbsVal = gEngineSpeed

    IF gCurrentGear = GEAR_NEUTRAL THEN
        IF gThrottle THEN
            rpmVal = ENGINE_IDLE_RPM + (ENGINE_MAX_RPM - ENGINE_IDLE_RPM) * .58
        ELSE
            rpmVal = ENGINE_IDLE_RPM + SIN(gTotalTime * 9.0) * 80.0
        END IF
    ELSE
        rpmVal = speedAbsVal * ratioVal + ENGINE_IDLE_RPM
    END IF

    IF rpmVal > ENGINE_MAX_RPM THEN
        rpmVal = ENGINE_MAX_RPM
        gEngineLimiter = -1
    END IF

    IF gThrottle = 0 AND rpmVal < ENGINE_IDLE_RPM + 350.0 THEN rpmVal = ENGINE_IDLE_RPM + SIN(gTotalTime * 9.0) * 80.0

    gEngineRPM = rpmVal

    freq1 = (rpmVal * ENGINE_CYLINDERS) / 120.0
    freq2 = freq1 / 2.0
    freq3 = freq1 / 5.0

    DO WHILE _SNDRAWLEN < ENGINE_BUFFER_TARGET
        gEngineSampleCount = (gEngineSampleCount + 1) MOD 1200

        gEnginePhase1 = gEnginePhase1 + (2.0 * freq1 / ENGINE_SAMPLE_RATE)
        IF gEnginePhase1 > 1.0 THEN gEnginePhase1 = gEnginePhase1 - 2.0

        gEnginePhase2 = gEnginePhase2 + (2.0 * freq2 / ENGINE_SAMPLE_RATE)
        IF gEnginePhase2 > 1.0 THEN gEnginePhase2 = gEnginePhase2 - 2.0

        gEnginePhase3 = gEnginePhase3 + (2.0 * freq3 / ENGINE_SAMPLE_RATE)
        IF gEnginePhase3 > 1.0 THEN gEnginePhase3 = gEnginePhase3 - 2.0

        mixVal = gEnginePhase1 * .38 + gEnginePhase2 * .34 + gEnginePhase3 * .28
        sampleVal = mixVal * ENGINE_VOLUME

        IF gEngineLimiter THEN
            IF (gEngineSampleCount \ 210) MOD 2 = 0 THEN
                sampleVal = 0
                IF RND > .78 THEN sampleVal = (RND * 2.0 - 1.0) * .48
            END IF
        END IF

        dryVal = sampleVal
        delayedVal = gTunnelEchoBuf(gTunnelEchoPos)
        echoNearPos = gTunnelEchoPos - (TUNNEL_ECHO_CAP \ 2)
        IF echoNearPos < 0 THEN echoNearPos = echoNearPos + TUNNEL_ECHO_CAP
        echoNearVal = gTunnelEchoBuf(echoNearPos)
        echoWrite = dryVal

        IF TUNNEL_ECHO_ON <> 0 AND gTunnelFX > .01 THEN
            echoFX = gTunnelFX
            IF echoFX > 1.0 THEN echoFX = 1.0
            sampleVal = dryVal * (1.0 - TUNNEL_ECHO_DRY_CUT * echoFX) + echoNearVal * TUNNEL_ECHO_NEAR_MIX * echoFX + delayedVal * TUNNEL_ECHO_FAR_MIX * echoFX
            echoWrite = dryVal + echoNearVal * (TUNNEL_ECHO_FEEDBACK * .35) * echoFX + delayedVal * TUNNEL_ECHO_FEEDBACK * echoFX
            IF sampleVal > .98 THEN sampleVal = .98
            IF sampleVal < -.98 THEN sampleVal = -.98
            IF echoWrite > .98 THEN echoWrite = .98
            IF echoWrite < -.98 THEN echoWrite = -.98
        END IF

        gTunnelEchoBuf(gTunnelEchoPos) = echoWrite
        gTunnelEchoPos = gTunnelEchoPos + 1
        IF gTunnelEchoPos >= TUNNEL_ECHO_CAP THEN gTunnelEchoPos = 0

        _SNDRAW sampleVal
    LOOP
END SUB



' Sub UpdateTunnelFX: plynule ridi tunelovy vizualni fade a audio echo.
' Nepouziva skutecne OpenGL svetlo; jen drzi faktor 0..1 podle polohy auta.

SUB UpdateTunnelFX (dt AS SINGLE)
    DIM targetVal AS SINGLE
    DIM stepVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM edgeVal AS SINGLE
    DIM heightVal AS SINGLE

    targetVal = 0

    IF TUNNEL_TEST_ON <> 0 AND trackCount > 0 THEN
        IF gCarDriveMode = DRIVE_TUNNEL THEN
            targetVal = 1
        ELSEIF gNearestIndex >= TUNNEL_A_START AND gNearestIndex < TUNNEL_A_END THEN
            roadYVal = trackPath(gNearestIndex).y
            edgeVal = trackPath(gNearestIndex).halfWidth + TUNNEL_SIDE_PAD + .75
            heightVal = gCarWorldY - roadYVal

            IF ABS(gCarRoadX) <= edgeVal THEN
                IF heightVal >= -.85 AND heightVal <= TUNNEL_WALL_H + 1.50 THEN targetVal = 1
            END IF
        END IF
    END IF

    IF targetVal > gTunnelFX THEN
        stepVal = dt * TUNNEL_FADE_RISE
    ELSE
        stepVal = dt * TUNNEL_FADE_FALL
    END IF

    IF stepVal > 1 THEN stepVal = 1
    IF stepVal < 0 THEN stepVal = 0

    gTunnelFX = gTunnelFX + (targetVal - gTunnelFX) * stepVal
    IF gTunnelFX < .001 THEN gTunnelFX = 0
    IF gTunnelFX > 1 THEN gTunnelFX = 1
END SUB



' Sub InitDemo: hlavni inicializace hry; vytvori trat, objekty, textury a nastavi auto.

SUB InitDemo
    DIM slotIndex AS LONG
    DIM lookIndex AS LONG
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM halfVal AS SINGLE
    DIM sideVal AS SINGLE
    DIM nearIndex AS LONG

    ShowLoadStep "Generating track..."
    BuildGeneratedTrack
    ShowLoadStep "Initializing sound..."
    InitEngineSound
    InitFonts
    ShowLoadStep "Placing tunnel rock..."
    PlaceTunnelRock

    gCarWorldX = trackPath(0).x
    gCarWorldZ = trackPath(0).z
    gCarWorldY = trackPath(0).y
    gCarVertSpeed = 0
    gCarOnRoad = -1
    gCarDriveMode = DRIVE_NORMAL
    gCarDriveZoneId = 0
    gCarDriveYLock = gCarWorldY

    lookIndex = 10
    IF lookIndex >= trackCount THEN lookIndex = trackCount - 1
    dxVal = trackPath(lookIndex).x - trackPath(0).x
    dzVal = trackPath(lookIndex).z - trackPath(0).z
    CalcYawFromDelta dxVal, dzVal, gCarYaw

    gCarSpeed = 0
    gCarPitch = 0
    gSteerVisual = 0
    gCarVX = 0

    FindNearestTrack gCarWorldX, gCarWorldZ, sideVal, halfVal, roadYVal, nearIndex
    gCarRoadX = sideVal
    gCarX = sideVal
    gRoadHalf = halfVal
    gNearestIndex = nearIndex
    gLapCount = 0
    gPrevTrackIndex = gNearestIndex
    gLapReady = 0
    gStuckTimer = 0
    gStuckPrompt = 0

    FOR slotIndex = 0 TO MAX_TREES - 1
        treePathIndex(slotIndex) = (slotIndex * 11 + 7) MOD trackCount

        IF slotIndex MOD 2 = 0 THEN
            treeSideSign(slotIndex) = -1
        ELSE
            treeSideSign(slotIndex) = 1
        END IF

        treeOffsetExtra(slotIndex) = 7.0 + (slotIndex MOD 9) * 1.4 + RND * 8.0
        treeObj(slotIndex).widthVal = .75 + RND * 1.15
        treeObj(slotIndex).heightVal = 1.7 + RND * 2.4
        treeObj(slotIndex).active = -1
    NEXT

    ' Stromy byly puvodne generovane jeste mimo centralni filtr dekoraci.
    ' Ponechani aktivace tady nevadi, protoze ClearRockZoneObjects je po
    ' vygenerovani vsech objektu znovu smaze z cele ochranne zony skaly.

    ShowLoadStep "Generating parking lots..."
    InitParking
    ShowLoadStep "Generating grandstands..."
    InitTrackGrandstands
    ShowLoadStep "Generating city skyline..."
    InitCitySkyline
    ShowLoadStep "Generating track life..."
    InitTrackLife
    ShowLoadStep "Placing marshals and flags..."
    InitMarshals
    ShowLoadStep "Generating lakes and boats..."
    InitLakes
    InitRailBridge
    InitScenery
    InitRenderData
    ShowLoadStep "Preparing chunked scenery data..."
    InitSceneChunks
    ShowLoadStep "Cleaning rock tunnel zone..."
    ClearRockZoneObjects

    ShowLoadStep "Generating textures..."
    CreateTexSlot TEX_ROAD, 256, 256, 0, -1
    CreateTexSlot TEX_GRASS, 256, 256, 0, -1
    CreateTexSlot TEX_CURB, 128, 128, 0, -1
    CreateTexSlot TEX_TREE, 128, 128, -1, 0
    CreateTexSlot TEX_COCKPIT, 512, 512, -1, 0
    CreateTexSlot TEX_WHEEL, 256, 256, -1, 0
    CreateTexSlot TEX_BANNER0, 1024, 128, -1, 0
    CreateTexSlot TEX_BANNER1, 1024, 128, -1, 0
    CreateTexSlot TEX_BANNER2, 1024, 128, -1, 0
    CreateTexSlot TEX_BANNER3, 1024, 128, -1, 0
    CreateTexSlot TEX_BANNER4, 1024, 128, -1, 0
    CreateTexSlot TEX_BANNER5, 1024, 128, -1, 0
    CreateTexSlot TEX_SIGN_WARN, 256, 160, -1, 0
    CreateTexSlot TEX_SIGN_400_L, 256, 160, -1, 0
    CreateTexSlot TEX_SIGN_400_R, 256, 160, -1, 0
    CreateTexSlot TEX_SIGN_300_L, 256, 160, -1, 0
    CreateTexSlot TEX_SIGN_300_R, 256, 160, -1, 0
    CreateTexSlot TEX_SIGN_200_L, 256, 160, -1, 0
    CreateTexSlot TEX_SIGN_200_R, 256, 160, -1, 0
    CreateTexSlot TEX_SIGN_100_L, 256, 160, -1, 0
    CreateTexSlot TEX_SIGN_100_R, 256, 160, -1, 0
    CreateTexSlot TEX_HOUSE0, 512, 512, 0, 0
    CreateTexSlot TEX_HOUSE1, 512, 512, 0, 0
    CreateTexSlot TEX_HOUSE2, 512, 512, 0, 0
    CreateTexSlot TEX_HOUSE3, 512, 512, 0, 0
    CreateTexSlot TEX_ROCK, 256, 256, 0, -1

    MakeRoadImage tex(TEX_ROAD).imgHandle
    MakeGrassImage tex(TEX_GRASS).imgHandle
    MakeRockImage tex(TEX_ROCK).imgHandle
    MakeCurbImage tex(TEX_CURB).imgHandle
    MakeTreeImage tex(TEX_TREE).imgHandle
    MakeCockpitImage tex(TEX_COCKPIT).imgHandle
    MakeWheelImage tex(TEX_WHEEL).imgHandle
    MakeBannerImage tex(TEX_BANNER0).imgHandle, "John Onyn: I am right!", 210, 210, 220
    MakeBannerImage tex(TEX_BANNER1).imgHandle, "QP64PE", 84, 130, 215
    MakeBannerImage tex(TEX_BANNER2).imgHandle, "Make it Dynamic!", 208, 42, 42
    MakeBannerImage tex(TEX_BANNER3).imgHandle, "Static is not good enought...", 222, 164, 28
    MakeBannerImage tex(TEX_BANNER4).imgHandle, "Galleon promised me overloading!!! 10 years back...", 34, 148, 86
    MakeBannerImage tex(TEX_BANNER5).imgHandle, "from April you will be sitting on your ass with openGL 3.6!", 120, 54, 176
    MakeSignImage tex(TEX_SIGN_WARN).imgHandle, "!", 0, -1
    MakeSignImage tex(TEX_SIGN_400_L).imgHandle, "400 m", -1, 0
    MakeSignImage tex(TEX_SIGN_400_R).imgHandle, "400 m", 1, 0
    MakeSignImage tex(TEX_SIGN_300_L).imgHandle, "300 m", -1, 0
    MakeSignImage tex(TEX_SIGN_300_R).imgHandle, "300 m", 1, 0
    MakeSignImage tex(TEX_SIGN_200_L).imgHandle, "200 m", -1, 0
    MakeSignImage tex(TEX_SIGN_200_R).imgHandle, "200 m", 1, 0
    MakeSignImage tex(TEX_SIGN_100_L).imgHandle, "100 m", -1, 0
    MakeSignImage tex(TEX_SIGN_100_R).imgHandle, "100 m", 1, 0
    MakeHouseImage tex(TEX_HOUSE0).imgHandle, 0
    MakeHouseImage tex(TEX_HOUSE1).imgHandle, 1
    MakeHouseImage tex(TEX_HOUSE2).imgHandle, 2
    MakeHouseImage tex(TEX_HOUSE3).imgHandle, 3
END SUB



' Sub InitRailBridge: vybere misto pro zeleznicni most a ulozi jeho smer a polohu.

SUB InitRailBridge
    DIM pointIndex AS LONG
    DIM curveVal AS SINGLE
    DIM turnDir AS LONG
    DIM blockVal AS _BYTE

    railOn = 0
    railIdx = trackCount \ 3
    railLen = 220.0

    FOR pointIndex = 40 TO trackCount - 40 STEP 10
        IF trackPath(pointIndex).bridgeMode = ROAD_NORMAL THEN
            RockPointBlocked trackPath(pointIndex).x, trackPath(pointIndex).z, 60.0, blockVal
            IF blockVal = 0 THEN
                GetCurveInfo pointIndex, curveVal, turnDir
                IF ABS(curveVal) < .055 THEN
                    railIdx = pointIndex
                    EXIT FOR
                END IF
            END IF
        END IF
    NEXT

    RockPointBlocked trackPath(railIdx).x, trackPath(railIdx).z, 60.0, blockVal
    IF blockVal THEN EXIT SUB

    railOn = -1
    railX = trackPath(railIdx).x
    railY = trackPath(railIdx).y + 15.0
    railZ = trackPath(railIdx).z
    railDX = trackPath(railIdx).nx
    railDZ = trackPath(railIdx).nz
    railNX = trackPath(railIdx).tx
    railNZ = trackPath(railIdx).tz
END SUB



' Sub InitScenery: rozmisti cedule, prapory a bannerove mantinely kolem trate.

SUB InitScenery
    DIM objIndex AS LONG
    DIM pointIndex AS LONG
    DIM curveVal AS SINGLE
    DIM turnDir AS LONG
    DIM lastCurveIndex AS LONG
    DIM signSets AS LONG
    DIM flagStep AS LONG
    DIM flagIndex AS LONG
    DIM sideVal AS SINGLE

    FOR objIndex = 0 TO MAX_SCENERY - 1
        sceneObj(objIndex).active = 0
        sceneObj(objIndex).kindVal = 0
        sceneObj(objIndex).pathIndex = 0
        sceneObj(objIndex).sideSign = 1
        sceneObj(objIndex).offsetVal = 0
        sceneObj(objIndex).widthVal = 1
        sceneObj(objIndex).heightVal = 1
    NEXT

    lastCurveIndex = -1000
    signSets = 0

    FOR pointIndex = 0 TO trackCount - 1 STEP 18
        GetCurveInfo pointIndex, curveVal, turnDir
        IF ABS(curveVal) > .17 THEN
            IF pointIndex - lastCurveIndex > 84 OR lastCurveIndex < 0 THEN
                AddCurveSignSet pointIndex, turnDir
                lastCurveIndex = pointIndex
                signSets = signSets + 1
                IF signSets >= 8 THEN EXIT FOR
            END IF
        END IF
    NEXT

    flagStep = trackCount \ 14
    IF flagStep < 26 THEN flagStep = 26
    flagIndex = 8

    DO WHILE flagIndex < trackCount
        IF trackPath(flagIndex).bridgeMode = ROAD_NORMAL AND (flagIndex < TUNNEL_A_START - 10 OR flagIndex > TUNNEL_A_END + 10) THEN
            IF (flagIndex \ flagStep) MOD 2 = 0 THEN
                sideVal = -1
            ELSE
                sideVal = 1
            END IF

            AddSceneObj OBJ_FLAG, flagIndex, sideVal, 10.5 + (flagIndex MOD 4) * 1.1, 2.9, 5.8
        END IF
        flagIndex = flagIndex + flagStep
    LOOP

    FOR pointIndex = 12 TO trackCount - 1 STEP 36
        IF trackPath(pointIndex).bridgeMode = ROAD_NORMAL THEN
            sideVal = 1
            IF ((pointIndex \ 36) MOD 2) = 0 THEN sideVal = -1
            SELECT CASE (pointIndex \ 36) MOD 6
                CASE 0
                    AddSceneObj OBJ_BARRIER0, pointIndex, sideVal, 2.2, 26.0, 3.1
                CASE 1
                    AddSceneObj OBJ_BARRIER1, pointIndex, sideVal, 2.2, 26.0, 3.1
                CASE 2
                    AddSceneObj OBJ_BARRIER2, pointIndex, sideVal, 2.2, 26.0, 3.1
                CASE 3
                    AddSceneObj OBJ_BARRIER3, pointIndex, sideVal, 2.2, 26.0, 3.1
                CASE 4
                    AddSceneObj OBJ_BARRIER4, pointIndex, sideVal, 2.2, 26.0, 3.1
                CASE ELSE
                    AddSceneObj OBJ_BARRIER5, pointIndex, sideVal, 2.2, 26.0, 3.1
            END SELECT
        END IF
    NEXT
END SUB



' Sub AddSceneObj: vlozi jeden scenicky objekt do pole sceneObj().

SUB AddSceneObj (kindVal AS LONG, pathIndex AS LONG, sideSign AS SINGLE, offsetVal AS SINGLE, widthVal AS SINGLE, heightVal AS SINGLE)
    DIM objIndex AS LONG
    DIM objX AS SINGLE
    DIM objZ AS SINGLE
    DIM blockVal AS _BYTE

    IF pathIndex < 0 OR pathIndex >= trackCount THEN EXIT SUB
    objX = trackPath(pathIndex).x + trackPath(pathIndex).nx * (trackPath(pathIndex).halfWidth + offsetVal) * sideSign
    objZ = trackPath(pathIndex).z + trackPath(pathIndex).nz * (trackPath(pathIndex).halfWidth + offsetVal) * sideSign
    RockObjBlocked objX, objZ, trackPath(pathIndex).tx, trackPath(pathIndex).tz, widthVal, 4.0, TUNNEL_ROCK_OBJECT_PAD, blockVal
    IF blockVal THEN EXIT SUB

    FOR objIndex = 0 TO MAX_SCENERY - 1
        IF sceneObj(objIndex).active = 0 THEN
            sceneObj(objIndex).active = -1
            sceneObj(objIndex).kindVal = kindVal
            sceneObj(objIndex).pathIndex = pathIndex
            sceneObj(objIndex).sideSign = sideSign
            sceneObj(objIndex).offsetVal = offsetVal
            sceneObj(objIndex).widthVal = widthVal
            sceneObj(objIndex).heightVal = heightVal
            EXIT SUB
        END IF
    NEXT
END SUB



' Sub GetCurveInfo: spocita zatoceni trate kolem daneho bodu a smer zatacky.

SUB GetCurveInfo (pointIndex AS LONG, curveVal AS SINGLE, turnDir AS LONG)
    DIM lookIndex AS LONG

    lookIndex = pointIndex + 24
    DO WHILE lookIndex >= trackCount
        lookIndex = lookIndex - trackCount
    LOOP

    curveVal = trackPath(pointIndex).tx * trackPath(lookIndex).tz - trackPath(pointIndex).tz * trackPath(lookIndex).tx

    IF curveVal >= 0 THEN
        turnDir = -1
    ELSE
        turnDir = 1
    END IF
END SUB



' Sub AddCurveSignSet: prida sadu brzdnych ceduli pred zatacku.

SUB AddCurveSignSet (apexIndex AS LONG, turnDir AS LONG)
    DIM idxWarn AS LONG
    DIM idx400 AS LONG
    DIM idx300 AS LONG
    DIM idx200 AS LONG
    DIM idx100 AS LONG
    DIM sign400 AS LONG
    DIM sign300 AS LONG
    DIM sign200 AS LONG
    DIM sign100 AS LONG
    DIM sideVal AS SINGLE

    idxWarn = apexIndex - 86
    idx400 = apexIndex - 68
    idx300 = apexIndex - 52
    idx200 = apexIndex - 36
    idx100 = apexIndex - 20

    DO WHILE idxWarn < 0
        idxWarn = idxWarn + trackCount
    LOOP
    DO WHILE idx400 < 0
        idx400 = idx400 + trackCount
    LOOP
    DO WHILE idx300 < 0
        idx300 = idx300 + trackCount
    LOOP
    DO WHILE idx200 < 0
        idx200 = idx200 + trackCount
    LOOP
    DO WHILE idx100 < 0
        idx100 = idx100 + trackCount
    LOOP

    sideVal = 1

    IF turnDir < 0 THEN
        sign400 = OBJ_SIGN_400_L
        sign300 = OBJ_SIGN_300_L
        sign200 = OBJ_SIGN_200_L
        sign100 = OBJ_SIGN_100_L
    ELSE
        sign400 = OBJ_SIGN_400_R
        sign300 = OBJ_SIGN_300_R
        sign200 = OBJ_SIGN_200_R
        sign100 = OBJ_SIGN_100_R
    END IF

    AddSceneObj OBJ_SIGN_WARN, idxWarn, sideVal, 11.8, 9.0, 7.8
    AddSceneObj sign400, idx400, sideVal, 10.8, 10.5, 6.9
    AddSceneObj sign300, idx300, sideVal, 10.2, 10.0, 6.7
    AddSceneObj sign200, idx200, sideVal, 9.8, 9.5, 6.5
    AddSceneObj sign100, idx100, sideVal, 9.4, 9.2, 6.3
END SUB




' Sub BuildGeneratedTrack: opakovanym generovanim najde pouzitelnou trat bez spatnych krizeni.

SUB BuildGeneratedTrack
    DIM attemptVal AS LONG

    FOR attemptVal = 1 TO TRACK_BUILD_ATTEMPTS
        IF TRACK_GENERATOR_SEED = 0 THEN
            gTrackSeed = CLNG(TIMER * 1000) + attemptVal * 9173 + INT(RND * 99991)
        ELSE
            gTrackSeed = TRACK_GENERATOR_SEED + attemptVal - 1
        END IF

        RANDOMIZE gTrackSeed
        InitTrackNodes
        BuildTrackPath

        IF gTrackBadCrossingCount = 0 THEN EXIT FOR
    NEXT
END SUB



' Sub InitTrackNodes: vytvori ridici body tvaru okruhu pred interpolaci.

SUB InitTrackNodes
    DIM nodeIndex AS LONG
    DIM passIndex AS LONG
    DIM prevIndex AS LONG
    DIM nextIndex AS LONG
    DIM thetaVal AS SINGLE
    DIM majorX AS SINGLE
    DIM majorZ AS SINGLE
    DIM ampA AS SINGLE
    DIM ampB AS SINGLE
    DIM ampC AS SINGLE
    DIM phA AS SINGLE
    DIM phB AS SINGLE
    DIM phC AS SINGLE
    DIM phD AS SINGLE
    DIM radX AS SINGLE
    DIM radZ AS SINGLE
    DIM hVal AS SINGLE
    DIM wVal AS SINGLE
    DIM shapeMode AS LONG
    DIM localWide AS SINGLE
    DIM tmpX(0 TO TRACK_NODE_COUNT - 1) AS SINGLE
    DIM tmpZ(0 TO TRACK_NODE_COUNT - 1) AS SINGLE
    DIM tmpH(0 TO TRACK_NODE_COUNT - 1) AS SINGLE
    DIM tmpW(0 TO TRACK_NODE_COUNT - 1) AS SINGLE

    ' Sane road-course generator.
    ' This deliberately avoids random local knots.  Nodes are angle ordered around
    ' one large course outline with low-frequency deformation only.  That means
    ' different seeds change the track shape, but the result still looks like a
    ' circuit a sober architect could sign.

    shapeMode = INT(RND * 8)

    majorX = TRACK_RADIUS_X + (RND * 2.0 - 1.0) * TRACK_RADIUS_VARIATION
    majorZ = TRACK_RADIUS_Z + (RND * 2.0 - 1.0) * (TRACK_RADIUS_VARIATION * .82)

    IF TRACK_GENERATOR_STYLE = TRACK_STYLE_FAST THEN
        majorX = majorX + 240.0
        majorZ = majorZ + 120.0
    ELSEIF TRACK_GENERATOR_STYLE = TRACK_STYLE_TECHNICAL THEN
        majorX = majorX - 120.0
        majorZ = majorZ - 80.0
    END IF

    ampA = .09 + RND * .13
    ampB = .04 + RND * .08
    ampC = .02 + RND * .05

    IF TRACK_GENERATOR_STYLE = TRACK_STYLE_TECHNICAL THEN
        ampA = ampA + .05
        ampB = ampB + .03
    END IF

    IF TRACK_GENERATOR_STYLE = TRACK_STYLE_FAST THEN
        ampA = ampA * .70
        ampB = ampB * .65
        ampC = ampC * .60
    END IF

    phA = RND * PI_VAL * 2.0
    phB = RND * PI_VAL * 2.0
    phC = RND * PI_VAL * 2.0
    phD = RND * PI_VAL * 2.0

    FOR nodeIndex = 0 TO TRACK_NODE_COUNT - 1
        thetaVal = nodeIndex * PI_VAL * 2.0 / TRACK_NODE_COUNT

        radX = 1.0 + SIN(thetaVal * 2.0 + phA) * ampA + SIN(thetaVal * 3.0 + phB) * ampB + SIN(thetaVal * 4.0 + phC) * ampC
        radZ = 1.0 + COS(thetaVal * 2.0 + phB) * ampA + SIN(thetaVal * 3.0 + phC) * ampB + COS(thetaVal * 5.0 + phD) * ampC

        IF shapeMode = 1 THEN
            radX = radX + SIN(thetaVal + phD) * .10
        ELSEIF shapeMode = 2 THEN
            radZ = radZ + COS(thetaVal + phA) * .11
        ELSEIF shapeMode = 3 THEN
            radX = radX + SIN(thetaVal * 2.0 + phD) * .07
            radZ = radZ - SIN(thetaVal * 2.0 + phD) * .06
        ELSEIF shapeMode = 4 THEN
            radX = radX + COS(thetaVal * 3.0 + phA) * .06
            radZ = radZ + SIN(thetaVal * 2.0 + phC) * .08
        ELSEIF shapeMode = 5 THEN
            radX = radX + SIN(thetaVal * 1.0 + phB) * .16
            radZ = radZ + COS(thetaVal * 3.0 + phD) * .07
        ELSEIF shapeMode = 6 THEN
            radX = radX + SIN(thetaVal * 2.0 + phA) * .05 + COS(thetaVal * 5.0 + phC) * .08
            radZ = radZ + COS(thetaVal * 1.0 + phD) * .15
        ELSEIF shapeMode = 7 THEN
            radX = radX + SIN(thetaVal * 3.0 + phD) * .10
            radZ = radZ - COS(thetaVal * 4.0 + phA) * .09
        END IF

        IF radX < .72 THEN radX = .72
        IF radZ < .72 THEN radZ = .72
        IF radX > 1.36 THEN radX = 1.36
        IF radZ > 1.36 THEN radZ = 1.36

        trackNode(nodeIndex).x = COS(thetaVal) * majorX * radX
        trackNode(nodeIndex).z = SIN(thetaVal) * majorZ * radZ

        hVal = SIN(thetaVal * 2.0 + phA) * 11.0 + SIN(thetaVal * 3.0 + phB) * 6.0
        IF TRACK_GENERATOR_STYLE = TRACK_STYLE_HILLY THEN hVal = hVal + SIN(thetaVal * 5.0 + phC) * 7.0

        IF hVal > 28.0 THEN hVal = 28.0
        IF hVal < -20.0 THEN hVal = -20.0
        trackNode(nodeIndex).heightVal = hVal

        localWide = 1.0 + SIN(thetaVal * 4.0 + phD) * .12
        wVal = 15.2 * localWide
        IF TRACK_GENERATOR_STYLE = TRACK_STYLE_FAST THEN wVal = wVal + 1.5
        IF TRACK_GENERATOR_STYLE = TRACK_STYLE_TECHNICAL THEN wVal = wVal - .7
        IF wVal < 13.6 THEN wVal = 13.6
        IF wVal > 19.5 THEN wVal = 19.5
        trackNode(nodeIndex).widthVal = wVal
    NEXT

    ' Smooth geometry enough to remove polygonal tantrums, but preserve seed character.
    FOR passIndex = 1 TO 3
        FOR nodeIndex = 0 TO TRACK_NODE_COUNT - 1
            prevIndex = nodeIndex - 1
            IF prevIndex < 0 THEN prevIndex = TRACK_NODE_COUNT - 1

            nextIndex = nodeIndex + 1
            IF nextIndex >= TRACK_NODE_COUNT THEN nextIndex = 0

            tmpX(nodeIndex) = trackNode(prevIndex).x * .18 + trackNode(nodeIndex).x * .64 + trackNode(nextIndex).x * .18
            tmpZ(nodeIndex) = trackNode(prevIndex).z * .18 + trackNode(nodeIndex).z * .64 + trackNode(nextIndex).z * .18
            tmpH(nodeIndex) = trackNode(prevIndex).heightVal * .20 + trackNode(nodeIndex).heightVal * .60 + trackNode(nextIndex).heightVal * .20
            tmpW(nodeIndex) = trackNode(prevIndex).widthVal * .20 + trackNode(nodeIndex).widthVal * .60 + trackNode(nextIndex).widthVal * .20
        NEXT

        FOR nodeIndex = 0 TO TRACK_NODE_COUNT - 1
            trackNode(nodeIndex).x = tmpX(nodeIndex)
            trackNode(nodeIndex).z = tmpZ(nodeIndex)
            trackNode(nodeIndex).heightVal = tmpH(nodeIndex)
            trackNode(nodeIndex).widthVal = tmpW(nodeIndex)
        NEXT
    NEXT

    ' Start area: readable and wide.
    trackNode(0).widthVal = 18.0
    trackNode(1).widthVal = 17.5
    trackNode(TRACK_NODE_COUNT - 1).widthVal = 17.5
    trackNode(0).heightVal = (trackNode(1).heightVal + trackNode(TRACK_NODE_COUNT - 1).heightVal) * .5
END SUB



' Sub BuildTrackPath: z ridicich bodu posklada jemnou stredovou caru trate.

SUB BuildTrackPath
    DIM nodeIndex AS LONG
    DIM stepIndex AS LONG
    DIM outIndex AS LONG
    DIM prevIndex AS LONG
    DIM nextIndex AS LONG
    DIM next2Index AS LONG
    DIM tVal AS SINGLE
    DIM workVal AS SINGLE

    trackCount = TRACK_NODE_COUNT * TRACK_STEPS_PER_NODE
    REDIM trackPath(0 TO trackCount - 1) AS TrackPoint

    outIndex = 0

    FOR nodeIndex = 0 TO TRACK_NODE_COUNT - 1
        prevIndex = nodeIndex - 1
        IF prevIndex < 0 THEN prevIndex = TRACK_NODE_COUNT - 1

        nextIndex = nodeIndex + 1
        IF nextIndex >= TRACK_NODE_COUNT THEN nextIndex = 0

        next2Index = nodeIndex + 2
        IF next2Index >= TRACK_NODE_COUNT THEN next2Index = next2Index - TRACK_NODE_COUNT

        FOR stepIndex = 0 TO TRACK_STEPS_PER_NODE - 1
            tVal = stepIndex / TRACK_STEPS_PER_NODE

            CalcCatmull trackNode(prevIndex).x, trackNode(nodeIndex).x, trackNode(nextIndex).x, trackNode(next2Index).x, tVal, trackPath(outIndex).x
            CalcCatmull trackNode(prevIndex).z, trackNode(nodeIndex).z, trackNode(nextIndex).z, trackNode(next2Index).z, tVal, trackPath(outIndex).z
            CalcCatmull trackNode(prevIndex).heightVal, trackNode(nodeIndex).heightVal, trackNode(nextIndex).heightVal, trackNode(next2Index).heightVal, tVal, trackPath(outIndex).y
            CalcCatmull trackNode(prevIndex).widthVal, trackNode(nodeIndex).widthVal, trackNode(nextIndex).widthVal, trackNode(next2Index).widthVal, tVal, workVal

            trackPath(outIndex).halfWidth = workVal * .5
            IF trackPath(outIndex).halfWidth < 5.4 THEN trackPath(outIndex).halfWidth = 5.4
            IF trackPath(outIndex).halfWidth > 9.0 THEN trackPath(outIndex).halfWidth = 9.0

            outIndex = outIndex + 1
        NEXT
    NEXT

    SmoothRoadProfile
    ClampRoadGrade
    BuildGroundProfile

    InitRoadLevels
    ApplyBridgeProfiles
    BuildTrackFrames
    ApplyGeneratedRiverBridge
    BuildTrackFrames
    ApplyCurveRoadWidening
    InitDriveZones
    ValidateTrackCrossings
END SUB



' Sub InitRoadLevels: nastavi zakladni vysky a rezimy silnice.

SUB InitRoadLevels
    DIM pointIndex AS LONG

    gTrackCrossingCount = 0
    gTrackBadCrossingCount = 0

    FOR pointIndex = 0 TO trackCount - 1
        trackPath(pointIndex).bridgeMode = ROAD_NORMAL
    NEXT

    ' Generated safe courses do not get a decorative fake bridge.  Bridges will
    ' return only in a dedicated crossing-template generator where both road
    ' layers and support ground points are known.
END SUB



' Sub ApplyBridgeProfiles: aplikuje rucne definovane mosty a podjezdy.

SUB ApplyBridgeProfiles
    DIM pointIndex AS LONG
    DIM startIndex AS LONG
    DIM endIndex AS LONG
    DIM rampStart AS LONG
    DIM rampEnd AS LONG
    DIM flatY AS SINGLE
    DIM tVal AS SINGLE
    DIM smoothVal AS SINGLE
    DIM srcY AS SINGLE

    ' Generated safe courses do not get a decorative fake bridge here.
    ' A road bridge is added later by ApplyGeneratedRiverBridge together
    ' with an explicit water feature.

    IF TUNNEL_TEST_ON <> 0 THEN
        startIndex = TUNNEL_A_START
        endIndex = TUNNEL_A_END
        IF startIndex < 0 THEN startIndex = 0
        IF endIndex >= trackCount THEN endIndex = trackCount - 1

        IF endIndex > startIndex THEN
            flatY = (trackPath(startIndex).y + trackPath(endIndex).y) * .5

            FOR pointIndex = startIndex TO endIndex
                trackPath(pointIndex).y = flatY
            NEXT

            rampStart = startIndex - TUNNEL_PROFILE_RAMP
            IF rampStart < 0 THEN rampStart = 0
            FOR pointIndex = rampStart TO startIndex - 1
                tVal = (pointIndex - rampStart + 1) / (startIndex - rampStart + 1)
                smoothVal = tVal * tVal * (3.0 - 2.0 * tVal)
                srcY = trackPath(pointIndex).y
                trackPath(pointIndex).y = srcY * (1.0 - smoothVal) + flatY * smoothVal
            NEXT

            rampEnd = endIndex + TUNNEL_PROFILE_RAMP
            IF rampEnd >= trackCount THEN rampEnd = trackCount - 1
            FOR pointIndex = endIndex + 1 TO rampEnd
                tVal = (pointIndex - endIndex) / (rampEnd - endIndex + 1)
                smoothVal = tVal * tVal * (3.0 - 2.0 * tVal)
                srcY = trackPath(pointIndex).y
                trackPath(pointIndex).y = flatY * (1.0 - smoothVal) + srcY * smoothVal
            NEXT

            ApplyTunnelTerrain
        END IF
    END IF
END SUB



' Sub ApplyTunnelTerrain: vytvori cilene horske sedlo kolem tunelu.

SUB ApplyTunnelTerrain
    DIM pointIndex AS LONG
    DIM startIndex AS LONG
    DIM endIndex AS LONG
    DIM hillStart AS LONG
    DIM hillEnd AS LONG
    DIM factorVal AS SINGLE
    DIM floorY AS SINGLE
    DIM cutY AS SINGLE

    gTunnelHillOn = 0
    gTunnelHillPeak = 0
    gTunnelRock.active = 0

    IF TUNNEL_TEST_ON = 0 THEN EXIT SUB
    IF TUNNEL_HILL_ON = 0 THEN EXIT SUB
    IF trackCount < 2 THEN EXIT SUB

    startIndex = TUNNEL_A_START
    endIndex = TUNNEL_A_END
    IF startIndex < 0 THEN startIndex = 0
    IF endIndex >= trackCount THEN endIndex = trackCount - 1
    IF endIndex <= startIndex THEN EXIT SUB

    gTunnelHillOn = -1
    InitTunnelRock
    gTunnelHillPeak = gTunnelRock.radY

    hillStart = startIndex - TUNNEL_HILL_RAMP
    IF hillStart < 0 THEN hillStart = 0
    hillEnd = endIndex + TUNNEL_HILL_RAMP
    IF hillEnd >= trackCount THEN hillEnd = trackCount - 1

    FOR pointIndex = hillStart TO hillEnd
        TunnelHillFactor pointIndex, factorVal

        IF pointIndex >= startIndex AND pointIndex <= endIndex THEN
            ' V samotnem tunelu zustane fyzicky terenni dno pod vozovkou.
            ' Horskou masu nad stropem kresli DrawTunnelTerrain; tim se auto
            ' v tunelu nezvedne na strechu jen kvuli GetGroundHeightAtWorld.
            floorY = trackPath(pointIndex).y - 1.08
            trackPath(pointIndex).groundY = floorY
        ELSE
            ' Portalovy zarez: priblizeni k tunelu se trochu zahloubi do terenu,
            ' ale stred silnice zustane sjizdny a nikdy se nezahrabe pod kopec.
            cutY = trackPath(pointIndex).y - .85 - factorVal * 1.75
            IF trackPath(pointIndex).groundY > cutY THEN trackPath(pointIndex).groundY = cutY
        END IF
    NEXT
END SUB



' Sub InitTunnelRock: spocita jedno velke nepravidelne skalni teleso.

SUB InitTunnelRock
    DIM startIndex AS LONG
    DIM endIndex AS LONG
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM spanVal AS SINGLE
    DIM avgGround AS SINGLE

    gTunnelRock.active = 0
    gTunnelRock.listReady = 0
    gTunnelRock.listId = GLREF_TUNNEL_ROCK

    IF trackCount < 2 THEN EXIT SUB

    startIndex = TUNNEL_A_START
    endIndex = TUNNEL_A_END
    IF startIndex < 0 THEN startIndex = 0
    IF endIndex >= trackCount THEN endIndex = trackCount - 1
    IF endIndex <= startIndex THEN EXIT SUB

    dxVal = trackPath(endIndex).x - trackPath(startIndex).x
    dzVal = trackPath(endIndex).z - trackPath(startIndex).z
    spanVal = SQR(dxVal * dxVal + dzVal * dzVal)
    IF spanVal < 1.0 THEN EXIT SUB

    gTunnelRock.dirX = dxVal / spanVal
    gTunnelRock.dirZ = dzVal / spanVal
    gTunnelRock.faceX = -gTunnelRock.dirZ
    gTunnelRock.faceZ = gTunnelRock.dirX

    gTunnelRock.startX = trackPath(startIndex).x
    gTunnelRock.startZ = trackPath(startIndex).z
    gTunnelRock.endX = trackPath(endIndex).x
    gTunnelRock.endZ = trackPath(endIndex).z
    gTunnelRock.centerX = (gTunnelRock.startX + gTunnelRock.endX) * .5
    gTunnelRock.centerZ = (gTunnelRock.startZ + gTunnelRock.endZ) * .5

    avgGround = (trackPath(startIndex).groundY + trackPath(endIndex).groundY) * .5
    gTunnelRock.roadY = (trackPath(startIndex).y + trackPath(endIndex).y) * .5
    gTunnelRock.roadHalf = (trackPath(startIndex).halfWidth + trackPath(endIndex).halfWidth) * .5
    gTunnelRock.centerY = avgGround - TUNNEL_ROCK_SINK

    ' Elipsoid musi byt skutecna hora kolem tunelu, ale nesmi se protahnout pres betonove portaly.
    ' Skala proto konci uvnitr useku tunelu a samotny betonovy tunel na obou koncich
    ' viditelne vycniva ven ze skaly. Predchozi presah +70 m schoval vjezdy dovnitr skaly.
    gTunnelRock.radLen = spanVal * .5 - TUNNEL_ROCK_MOUTH_LEN
    IF gTunnelRock.radLen < spanVal * .30 THEN gTunnelRock.radLen = spanVal * .30
    gTunnelRock.radSide = TUNNEL_ROCK_SIDE_MIN + RND * TUNNEL_ROCK_SIDE_EXTRA
    gTunnelRock.radY = TUNNEL_ROCK_Y_MIN + RND * TUNNEL_ROCK_Y_EXTRA
    gTunnelRock.phaseA = RND * PI_VAL * 2.0
    gTunnelRock.phaseB = RND * PI_VAL * 2.0
    gTunnelRock.active = -1
END SUB



' Sub PlaceTunnelRock: po vygenerovani trasy explicitne polozi skalu pres silnici.
' Vola se pred generovanim stromu, domu, aut, billboardu, jezer a dalsich objektu,
' aby vsechny dalsi generatory mohly pouzit jednu zakazanou zonu.

SUB PlaceTunnelRock
    IF TUNNEL_TEST_ON = 0 THEN EXIT SUB
    IF trackCount < 2 THEN EXIT SUB
    InitTunnelRock
END SUB



' Sub GenerateRockEllipsoid: vygeneruje staticky texturovany skalni elipsoid.
' Vlastni geometrie se kompiluje jednou do OpenGL display-listu.  Povrch je
' texturovany cely; jedina vynechana cast je pruraz betonovou tunelovou rourou.

SUB GenerateRockEllipsoid
    IF TUNNEL_TEST_ON = 0 THEN EXIT SUB
    IF gTunnelRock.active = 0 THEN InitTunnelRock
    IF gTunnelRock.active = 0 THEN EXIT SUB
    IF gTunnelRock.listReady THEN EXIT SUB
    BuildTunnelRockList
END SUB



' Sub RockLocalPos: prevede svetovy bod do os skalniho elipsoidu.

SUB RockLocalPos (pxVal AS SINGLE, pzVal AS SINGLE, longVal AS SINGLE, sideVal AS SINGLE)
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE

    dxVal = pxVal - gTunnelRock.centerX
    dzVal = pzVal - gTunnelRock.centerZ
    longVal = dxVal * gTunnelRock.dirX + dzVal * gTunnelRock.dirZ
    sideVal = dxVal * gTunnelRock.faceX + dzVal * gTunnelRock.faceZ
END SUB



' Sub TunnelTubeHit: skutecny volny objem betonove tunelove roury.
' Sleduje body trate v intervalu TUNNEL_A_START..TUNNEL_A_END.  To je
' rozhodujici rozdil proti stare primkove ose elipsoidu.

SUB TunnelTubeHit (worldX AS SINGLE, worldY AS SINGLE, worldZ AS SINGLE, hitVal AS _BYTE)
    DIM sideDist AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM nearIndex AS LONG
    DIM holeHalf AS SINGLE
    DIM yLo AS SINGLE
    DIM yHi AS SINGLE

    hitVal = 0
    IF trackCount < 2 THEN EXIT SUB
    IF TUNNEL_TEST_ON = 0 THEN EXIT SUB

    FindNearestTrackSpan worldX, worldZ, TUNNEL_A_START, TUNNEL_A_END, sideDist, halfVal, roadYVal, nearIndex
    IF nearIndex < TUNNEL_A_START OR nearIndex > TUNNEL_A_END THEN EXIT SUB

    holeHalf = halfVal + TUNNEL_SIDE_PAD + TUNNEL_ROCK_HOLE_PAD + 6.0
    yLo = roadYVal - TUNNEL_ROCK_HOLE_FLOOR - 4.0
    yHi = roadYVal + TUNNEL_WALL_H + TUNNEL_ROCK_HOLE_ROOF + 5.0

    IF ABS(sideDist) <= holeHalf THEN
        IF worldY >= yLo AND worldY <= yHi THEN hitVal = -1
    END IF
END SUB



' Sub RockPointBlocked: zakazana plocha pro vsechny dekorace.
' Zahrnuje pudorys skalniho elipsoidu i cely tunelovy koridor.  Jedina vec,
' ktera smi zustat uvnitr, je samotna zavodni draha a tunelova roura.

SUB RockPointBlocked (pxVal AS SINGLE, pzVal AS SINGLE, padVal AS SINGLE, hitVal AS _BYTE)
    DIM longVal AS SINGLE
    DIM sideVal AS SINGLE
    DIM sideDist AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM nearIndex AS LONG
    DIM uVal AS SINGLE
    DIM vVal AS SINGLE
    DIM protectLen AS SINGLE
    DIM protectSide AS SINGLE

    hitVal = 0
    IF trackCount < 2 THEN EXIT SUB
    IF TUNNEL_TEST_ON = 0 THEN EXIT SUB

    IF gTunnelRock.active = 0 THEN InitTunnelRock
    IF gTunnelRock.active THEN
        RockLocalPos pxVal, pzVal, longVal, sideVal
        protectLen = gTunnelRock.radLen + padVal
        protectSide = gTunnelRock.radSide + padVal
        IF protectLen > .001 AND protectSide > .001 THEN
            uVal = longVal / protectLen
            vVal = sideVal / protectSide
            IF uVal * uVal + vVal * vVal <= 1.0 THEN hitVal = -1: EXIT SUB
        END IF
    END IF

    FindNearestTrackSpan pxVal, pzVal, TUNNEL_A_START, TUNNEL_A_END, sideDist, halfVal, roadYVal, nearIndex
    IF nearIndex >= TUNNEL_A_START AND nearIndex <= TUNNEL_A_END THEN
        IF ABS(sideDist) <= halfVal + TUNNEL_SIDE_PAD + TUNNEL_ROCK_TUBE_PAD + padVal THEN hitVal = -1
    END IF
END SUB



' Sub RockObjBlocked: testuje celou stopu objektu, ne jen jeho stred.
' Pouziva se pri generovani budov, billboardu, jezer, tribun, marsalu atd.

SUB RockObjBlocked (cxVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, padVal AS SINGLE, hitVal AS _BYTE)
    DIM latX AS SINGLE
    DIM latZ AS SINGLE
    DIM hLen AS SINGLE
    DIM hWid AS SINGLE
    DIM pxVal AS SINGLE
    DIM pzVal AS SINGLE
    DIM testVal AS _BYTE
    DIM ixVal AS LONG
    DIM izVal AS LONG
    DIM alongVal AS SINGLE
    DIM acrossVal AS SINGLE

    hitVal = 0
    IF lenVal < .1 THEN lenVal = .1
    IF widVal < .1 THEN widVal = .1

    latX = -dirZ
    latZ = dirX
    hLen = lenVal * .5 + padVal
    hWid = widVal * .5 + padVal

    FOR ixVal = -1 TO 1
        alongVal = hLen * ixVal
        FOR izVal = -1 TO 1
            acrossVal = hWid * izVal
            pxVal = cxVal + dirX * alongVal + latX * acrossVal
            pzVal = czVal + dirZ * alongVal + latZ * acrossVal
            RockPointBlocked pxVal, pzVal, padVal, testVal
            IF testVal THEN hitVal = -1: EXIT SUB
        NEXT
    NEXT

END SUB



' Sub ClearRockZoneObjects: konecny tvrdy uklid cele zakazane zony skaly.
' Maze vsechny dekorace, kolidery a staticke chunk objekty, ktere unikly
' lokalnim filtrum.  Uvnitr pudorysu elipsoidu a tuneloveho koridoru smi
' zustat jen vozovka a tunelova roura.

SUB ClearRockZoneObjects
    DIM slotIndex AS LONG
    DIM chunkIndex AS LONG
    DIM objSlot AS LONG
    DIM dataPos AS LONG
    DIM pointIndex AS LONG
    DIM objX AS SINGLE
    DIM objZ AS SINGLE
    DIM offVal AS SINGLE
    DIM lenVal AS SINGLE
    DIM widVal AS SINGLE
    DIM blockVal AS _BYTE

    IF TUNNEL_TEST_ON = 0 THEN EXIT SUB
    IF trackCount < 2 THEN EXIT SUB
    IF gTunnelRock.active = 0 THEN InitTunnelRock
    IF gTunnelRock.active = 0 THEN EXIT SUB

    FOR slotIndex = 0 TO MAX_TREES - 1
        IF treeObj(slotIndex).active THEN
            pointIndex = treePathIndex(slotIndex)
            IF pointIndex >= 0 AND pointIndex < trackCount THEN
                offVal = trackPath(pointIndex).halfWidth + treeOffsetExtra(slotIndex)
                objX = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * treeSideSign(slotIndex)
                objZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * treeSideSign(slotIndex)
                RockObjBlocked objX, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, treeObj(slotIndex).widthVal + 2.0, .8, TUNNEL_ROCK_OBJECT_PAD, blockVal
                IF blockVal THEN treeObj(slotIndex).active = 0
            ELSE
                treeObj(slotIndex).active = 0
            END IF
        END IF
    NEXT

    FOR slotIndex = 0 TO MAX_SCENERY - 1
        IF sceneObj(slotIndex).active THEN
            pointIndex = sceneObj(slotIndex).pathIndex
            IF pointIndex >= 0 AND pointIndex < trackCount THEN
                offVal = trackPath(pointIndex).halfWidth + sceneObj(slotIndex).offsetVal
                objX = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sceneObj(slotIndex).sideSign
                objZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sceneObj(slotIndex).sideSign
                RockObjBlocked objX, objZ, trackPath(pointIndex).tx, trackPath(pointIndex).tz, sceneObj(slotIndex).widthVal + 6.0, 6.0, TUNNEL_ROCK_OBJECT_PAD, blockVal
                IF blockVal THEN sceneObj(slotIndex).active = 0
            ELSE
                sceneObj(slotIndex).active = 0
            END IF
        END IF
    NEXT

    FOR slotIndex = 0 TO MAX_PARK_AREAS - 1
        IF parkArea(slotIndex).active THEN
            RockObjBlocked parkArea(slotIndex).centerX, parkArea(slotIndex).centerZ, parkArea(slotIndex).dirX, parkArea(slotIndex).dirZ, parkArea(slotIndex).halfLen * 2.0, parkArea(slotIndex).halfWid * 2.0, TUNNEL_ROCK_OBJECT_PAD, blockVal
            IF blockVal THEN parkArea(slotIndex).active = 0
        END IF
    NEXT

    FOR slotIndex = 0 TO MAX_PARK_VEH - 1
        IF parkVeh(slotIndex).active THEN
            IF parkVeh(slotIndex).areaIndex < 0 OR parkVeh(slotIndex).areaIndex >= MAX_PARK_AREAS THEN
                parkVeh(slotIndex).active = 0
            ELSEIF parkArea(parkVeh(slotIndex).areaIndex).active = 0 THEN
                parkVeh(slotIndex).active = 0
            ELSE
                RockObjBlocked parkVeh(slotIndex).x, parkVeh(slotIndex).z, parkVeh(slotIndex).dirX, parkVeh(slotIndex).dirZ, parkVeh(slotIndex).lenVal + 2.0, parkVeh(slotIndex).widVal + 2.0, TUNNEL_ROCK_OBJECT_PAD, blockVal
                IF blockVal THEN parkVeh(slotIndex).active = 0
            END IF
        END IF
    NEXT

    FOR slotIndex = 0 TO MAX_TRACK_STANDS - 1
        IF trackStand(slotIndex).active THEN
            RockObjBlocked trackStand(slotIndex).centerX, trackStand(slotIndex).centerZ, trackStand(slotIndex).dirX, trackStand(slotIndex).dirZ, trackStand(slotIndex).halfLen * 2.0, trackStand(slotIndex).baseDepth, TUNNEL_ROCK_OBJECT_PAD, blockVal
            IF blockVal THEN trackStand(slotIndex).active = 0
        END IF
    NEXT

    FOR slotIndex = 0 TO MAX_CITY_TOWERS - 1
        IF cityTower(slotIndex).active THEN
            RockObjBlocked cityTower(slotIndex).x, cityTower(slotIndex).z, 1, 0, cityTower(slotIndex).lenVal + 16.0, cityTower(slotIndex).widVal + 16.0, TUNNEL_ROCK_OBJECT_PAD, blockVal
            IF blockVal THEN cityTower(slotIndex).active = 0
        END IF
    NEXT

    FOR slotIndex = 0 TO MAX_TRACK_LIFE - 1
        IF trackLife(slotIndex).active THEN
            lenVal = trackLife(slotIndex).lenVal
            widVal = trackLife(slotIndex).widVal
            IF lenVal < 2.0 THEN lenVal = 2.0
            IF widVal < 2.0 THEN widVal = 2.0
            RockObjBlocked trackLife(slotIndex).x, trackLife(slotIndex).z, trackLife(slotIndex).dirX, trackLife(slotIndex).dirZ, lenVal + 4.0, widVal + 4.0, TUNNEL_ROCK_OBJECT_PAD, blockVal
            IF blockVal THEN trackLife(slotIndex).active = 0
        END IF
    NEXT

    FOR slotIndex = 0 TO MAX_MARSHALS - 1
        IF trackMarshal(slotIndex).active THEN
            RockObjBlocked trackMarshal(slotIndex).x, trackMarshal(slotIndex).z, trackMarshal(slotIndex).dirX, trackMarshal(slotIndex).dirZ, 4.0, 4.0, TUNNEL_ROCK_OBJECT_PAD, blockVal
            IF blockVal THEN trackMarshal(slotIndex).active = 0
        END IF
    NEXT

    FOR slotIndex = 0 TO MAX_LAKES - 1
        IF lakeObj(slotIndex).active THEN
            RockObjBlocked lakeObj(slotIndex).centerX, lakeObj(slotIndex).centerZ, lakeObj(slotIndex).dirX, lakeObj(slotIndex).dirZ, lakeObj(slotIndex).halfLen * 2.0, lakeObj(slotIndex).halfWid * 2.0, TUNNEL_ROCK_OBJECT_PAD, blockVal
            IF blockVal THEN lakeObj(slotIndex).active = 0
        END IF
    NEXT

    FOR slotIndex = 0 TO MAX_LAKE_BOATS - 1
        IF lakeBoat(slotIndex).active THEN
            IF lakeBoat(slotIndex).lakeIndex < 0 OR lakeBoat(slotIndex).lakeIndex >= MAX_LAKES THEN
                lakeBoat(slotIndex).active = 0
            ELSEIF lakeObj(lakeBoat(slotIndex).lakeIndex).active = 0 THEN
                lakeBoat(slotIndex).active = 0
            ELSE
                RockObjBlocked lakeBoat(slotIndex).x, lakeBoat(slotIndex).z, lakeBoat(slotIndex).dirX, lakeBoat(slotIndex).dirZ, lakeBoat(slotIndex).lenVal + 2.0, lakeBoat(slotIndex).widVal + 2.0, TUNNEL_ROCK_OBJECT_PAD, blockVal
                IF blockVal THEN lakeBoat(slotIndex).active = 0
            END IF
        END IF
    NEXT

    FOR slotIndex = 0 TO MAX_COLLIDERS - 1
        IF worldCollider(slotIndex).active THEN
            RockObjBlocked worldCollider(slotIndex).centerX, worldCollider(slotIndex).centerZ, worldCollider(slotIndex).dirX, worldCollider(slotIndex).dirZ, worldCollider(slotIndex).lenVal, worldCollider(slotIndex).widVal, TUNNEL_ROCK_OBJECT_PAD, blockVal
            IF blockVal THEN worldCollider(slotIndex).active = 0
        END IF
    NEXT

    FOR chunkIndex = 0 TO SCENE_CHUNK_COUNT - 1
        FOR objSlot = 0 TO gSceneChunk(chunkIndex).objCount - 1
            IF gSceneChunk(chunkIndex).objKind(objSlot) <> 0 THEN
                dataPos = objSlot * SCENE_OBJ_DATA_STRIDE
                objX = gSceneChunk(chunkIndex).objData(dataPos + 0)
                objZ = gSceneChunk(chunkIndex).objData(dataPos + 2)
                lenVal = gSceneChunk(chunkIndex).objData(dataPos + 5)
                widVal = gSceneChunk(chunkIndex).objData(dataPos + 6)
                RockObjBlocked objX, objZ, gSceneChunk(chunkIndex).objData(dataPos + 3), gSceneChunk(chunkIndex).objData(dataPos + 4), lenVal, widVal, TUNNEL_ROCK_OBJECT_PAD, blockVal
                IF blockVal THEN
                    gSceneChunk(chunkIndex).objKind(objSlot) = 0
                    gSceneChunk(chunkIndex).objTex(objSlot) = -1
                END IF
            END IF
        NEXT
    NEXT
END SUB



' Sub TunnelHillFactor: hladka vaha horskeho masivu kolem tunelu.

SUB TunnelHillFactor (pointIndex AS LONG, factorVal AS SINGLE)
    DIM startIndex AS LONG
    DIM endIndex AS LONG
    DIM hillStart AS LONG
    DIM hillEnd AS LONG
    DIM tVal AS SINGLE

    factorVal = 0

    startIndex = TUNNEL_A_START
    endIndex = TUNNEL_A_END
    IF startIndex < 0 THEN startIndex = 0
    IF endIndex >= trackCount THEN endIndex = trackCount - 1
    IF endIndex <= startIndex THEN EXIT SUB

    hillStart = startIndex - TUNNEL_HILL_RAMP
    IF hillStart < 0 THEN hillStart = 0
    hillEnd = endIndex + TUNNEL_HILL_RAMP
    IF hillEnd >= trackCount THEN hillEnd = trackCount - 1

    IF pointIndex >= startIndex AND pointIndex <= endIndex THEN
        factorVal = 1.0
    ELSEIF pointIndex >= hillStart AND pointIndex < startIndex THEN
        tVal = (pointIndex - hillStart + 1) / (startIndex - hillStart + 1)
        factorVal = tVal * tVal * (3.0 - 2.0 * tVal)
    ELSEIF pointIndex > endIndex AND pointIndex <= hillEnd THEN
        tVal = (pointIndex - endIndex) / (hillEnd - endIndex + 1)
        factorVal = 1.0 - tVal * tVal * (3.0 - 2.0 * tVal)
    END IF

    IF factorVal < 0 THEN factorVal = 0
    IF factorVal > 1 THEN factorVal = 1
END SUB



' Sub ApplyGeneratedRiverBridge: prida rovny most pres vodni pas.

SUB ApplyGeneratedRiverBridge
    DIM tryIndex AS LONG
    DIM centerIndex AS LONG
    DIM pointIndex AS LONG
    DIM startIndex AS LONG
    DIM endIndex AS LONG
    DIM rampStart AS LONG
    DIM rampEnd AS LONG
    DIM spanVal AS LONG
    DIM flatY AS SINGLE
    DIM waterY AS SINGLE
    DIM tVal AS SINGLE
    DIM smoothVal AS SINGLE
    DIM srcY AS SINGLE
    DIM curveVal AS SINGLE
    DIM turnDir AS LONG
    DIM okVal AS _BYTE
    DIM blockVal AS _BYTE

    gRiverBridgeOn = 0
    gRiverBridgeIndex = 0

    IF GEN_RIVER_BRIDGE_ON = 0 THEN EXIT SUB
    IF trackCount < GEN_RIVER_BRIDGE_MIN_MARGIN * 2 + GEN_RIVER_BRIDGE_SPAN_MIN THEN EXIT SUB

    okVal = 0
    centerIndex = trackCount \ 2

    FOR tryIndex = 0 TO 35
        centerIndex = GEN_RIVER_BRIDGE_MIN_MARGIN + INT(RND * (trackCount - GEN_RIVER_BRIDGE_MIN_MARGIN * 2))
        IF centerIndex < TUNNEL_A_START - 42 OR centerIndex > TUNNEL_A_END + 42 THEN
            RockObjBlocked trackPath(centerIndex).x, trackPath(centerIndex).z, trackPath(centerIndex).nx, trackPath(centerIndex).nz, GEN_RIVER_HALF_LEN_MIN * 2.0 + GEN_RIVER_HALF_LEN_EXTRA * 2.0, GEN_RIVER_HALF_WID_MIN * 2.0 + GEN_RIVER_HALF_WID_EXTRA * 2.0, TUNNEL_ROCK_OBJECT_PAD, blockVal
            IF blockVal = 0 THEN
                GetCurveInfo centerIndex, curveVal, turnDir
                IF ABS(curveVal) < .045 THEN
                    okVal = -1
                    EXIT FOR
                END IF
            END IF
        END IF
    NEXT

    IF okVal = 0 THEN
        centerIndex = trackCount \ 2
        RockObjBlocked trackPath(centerIndex).x, trackPath(centerIndex).z, trackPath(centerIndex).nx, trackPath(centerIndex).nz, GEN_RIVER_HALF_LEN_MIN * 2.0 + GEN_RIVER_HALF_LEN_EXTRA * 2.0, GEN_RIVER_HALF_WID_MIN * 2.0 + GEN_RIVER_HALF_WID_EXTRA * 2.0, TUNNEL_ROCK_OBJECT_PAD, blockVal
        IF blockVal THEN EXIT SUB
    END IF

    spanVal = GEN_RIVER_BRIDGE_SPAN_MIN + INT(RND * GEN_RIVER_BRIDGE_SPAN_EXTRA)
    startIndex = centerIndex - spanVal \ 2
    endIndex = centerIndex + spanVal \ 2

    IF startIndex < GEN_RIVER_BRIDGE_MIN_MARGIN THEN startIndex = GEN_RIVER_BRIDGE_MIN_MARGIN
    IF endIndex >= trackCount - GEN_RIVER_BRIDGE_MIN_MARGIN THEN endIndex = trackCount - GEN_RIVER_BRIDGE_MIN_MARGIN - 1
    IF endIndex <= startIndex THEN EXIT SUB

    flatY = trackPath(centerIndex).y + 5.0 + RND * 5.5
    waterY = flatY - GEN_RIVER_BRIDGE_CLEAR - RND * 3.5

    rampStart = startIndex - GEN_RIVER_BRIDGE_RAMP
    IF rampStart < 0 THEN rampStart = 0
    FOR pointIndex = rampStart TO startIndex - 1
        tVal = (pointIndex - rampStart + 1) / (startIndex - rampStart + 1)
        smoothVal = tVal * tVal * (3.0 - 2.0 * tVal)
        srcY = trackPath(pointIndex).y
        trackPath(pointIndex).y = srcY * (1.0 - smoothVal) + flatY * smoothVal
    NEXT

    FOR pointIndex = startIndex TO endIndex
        trackPath(pointIndex).y = flatY
        trackPath(pointIndex).groundY = waterY - .18
        trackPath(pointIndex).bridgeMode = ROAD_BRIDGE
    NEXT

    rampEnd = endIndex + GEN_RIVER_BRIDGE_RAMP
    IF rampEnd >= trackCount THEN rampEnd = trackCount - 1
    FOR pointIndex = endIndex + 1 TO rampEnd
        tVal = (pointIndex - endIndex) / (rampEnd - endIndex + 1)
        smoothVal = tVal * tVal * (3.0 - 2.0 * tVal)
        srcY = trackPath(pointIndex).y
        trackPath(pointIndex).y = flatY * (1.0 - smoothVal) + srcY * smoothVal
    NEXT

    gRiverBridgeOn = -1
    gRiverBridgeIndex = centerIndex
    gRiverCenterX = trackPath(centerIndex).x
    gRiverCenterY = waterY + .08
    gRiverCenterZ = trackPath(centerIndex).z
    gRiverDirX = trackPath(centerIndex).nx
    gRiverDirZ = trackPath(centerIndex).nz
    gRiverFaceX = trackPath(centerIndex).tx
    gRiverFaceZ = trackPath(centerIndex).tz
    gRiverHalfLen = GEN_RIVER_HALF_LEN_MIN + RND * GEN_RIVER_HALF_LEN_EXTRA
    gRiverHalfWid = GEN_RIVER_HALF_WID_MIN + RND * GEN_RIVER_HALF_WID_EXTRA
END SUB



' Sub InitDriveZones: sestavi zamykatelne useky pro tunel a mosty.

SUB InitDriveZones
    DIM pointIndex AS LONG
    DIM startIndex AS LONG
    DIM endIndex AS LONG

    FOR pointIndex = 0 TO MAX_DRIVE_ZONES - 1
        gDriveZone(pointIndex).active = 0
        gDriveZone(pointIndex).zoneId = 0
        gDriveZone(pointIndex).zoneMode = DRIVE_NORMAL
        gDriveZone(pointIndex).startIndex = 0
        gDriveZone(pointIndex).endIndex = 0
        gDriveZone(pointIndex).lockY = 0
    NEXT

    gDriveZoneCount = 0

    IF TUNNEL_TEST_ON <> 0 THEN
        startIndex = TUNNEL_A_START
        endIndex = TUNNEL_A_END
        IF startIndex < 0 THEN startIndex = 0
        IF endIndex >= trackCount THEN endIndex = trackCount - 1
        IF endIndex > startIndex THEN AddDriveZone DRIVE_TUNNEL, startIndex, endIndex, trackPath(startIndex).y
    END IF

    pointIndex = 0
    DO WHILE pointIndex < trackCount
        IF trackPath(pointIndex).bridgeMode = ROAD_BRIDGE THEN
            startIndex = pointIndex
            DO WHILE pointIndex < trackCount AND trackPath(pointIndex).bridgeMode = ROAD_BRIDGE
                pointIndex = pointIndex + 1
            LOOP
            endIndex = pointIndex - 1
            IF endIndex > startIndex THEN AddDriveZone DRIVE_BRIDGE, startIndex, endIndex, trackPath(startIndex).y
        ELSE
            pointIndex = pointIndex + 1
        END IF
    LOOP
END SUB



' Sub AddDriveZone: ulozi jeden zamykatelny usek trate.

SUB AddDriveZone (zoneMode AS LONG, startIndex AS LONG, endIndex AS LONG, lockY AS SINGLE)
    DIM slotIndex AS LONG

    IF gDriveZoneCount >= MAX_DRIVE_ZONES THEN EXIT SUB

    slotIndex = gDriveZoneCount
    gDriveZone(slotIndex).active = -1
    gDriveZone(slotIndex).zoneId = slotIndex + 1
    gDriveZone(slotIndex).zoneMode = zoneMode
    gDriveZone(slotIndex).startIndex = startIndex
    gDriveZone(slotIndex).endIndex = endIndex
    gDriveZone(slotIndex).lockY = lockY
    gDriveZoneCount = gDriveZoneCount + 1
END SUB



' Sub FindDriveZoneById: najde ulozenou zonu podle interniho ID.

SUB FindDriveZoneById (zoneId AS LONG, slotIndex AS LONG)
    DIM scanIndex AS LONG

    slotIndex = -1
    FOR scanIndex = 0 TO gDriveZoneCount - 1
        IF gDriveZone(scanIndex).active THEN
            IF gDriveZone(scanIndex).zoneId = zoneId THEN
                slotIndex = scanIndex
                EXIT SUB
            END IF
        END IF
    NEXT
END SUB



' Sub FindNearestTrackSpan: najde nejblizsi bod jen v danem useku.

SUB FindNearestTrackSpan (pxVal AS SINGLE, pzVal AS SINGLE, startIndex AS LONG, endIndex AS LONG, sideDist AS SINGLE, halfVal AS SINGLE, roadYVal AS SINGLE, nearestIndex AS LONG)
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM axVal AS SINGLE
    DIM azVal AS SINGLE
    DIM bxVal AS SINGLE
    DIM bzVal AS SINGLE
    DIM segDx AS SINGLE
    DIM segDz AS SINGLE
    DIM segLenSq AS SINGLE
    DIM tVal AS SINGLE
    DIM closeX AS SINGLE
    DIM closeZ AS SINGLE
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM distSq AS SINGLE
    DIM bestDistSq AS SINGLE
    DIM crossVal AS SINGLE
    DIM bestSign AS SINGLE

    bestDistSq = 1E+30
    nearestIndex = startIndex
    halfVal = 6.0
    roadYVal = 0
    bestSign = 1

    IF startIndex < 0 THEN startIndex = 0
    IF endIndex >= trackCount THEN endIndex = trackCount - 1
    IF endIndex <= startIndex THEN
        sideDist = 99999.0
        EXIT SUB
    END IF

    FOR pointIndex = startIndex TO endIndex - 1
        nextIndex = pointIndex + 1

        axVal = trackPath(pointIndex).x
        azVal = trackPath(pointIndex).z
        bxVal = trackPath(nextIndex).x
        bzVal = trackPath(nextIndex).z

        segDx = bxVal - axVal
        segDz = bzVal - azVal
        segLenSq = segDx * segDx + segDz * segDz

        IF segLenSq > .0001 THEN
            tVal = ((pxVal - axVal) * segDx + (pzVal - azVal) * segDz) / segLenSq
            IF tVal < 0 THEN tVal = 0
            IF tVal > 1 THEN tVal = 1

            closeX = axVal + segDx * tVal
            closeZ = azVal + segDz * tVal
            dxVal = pxVal - closeX
            dzVal = pzVal - closeZ
            distSq = dxVal * dxVal + dzVal * dzVal

            IF distSq < bestDistSq THEN
                bestDistSq = distSq
                nearestIndex = pointIndex
                halfVal = trackPath(pointIndex).halfWidth + (trackPath(nextIndex).halfWidth - trackPath(pointIndex).halfWidth) * tVal
                roadYVal = trackPath(pointIndex).y + (trackPath(nextIndex).y - trackPath(pointIndex).y) * tVal
                crossVal = segDx * (pzVal - azVal) - segDz * (pxVal - axVal)

                IF crossVal < 0 THEN
                    bestSign = -1
                ELSE
                    bestSign = 1
                END IF
            END IF
        END IF
    NEXT

    sideDist = SQR(bestDistSq) * bestSign
END SUB



' Sub FindDriveZoneAtCar: hleda novou zonu jen kdyz zadna neni zamcena.

SUB FindDriveZoneAtCar (sideDist AS SINGLE, halfVal AS SINGLE, roadYVal AS SINGLE, nearIndex AS LONG, zoneId AS LONG, zoneMode AS LONG)
    DIM slotIndex AS LONG
    DIM edgeVal AS SINGLE
    DIM fullSide AS SINGLE
    DIM fullHalf AS SINGLE
    DIM fullY AS SINGLE
    DIM fullIndex AS LONG
    DIM rockLong AS SINGLE
    DIM rockSide AS SINGLE

    zoneId = 0
    zoneMode = DRIVE_NORMAL
    sideDist = 99999.0
    halfVal = 0
    roadYVal = 0
    nearIndex = 0

    ' First use the full track to decide whether the car is really inside the
    ' longitudinal range of a zone.  A span-only nearest test can keep matching
    ' the end portal after the car has already left the tunnel/bridge.
    FindNearestTrack gCarWorldX, gCarWorldZ, fullSide, fullHalf, fullY, fullIndex

    FOR slotIndex = 0 TO gDriveZoneCount - 1
        IF gDriveZone(slotIndex).active THEN
            IF fullIndex >= gDriveZone(slotIndex).startIndex AND fullIndex < gDriveZone(slotIndex).endIndex THEN
                FindNearestTrackSpan gCarWorldX, gCarWorldZ, gDriveZone(slotIndex).startIndex, gDriveZone(slotIndex).endIndex, sideDist, halfVal, roadYVal, nearIndex

                edgeVal = halfVal + DRIVE_ZONE_SIDE_PAD
                IF gDriveZone(slotIndex).zoneMode = DRIVE_TUNNEL THEN
                    edgeVal = halfVal + TUNNEL_SIDE_PAD + DRIVE_ZONE_SIDE_PAD
                    IF gTunnelRock.active = 0 THEN InitTunnelRock
                    IF gTunnelRock.active THEN
                        RockLocalPos gCarWorldX, gCarWorldZ, rockLong, rockSide
                        IF ABS(rockLong) > gTunnelRock.radLen + 3.0 THEN edgeVal = -1
                    END IF
                END IF
                IF gDriveZone(slotIndex).zoneMode = DRIVE_BRIDGE THEN edgeVal = halfVal + BRIDGE_DECK_SIDE_PAD + DRIVE_ZONE_SIDE_PAD

                IF ABS(sideDist) <= edgeVal THEN
                    zoneId = gDriveZone(slotIndex).zoneId
                    zoneMode = gDriveZone(slotIndex).zoneMode
                    EXIT SUB
                END IF
            END IF
        END IF
    NEXT
END SUB



' Sub UpdateDriveZone: zamkne nebo odemkne most/tunel podle aktualni polohy.

SUB UpdateDriveZone (oldX AS SINGLE, oldZ AS SINGLE)
    DIM slotIndex AS LONG
    DIM sideVal AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM nearIndex AS LONG
    DIM edgeVal AS SINGLE
    DIM zoneId AS LONG
    DIM zoneMode AS LONG
    DIM fullSide AS SINGLE
    DIM fullHalf AS SINGLE
    DIM fullY AS SINGLE
    DIM fullIndex AS LONG
    DIM rockLong AS SINGLE
    DIM rockSide AS SINGLE

    IF gCarDriveZoneId <> 0 THEN
        FindDriveZoneById gCarDriveZoneId, slotIndex

        IF slotIndex >= 0 THEN
            FindNearestTrack gCarWorldX, gCarWorldZ, fullSide, fullHalf, fullY, fullIndex

            IF fullIndex >= gDriveZone(slotIndex).startIndex AND fullIndex < gDriveZone(slotIndex).endIndex THEN
                FindNearestTrackSpan gCarWorldX, gCarWorldZ, gDriveZone(slotIndex).startIndex, gDriveZone(slotIndex).endIndex, sideVal, halfVal, roadYVal, nearIndex

                edgeVal = halfVal + DRIVE_ZONE_SIDE_PAD
                IF gDriveZone(slotIndex).zoneMode = DRIVE_TUNNEL THEN
                    edgeVal = halfVal + TUNNEL_SIDE_PAD + DRIVE_ZONE_SIDE_PAD
                    IF gTunnelRock.active = 0 THEN InitTunnelRock
                    IF gTunnelRock.active THEN
                        RockLocalPos gCarWorldX, gCarWorldZ, rockLong, rockSide
                        IF ABS(rockLong) > gTunnelRock.radLen + 3.0 THEN edgeVal = -1
                    END IF
                END IF
                IF gDriveZone(slotIndex).zoneMode = DRIVE_BRIDGE THEN edgeVal = halfVal + BRIDGE_DECK_SIDE_PAD + DRIVE_ZONE_SIDE_PAD

                IF ABS(sideVal) <= edgeVal THEN
                    gCarDriveMode = gDriveZone(slotIndex).zoneMode
                    gNearestIndex = nearIndex
                    gCarRoadX = sideVal
                    gCarX = sideVal
                    gRoadHalf = halfVal
                    IF gCarOnRoad THEN
                        gCarWorldY = gCarDriveYLock
                        gCarVertSpeed = 0
                    END IF
                    EXIT SUB
                END IF
            END IF
        END IF

        ' The currently latched bridge/tunnel has really been left.  Reset the
        ' state first; only then may normal road detection run again.
        gCarDriveMode = DRIVE_NORMAL
        gCarDriveZoneId = 0
        gCarDriveYLock = gCarWorldY
    END IF

    FindDriveZoneAtCar sideVal, halfVal, roadYVal, nearIndex, zoneId, zoneMode

    IF zoneId <> 0 THEN
        gCarDriveMode = zoneMode
        gCarDriveZoneId = zoneId
        gCarDriveYLock = roadYVal
        gNearestIndex = nearIndex
        gCarRoadX = sideVal
        gCarX = sideVal
        gRoadHalf = halfVal
        IF gCarOnRoad THEN
            gCarWorldY = gCarDriveYLock
            gCarVertSpeed = 0
        END IF
    ELSE
        gCarDriveMode = DRIVE_NORMAL
        gCarDriveZoneId = 0
        gCarDriveYLock = gCarWorldY
    END IF
END SUB



' Sub ValidateTrackCrossings: kontroluje krizeni segmentu trate a pocita problematicka krizeni.

SUB ValidateTrackCrossings
    DIM pointIndex AS LONG
    DIM otherIndex AS LONG
    DIM nextIndex AS LONG
    DIM otherNext AS LONG
    DIM sepVal AS LONG
    DIM hitVal AS _BYTE
    DIM tA AS SINGLE
    DIM tB AS SINGLE
    DIM yA AS SINGLE
    DIM yB AS SINGLE
    DIM clearVal AS SINGLE
    DIM modeA AS LONG
    DIM modeB AS LONG

    gTrackCrossingCount = 0
    gTrackBadCrossingCount = 0

    IF trackCount < 4 THEN EXIT SUB

    FOR pointIndex = 0 TO trackCount - 1
        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        FOR otherIndex = pointIndex + 2 TO trackCount - 1
            otherNext = otherIndex + 1
            IF otherNext >= trackCount THEN otherNext = 0

            sepVal = otherIndex - pointIndex
            IF sepVal < 0 THEN sepVal = -sepVal
            IF sepVal > trackCount - sepVal THEN sepVal = trackCount - sepVal

            IF sepVal > 24 THEN
                SegmentCrossTest trackPath(pointIndex).x, trackPath(pointIndex).z, trackPath(nextIndex).x, trackPath(nextIndex).z, trackPath(otherIndex).x, trackPath(otherIndex).z, trackPath(otherNext).x, trackPath(otherNext).z, hitVal, tA, tB

                IF hitVal THEN
                    gTrackCrossingCount = gTrackCrossingCount + 1

                    yA = trackPath(pointIndex).y + (trackPath(nextIndex).y - trackPath(pointIndex).y) * tA
                    yB = trackPath(otherIndex).y + (trackPath(otherNext).y - trackPath(otherIndex).y) * tB

                    clearVal = ABS(yA - yB)
                    modeA = trackPath(pointIndex).bridgeMode
                    modeB = trackPath(otherIndex).bridgeMode

                    IF clearVal < MIN_BRIDGE_CLEARANCE THEN gTrackBadCrossingCount = gTrackBadCrossingCount + 1
                    IF modeA = modeB THEN gTrackBadCrossingCount = gTrackBadCrossingCount + 1
                    IF modeA = ROAD_NORMAL AND modeB = ROAD_NORMAL THEN gTrackBadCrossingCount = gTrackBadCrossingCount + 1
                END IF
            END IF
        NEXT
    NEXT
END SUB



' Sub SegmentCrossTest: testuje, jestli se dva 2D segmenty protinaji.

SUB SegmentCrossTest (axVal AS SINGLE, azVal AS SINGLE, bxVal AS SINGLE, bzVal AS SINGLE, cxVal AS SINGLE, czVal AS SINGLE, dxVal AS SINGLE, dzVal AS SINGLE, hitVal AS _BYTE, tA AS SINGLE, tB AS SINGLE)
    DIM abxVal AS SINGLE
    DIM abzVal AS SINGLE
    DIM cdxVal AS SINGLE
    DIM cdzVal AS SINGLE
    DIM acxVal AS SINGLE
    DIM aczVal AS SINGLE
    DIM denVal AS SINGLE

    hitVal = 0
    tA = 0
    tB = 0

    abxVal = bxVal - axVal
    abzVal = bzVal - azVal
    cdxVal = dxVal - cxVal
    cdzVal = dzVal - czVal
    acxVal = cxVal - axVal
    aczVal = czVal - azVal

    denVal = abxVal * cdzVal - abzVal * cdxVal

    IF ABS(denVal) < .00001 THEN EXIT SUB

    tA = (acxVal * cdzVal - aczVal * cdxVal) / denVal
    tB = (acxVal * abzVal - aczVal * abxVal) / denVal

    IF tA > .001 AND tA < .999 AND tB > .001 AND tB < .999 THEN hitVal = -1
END SUB



' Sub CalcCatmull: vypocita bod Catmull-Rom interpolace.

SUB CalcCatmull (aVal AS SINGLE, bVal AS SINGLE, cVal AS SINGLE, dVal AS SINGLE, tVal AS SINGLE, outVal AS SINGLE)
    DIM t2 AS SINGLE
    DIM t3 AS SINGLE

    t2 = tVal * tVal
    t3 = t2 * tVal

    outVal = .5 * ((2.0 * bVal) + (-aVal + cVal) * tVal + (2.0 * aVal - 5.0 * bVal + 4.0 * cVal - dVal) * t2 + (-aVal + 3.0 * bVal - 3.0 * cVal + dVal) * t3)
END SUB



' Sub SmoothRoadProfile: vyhladi vyskovy profil silnice.

SUB SmoothRoadProfile
    DIM passIndex AS LONG
    DIM pointIndex AS LONG
    DIM prevIndex AS LONG
    DIM nextIndex AS LONG
    REDIM workY(0 TO trackCount - 1) AS SINGLE

    FOR passIndex = 1 TO 3
        FOR pointIndex = 0 TO trackCount - 1
            prevIndex = pointIndex - 1
            IF prevIndex < 0 THEN prevIndex = trackCount - 1

            nextIndex = pointIndex + 1
            IF nextIndex >= trackCount THEN nextIndex = 0

            workY(pointIndex) = trackPath(prevIndex).y * .22 + trackPath(pointIndex).y * .56 + trackPath(nextIndex).y * .22
        NEXT

        FOR pointIndex = 0 TO trackCount - 1
            trackPath(pointIndex).y = workY(pointIndex)
        NEXT
    NEXT
END SUB



' Sub ClampRoadGrade: omezi prilis prudke sklony silnice.

SUB ClampRoadGrade
    DIM passIndex AS LONG
    DIM pointIndex AS LONG
    DIM prevIndex AS LONG
    DIM nextIndex AS LONG
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM segSize AS SINGLE
    DIM maxDelta AS SINGLE
    DIM deltaVal AS SINGLE

    FOR passIndex = 1 TO 2
        FOR pointIndex = 1 TO trackCount - 1
            prevIndex = pointIndex - 1

            dxVal = trackPath(pointIndex).x - trackPath(prevIndex).x
            dzVal = trackPath(pointIndex).z - trackPath(prevIndex).z
            segSize = SQR(dxVal * dxVal + dzVal * dzVal)
            maxDelta = segSize * ROAD_MAX_GRADE
            deltaVal = trackPath(pointIndex).y - trackPath(prevIndex).y

            IF deltaVal > maxDelta THEN trackPath(pointIndex).y = trackPath(prevIndex).y + maxDelta
            IF deltaVal < -maxDelta THEN trackPath(pointIndex).y = trackPath(prevIndex).y - maxDelta
        NEXT

        FOR pointIndex = trackCount - 2 TO 0 STEP -1
            nextIndex = pointIndex + 1

            dxVal = trackPath(nextIndex).x - trackPath(pointIndex).x
            dzVal = trackPath(nextIndex).z - trackPath(pointIndex).z
            segSize = SQR(dxVal * dxVal + dzVal * dzVal)
            maxDelta = segSize * ROAD_MAX_GRADE
            deltaVal = trackPath(pointIndex).y - trackPath(nextIndex).y

            IF deltaVal > maxDelta THEN trackPath(pointIndex).y = trackPath(nextIndex).y + maxDelta
            IF deltaVal < -maxDelta THEN trackPath(pointIndex).y = trackPath(nextIndex).y - maxDelta
        NEXT
    NEXT
END SUB



' Sub BuildGroundProfile: vytvori vysku travnateho terenu kolem trati.

SUB BuildGroundProfile
    DIM passIndex AS LONG
    DIM pointIndex AS LONG
    DIM prevIndex AS LONG
    DIM nextIndex AS LONG
    DIM thetaVal AS SINGLE
    DIM reliefA AS SINGLE
    DIM reliefB AS SINGLE
    DIM reliefC AS SINGLE
    DIM phaseA AS SINGLE
    DIM phaseB AS SINGLE
    DIM phaseC AS SINGLE
    DIM ridgeVal AS SINGLE
    REDIM workGround(0 TO trackCount - 1) AS SINGLE

    reliefA = 6.0 + RND * 10.0
    reliefB = 3.0 + RND * 6.0
    reliefC = 1.7 + RND * 3.4
    IF TRACK_GENERATOR_STYLE = TRACK_STYLE_HILLY THEN
        reliefA = reliefA + 10.0
        reliefB = reliefB + 5.0
        reliefC = reliefC + 2.2
    END IF
    phaseA = RND * PI_VAL * 2.0
    phaseB = RND * PI_VAL * 2.0
    phaseC = RND * PI_VAL * 2.0

    FOR pointIndex = 0 TO trackCount - 1
        thetaVal = pointIndex * PI_VAL * 2.0 / trackCount
        ridgeVal = SIN(thetaVal * 3.0 + phaseA)
        IF ridgeVal < 0 THEN ridgeVal = ridgeVal * .45
        workGround(pointIndex) = trackPath(pointIndex).y * .18 + ridgeVal * reliefA + COS(thetaVal * 7.0 + phaseB) * reliefB + SIN(thetaVal * 13.0 + phaseC) * reliefC
    NEXT

    FOR passIndex = 1 TO 4
        FOR pointIndex = 0 TO trackCount - 1
            prevIndex = pointIndex - 1
            IF prevIndex < 0 THEN prevIndex = trackCount - 1

            nextIndex = pointIndex + 1
            IF nextIndex >= trackCount THEN nextIndex = 0

            trackPath(pointIndex).groundY = workGround(prevIndex) * .20 + workGround(pointIndex) * .60 + workGround(nextIndex) * .20
        NEXT

        FOR pointIndex = 0 TO trackCount - 1
            workGround(pointIndex) = trackPath(pointIndex).groundY
        NEXT
    NEXT

    FOR pointIndex = 0 TO trackCount - 1
        trackPath(pointIndex).groundY = workGround(pointIndex) - 1.15
        IF trackPath(pointIndex).groundY > trackPath(pointIndex).y - .45 THEN trackPath(pointIndex).groundY = trackPath(pointIndex).y - .45
    NEXT
END SUB



' Sub BuildTrackFrames: spocita tangent, normalu a delku pro kazdy bod trate.

SUB BuildTrackFrames
    DIM pointIndex AS LONG
    DIM prevIndex AS LONG
    DIM nextIndex AS LONG
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM vecSize AS SINGLE
    DIM segDx AS SINGLE
    DIM segDz AS SINGLE

    FOR pointIndex = 0 TO trackCount - 1
        prevIndex = pointIndex - 1
        IF prevIndex < 0 THEN prevIndex = trackCount - 1

        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        dxVal = trackPath(nextIndex).x - trackPath(prevIndex).x
        dzVal = trackPath(nextIndex).z - trackPath(prevIndex).z
        vecSize = SQR(dxVal * dxVal + dzVal * dzVal)
        IF vecSize < .001 THEN vecSize = 1

        trackPath(pointIndex).tx = dxVal / vecSize
        trackPath(pointIndex).tz = dzVal / vecSize
        trackPath(pointIndex).nx = -trackPath(pointIndex).tz
        trackPath(pointIndex).nz = trackPath(pointIndex).tx
    NEXT

    trackLength = 0
    trackPath(0).distVal = 0

    FOR pointIndex = 1 TO trackCount - 1
        segDx = trackPath(pointIndex).x - trackPath(pointIndex - 1).x
        segDz = trackPath(pointIndex).z - trackPath(pointIndex - 1).z
        trackLength = trackLength + SQR(segDx * segDx + segDz * segDz)
        trackPath(pointIndex).distVal = trackLength
    NEXT

    segDx = trackPath(0).x - trackPath(trackCount - 1).x
    segDz = trackPath(0).z - trackPath(trackCount - 1).z
    trackLength = trackLength + SQR(segDx * segDx + segDz * segDz)
END SUB



' Sub ApplyCurveRoadWidening: v zatackach roztahne okraje vozovky.

SUB ApplyCurveRoadWidening
    DIM pointIndex AS LONG
    DIM prevIndex AS LONG
    DIM nextIndex AS LONG
    DIM dotVal AS SINGLE
    DIM crossVal AS SINGLE
    DIM curveVal AS SINGLE
    DIM widenVal AS SINGLE
    DIM runoffVal AS SINGLE

    IF trackCount < 3 THEN EXIT SUB

    FOR pointIndex = 0 TO trackCount - 1
        prevIndex = pointIndex - 1
        IF prevIndex < 0 THEN prevIndex = trackCount - 1

        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        dotVal = trackPath(prevIndex).tx * trackPath(nextIndex).tx + trackPath(prevIndex).tz * trackPath(nextIndex).tz
        IF dotVal > 1 THEN dotVal = 1
        IF dotVal < -1 THEN dotVal = -1

        crossVal = trackPath(prevIndex).tx * trackPath(nextIndex).tz - trackPath(prevIndex).tz * trackPath(nextIndex).tx
        curveVal = ABS(crossVal) * (1.0 - dotVal * .25)

        widenVal = 0
        IF curveVal > ROAD_CURVE_WIDEN_START THEN
            widenVal = (curveVal - ROAD_CURVE_WIDEN_START) * ROAD_CURVE_WIDEN_GAIN
            IF widenVal > ROAD_CURVE_WIDEN_MAX THEN widenVal = ROAD_CURVE_WIDEN_MAX
        END IF

        runoffVal = 0
        IF curveVal > ROAD_RUNOFF_CURVE_MIN THEN
            runoffVal = (curveVal - ROAD_RUNOFF_CURVE_MIN) * ROAD_RUNOFF_GAIN
            IF runoffVal > ROAD_RUNOFF_MAX THEN runoffVal = ROAD_RUNOFF_MAX
        END IF

        trackPath(pointIndex).curveVal = curveVal
        IF crossVal >= 0 THEN
            trackPath(pointIndex).turnDir = -1
        ELSE
            trackPath(pointIndex).turnDir = 1
        END IF
        trackPath(pointIndex).runoffWidth = runoffVal

        trackPath(pointIndex).halfWidth = trackPath(pointIndex).halfWidth + widenVal
        IF trackPath(pointIndex).halfWidth > 11.2 THEN trackPath(pointIndex).halfWidth = 11.2
    NEXT
END SUB



' Sub CalcYawFromDelta: prevede smerovy vektor na uhel natoceni auta.

SUB CalcYawFromDelta (dxVal AS SINGLE, dzVal AS SINGLE, yawVal AS SINGLE)
    IF ABS(dzVal) < .0001 THEN
        IF dxVal >= 0 THEN
            yawVal = PI_VAL * .5
        ELSE
            yawVal = -PI_VAL * .5
        END IF
    ELSE
        yawVal = ATN(dxVal / dzVal)
        IF dzVal < 0 THEN
            IF dxVal >= 0 THEN
                yawVal = yawVal + PI_VAL
            ELSE
                yawVal = yawVal - PI_VAL
            END IF
        END IF
    END IF
END SUB



' Sub FindNearestTrack: najde nejblizsi bod silnice s ohledem na vyskovou vrstvu.

SUB FindNearestTrack (pxVal AS SINGLE, pzVal AS SINGLE, sideDist AS SINGLE, halfVal AS SINGLE, roadYVal AS SINGLE, nearestIndex AS LONG)
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM axVal AS SINGLE
    DIM azVal AS SINGLE
    DIM bxVal AS SINGLE
    DIM bzVal AS SINGLE
    DIM segDx AS SINGLE
    DIM segDz AS SINGLE
    DIM segLenSq AS SINGLE
    DIM tVal AS SINGLE
    DIM closeX AS SINGLE
    DIM closeZ AS SINGLE
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM distSq AS SINGLE
    DIM bestScore AS SINGLE
    DIM bestDistSq AS SINGLE
    DIM scoreVal AS SINGLE
    DIM crossVal AS SINGLE
    DIM bestSign AS SINGLE
    DIM roadYTemp AS SINGLE
    DIM heightDiff AS SINGLE

    bestScore = 1E+30
    bestDistSq = 1E+30
    nearestIndex = 0
    halfVal = 6.0
    roadYVal = 0
    bestSign = 1

    FOR pointIndex = 0 TO trackCount - 1
        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        axVal = trackPath(pointIndex).x
        azVal = trackPath(pointIndex).z
        bxVal = trackPath(nextIndex).x
        bzVal = trackPath(nextIndex).z

        segDx = bxVal - axVal
        segDz = bzVal - azVal
        segLenSq = segDx * segDx + segDz * segDz

        IF segLenSq > .0001 THEN
            tVal = ((pxVal - axVal) * segDx + (pzVal - azVal) * segDz) / segLenSq
            IF tVal < 0 THEN tVal = 0
            IF tVal > 1 THEN tVal = 1

            closeX = axVal + segDx * tVal
            closeZ = azVal + segDz * tVal
            dxVal = pxVal - closeX
            dzVal = pzVal - closeZ
            distSq = dxVal * dxVal + dzVal * dzVal

            roadYTemp = trackPath(pointIndex).y + (trackPath(nextIndex).y - trackPath(pointIndex).y) * tVal
            heightDiff = roadYTemp - gCarWorldY

            ' At a bridge crossing, two roads can share nearly the same X/Z.
            ' Prefer the road layer close to the current car height, otherwise the car
            ' can snap from the bridge to the underpass or the other way around.
            scoreVal = distSq + heightDiff * heightDiff * ROAD_LAYER_HEIGHT_WEIGHT

            IF scoreVal < bestScore THEN
                bestScore = scoreVal
                bestDistSq = distSq
                nearestIndex = pointIndex
                halfVal = trackPath(pointIndex).halfWidth + (trackPath(nextIndex).halfWidth - trackPath(pointIndex).halfWidth) * tVal
                roadYVal = roadYTemp
                crossVal = segDx * (pzVal - azVal) - segDz * (pxVal - axVal)

                IF crossVal < 0 THEN
                    bestSign = -1
                ELSE
                    bestSign = 1
                END IF
            END IF
        END IF
    NEXT

    sideDist = SQR(bestDistSq) * bestSign
END SUB



' Sub FindNearestTrackXZ: najde nejblizsi bod silnice jen podle pudorysu X/Z.

SUB FindNearestTrackXZ (pxVal AS SINGLE, pzVal AS SINGLE, sideDist AS SINGLE, halfVal AS SINGLE, roadYVal AS SINGLE, nearestIndex AS LONG)
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM axVal AS SINGLE
    DIM azVal AS SINGLE
    DIM bxVal AS SINGLE
    DIM bzVal AS SINGLE
    DIM segDx AS SINGLE
    DIM segDz AS SINGLE
    DIM segLenSq AS SINGLE
    DIM tVal AS SINGLE
    DIM closeX AS SINGLE
    DIM closeZ AS SINGLE
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM distSq AS SINGLE
    DIM bestDistSq AS SINGLE
    DIM crossVal AS SINGLE
    DIM bestSign AS SINGLE

    bestDistSq = 1E+30
    nearestIndex = 0
    halfVal = 6.0
    roadYVal = 0
    bestSign = 1

    IF trackCount < 2 THEN
        sideDist = 0
        EXIT SUB
    END IF

    FOR pointIndex = 0 TO trackCount - 1
        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        axVal = trackPath(pointIndex).x
        azVal = trackPath(pointIndex).z
        bxVal = trackPath(nextIndex).x
        bzVal = trackPath(nextIndex).z

        segDx = bxVal - axVal
        segDz = bzVal - azVal
        segLenSq = segDx * segDx + segDz * segDz

        IF segLenSq > .0001 THEN
            tVal = ((pxVal - axVal) * segDx + (pzVal - azVal) * segDz) / segLenSq
            IF tVal < 0 THEN tVal = 0
            IF tVal > 1 THEN tVal = 1

            closeX = axVal + segDx * tVal
            closeZ = azVal + segDz * tVal
            dxVal = pxVal - closeX
            dzVal = pzVal - closeZ
            distSq = dxVal * dxVal + dzVal * dzVal

            IF distSq < bestDistSq THEN
                bestDistSq = distSq
                nearestIndex = pointIndex
                halfVal = trackPath(pointIndex).halfWidth + (trackPath(nextIndex).halfWidth - trackPath(pointIndex).halfWidth) * tVal
                roadYVal = trackPath(pointIndex).y + (trackPath(nextIndex).y - trackPath(pointIndex).y) * tVal
                crossVal = segDx * (pzVal - azVal) - segDz * (pxVal - axVal)

                IF crossVal < 0 THEN
                    bestSign = -1
                ELSE
                    bestSign = 1
                END IF
            END IF
        END IF
    NEXT

    sideDist = SQR(bestDistSq) * bestSign
END SUB



' Sub GetRoadHeightAtWorld: vrati vysku vozovky pod zadanymi souradnicemi.

SUB GetRoadHeightAtWorld (pxVal AS SINGLE, pzVal AS SINGLE, roadYVal AS SINGLE)
    DIM sideVal AS SINGLE
    DIM halfVal AS SINGLE
    DIM nearIndex AS LONG

    FindNearestTrack pxVal, pzVal, sideVal, halfVal, roadYVal, nearIndex
END SUB



' Sub GetGroundHeightAtWorld: vrati vysku travnateho terenu pod zadanymi souradnicemi.

SUB GetGroundHeightAtWorld (pxVal AS SINGLE, pzVal AS SINGLE, groundYVal AS SINGLE)
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM axVal AS SINGLE
    DIM azVal AS SINGLE
    DIM bxVal AS SINGLE
    DIM bzVal AS SINGLE
    DIM segDx AS SINGLE
    DIM segDz AS SINGLE
    DIM segLenSq AS SINGLE
    DIM tVal AS SINGLE
    DIM closeX AS SINGLE
    DIM closeZ AS SINGLE
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM distSq AS SINGLE
    DIM bestSq AS SINGLE

    IF trackCount < 2 THEN
        groundYVal = 0
        EXIT SUB
    END IF

    bestSq = 1E+30
    groundYVal = trackPath(0).groundY

    FOR pointIndex = 0 TO trackCount - 1
        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        axVal = trackPath(pointIndex).x
        azVal = trackPath(pointIndex).z
        bxVal = trackPath(nextIndex).x
        bzVal = trackPath(nextIndex).z

        segDx = bxVal - axVal
        segDz = bzVal - azVal
        segLenSq = segDx * segDx + segDz * segDz

        IF segLenSq > .0001 THEN
            tVal = ((pxVal - axVal) * segDx + (pzVal - azVal) * segDz) / segLenSq
            IF tVal < 0 THEN tVal = 0
            IF tVal > 1 THEN tVal = 1

            closeX = axVal + segDx * tVal
            closeZ = azVal + segDz * tVal
            dxVal = pxVal - closeX
            dzVal = pzVal - closeZ
            distSq = dxVal * dxVal + dzVal * dzVal

            IF distSq < bestSq THEN
                bestSq = distSq
                groundYVal = trackPath(pointIndex).groundY + (trackPath(nextIndex).groundY - trackPath(pointIndex).groundY) * tVal
            END IF
        END IF
    NEXT
END SUB



' Sub KeepCarAboveRoad: pojistka, aby auto nezustalo pod vozovkou.

SUB KeepCarAboveRoad (roadYVal AS SINGLE, groundYVal AS SINGLE)
    DIM sideVal AS SINGLE
    DIM halfVal AS SINGLE
    DIM deckY AS SINGLE
    DIM deckIndex AS LONG

    IF trackCount < 2 THEN EXIT SUB

    ' This guard is only a road-contact safety net.  If the car is already on
    ' grass, do not pull it vertically back onto a higher road footprint.  A
    ' raised road must be reached by driving along the road/ramp, not by snap-up.
    IF gCarOnRoad = 0 THEN EXIT SUB

    ' Safety net against the camera/physics falling under the road plane.
    ' The normal FindNearestTrack includes a height score so bridges choose the
    ' correct layer.  Here we need pure X/Z membership: if the car is under a
    ' non-bridge road footprint, put it back on the asphalt before rendering.
    FindNearestTrackXZ gCarWorldX, gCarWorldZ, sideVal, halfVal, deckY, deckIndex

    IF ABS(sideVal) <= halfVal + CAR_ROAD_RECLAIM_PAD THEN
        IF trackPath(deckIndex).bridgeMode <> ROAD_BRIDGE THEN
            IF gCarWorldY < deckY - CAR_ROAD_UNDER_GUARD THEN
                gCarWorldY = deckY
                gCarVertSpeed = 0
                gCarOnRoad = -1
                gCarRoadX = sideVal
                gCarX = sideVal
                gRoadHalf = halfVal
                gNearestIndex = deckIndex
                roadYVal = deckY
                GetGroundHeightAtWorld gCarWorldX, gCarWorldZ, groundYVal
            END IF
        END IF
    END IF
END SUB



' Sub WorldToLocal: prevede svetove souradnice do lokalniho prostoru auta.

SUB WorldToLocal (worldX AS SINGLE, worldZ AS SINGLE, localX AS SINGLE, forwardVal AS SINGLE)
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM ca AS SINGLE
    DIM sa AS SINGLE

    dxVal = worldX - gCarWorldX
    dzVal = worldZ - gCarWorldZ

    ca = COS(gCarYaw)
    sa = SIN(gCarYaw)

    localX = dxVal * ca - dzVal * sa
    forwardVal = dxVal * sa + dzVal * ca
END SUB



' Sub WorldToView: prevede svetove souradnice do souradnic relativnich ke kamere.

SUB WorldToView (worldX AS SINGLE, worldZ AS SINGLE, viewX AS SINGLE, viewZ AS SINGLE)
    DIM forwardVal AS SINGLE

    WorldToLocal worldX, worldZ, viewX, forwardVal
    viewZ = 5.0 - forwardVal
END SUB



' Sub CheckUnderSupport: zjisti, jestli je bod v bocni kolizi s betonovou podporou silnice.

SUB CheckUnderSupport (pxVal AS SINGLE, pzVal AS SINGLE, pyVal AS SINGLE, hitVal AS _BYTE, outIndex AS LONG)
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM axVal AS SINGLE
    DIM azVal AS SINGLE
    DIM bxVal AS SINGLE
    DIM bzVal AS SINGLE
    DIM segDx AS SINGLE
    DIM segDz AS SINGLE
    DIM segLenSq AS SINGLE
    DIM tVal AS SINGLE
    DIM closeX AS SINGLE
    DIM closeZ AS SINGLE
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM distSq AS SINGLE
    DIM supportLimit AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYTemp AS SINGLE
    DIM groundYTemp AS SINGLE
    DIM bestSq AS SINGLE
    DIM curbW AS SINGLE
    DIM absSide AS SINGLE

    hitVal = 0
    outIndex = -1

    IF trackCount < 2 THEN EXIT SUB

    bestSq = 1E+30
    curbW = .44

    FOR pointIndex = 0 TO trackCount - 1
        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        axVal = trackPath(pointIndex).x
        azVal = trackPath(pointIndex).z
        bxVal = trackPath(nextIndex).x
        bzVal = trackPath(nextIndex).z

        segDx = bxVal - axVal
        segDz = bzVal - azVal
        segLenSq = segDx * segDx + segDz * segDz

        IF segLenSq > .0001 THEN
            tVal = ((pxVal - axVal) * segDx + (pzVal - azVal) * segDz) / segLenSq
            IF tVal < 0 THEN tVal = 0
            IF tVal > 1 THEN tVal = 1

            closeX = axVal + segDx * tVal
            closeZ = azVal + segDz * tVal
            dxVal = pxVal - closeX
            dzVal = pzVal - closeZ
            distSq = dxVal * dxVal + dzVal * dzVal

            roadYTemp = trackPath(pointIndex).y + (trackPath(nextIndex).y - trackPath(pointIndex).y) * tVal
            groundYTemp = trackPath(pointIndex).groundY + (trackPath(nextIndex).groundY - trackPath(pointIndex).groundY) * tVal

            IF roadYTemp - groundYTemp >= ROAD_EMBANKMENT_MIN THEN
                halfVal = trackPath(pointIndex).halfWidth + (trackPath(nextIndex).halfWidth - trackPath(pointIndex).halfWidth) * tVal
                absSide = ABS(dxVal * trackPath(pointIndex).nx + dzVal * trackPath(pointIndex).nz)

                IF trackPath(pointIndex).bridgeMode = ROAD_BRIDGE OR trackPath(nextIndex).bridgeMode = ROAD_BRIDGE THEN
                    supportLimit = halfVal + BRIDGE_DECK_SIDE_PAD + SUPPORT_COLLISION_PAD
                ELSE
                    supportLimit = halfVal + curbW + ROAD_EMBANKMENT_RUN + SUPPORT_COLLISION_PAD
                END IF

                IF distSq <= supportLimit * supportLimit THEN
                    IF absSide <= supportLimit THEN
                        IF pyVal < roadYTemp - SUPPORT_ROOF_BLOCK THEN
                            IF distSq < bestSq THEN
                                bestSq = distSq
                                outIndex = pointIndex
                                hitVal = -1
                            END IF
                        END IF
                    END IF
                END IF
            END IF
        END IF
    NEXT
END SUB



' Sub HardBlockSupport: resi naraz auta do bocni steny betonove podpory.

SUB HardBlockSupport (oldX AS SINGLE, oldY AS SINGLE, oldZ AS SINGLE, oldSpeed AS SINGLE, oldVertSpeed AS SINGLE, roadYVal AS SINGLE, groundYVal AS SINGLE)
    DIM hitVal AS _BYTE
    DIM blockIndex AS LONG
    DIM nextIndex AS LONG
    DIM axVal AS SINGLE
    DIM azVal AS SINGLE
    DIM bxVal AS SINGLE
    DIM bzVal AS SINGLE
    DIM segDx AS SINGLE
    DIM segDz AS SINGLE
    DIM segLenSq AS SINGLE
    DIM tVal AS SINGLE
    DIM closeX AS SINGLE
    DIM closeZ AS SINGLE
    DIM sideCoord AS SINGLE
    DIM sideSign AS SINGLE
    DIM halfVal AS SINGLE
    DIM supportLimit AS SINGLE
    DIM curbW AS SINGLE
    DIM safeSide AS SINGLE
    DIM safeHalf AS SINGLE
    DIM safeRoadY AS SINGLE
    DIM safeIndex AS LONG

    ' Beton pod silnici je ochrana proti vjeti POD vozovku. NesmI nikdy
    ' blokovat auto, ktere je porad na platne vrstve asfaltu nebo tesne na
    ' obrubniku. Pri jizde do kopce ma Y souradnice jeste hodnotu z predchoziho
    ' kroku, proto je tolerance zamerne vetsi nez SUPPORT_ROOF_BLOCK.
    FindNearestTrack gCarWorldX, gCarWorldZ, safeSide, safeHalf, safeRoadY, safeIndex
    IF ABS(safeSide) <= safeHalf + 1.35 THEN
        IF gCarWorldY >= safeRoadY - 4.0 THEN EXIT SUB
    END IF

    CheckUnderSupport gCarWorldX, gCarWorldZ, gCarWorldY, hitVal, blockIndex
    IF hitVal = 0 THEN EXIT SUB

    ' Hard rule: a supported road is solid underneath.  The car is not allowed
    ' to enter the under-road footprint at all; do not merely nudge it after it
    ' has already become a garage.
    gCarWorldX = oldX
    gCarWorldY = oldY
    gCarWorldZ = oldZ
    gCarSpeed = 0
    gCarVertSpeed = oldVertSpeed
    IF gCarVertSpeed < 0 THEN gCarVertSpeed = 0

    CheckUnderSupport gCarWorldX, gCarWorldZ, gCarWorldY, hitVal, blockIndex

    IF hitVal THEN
        nextIndex = blockIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        axVal = trackPath(blockIndex).x
        azVal = trackPath(blockIndex).z
        bxVal = trackPath(nextIndex).x
        bzVal = trackPath(nextIndex).z

        segDx = bxVal - axVal
        segDz = bzVal - azVal
        segLenSq = segDx * segDx + segDz * segDz
        IF segLenSq < .0001 THEN segLenSq = 1

        tVal = ((gCarWorldX - axVal) * segDx + (gCarWorldZ - azVal) * segDz) / segLenSq
        IF tVal < 0 THEN tVal = 0
        IF tVal > 1 THEN tVal = 1

        closeX = axVal + segDx * tVal
        closeZ = azVal + segDz * tVal

        sideCoord = (gCarWorldX - closeX) * trackPath(blockIndex).nx + (gCarWorldZ - closeZ) * trackPath(blockIndex).nz
        IF sideCoord < 0 THEN
            sideSign = -1
        ELSE
            sideSign = 1
        END IF

        curbW = .44
        halfVal = trackPath(blockIndex).halfWidth + (trackPath(nextIndex).halfWidth - trackPath(blockIndex).halfWidth) * tVal
        IF trackPath(blockIndex).bridgeMode = ROAD_BRIDGE OR trackPath(nextIndex).bridgeMode = ROAD_BRIDGE THEN
            supportLimit = halfVal + BRIDGE_DECK_SIDE_PAD + SUPPORT_COLLISION_PAD + .18
        ELSE
            supportLimit = halfVal + curbW + ROAD_EMBANKMENT_RUN + SUPPORT_COLLISION_PAD + .18
        END IF

        gCarWorldX = closeX + trackPath(blockIndex).nx * supportLimit * sideSign
        gCarWorldZ = closeZ + trackPath(blockIndex).nz * supportLimit * sideSign
    END IF

    IF gCarDriveMode = DRIVE_TUNNEL AND gCarDriveZoneId <> 0 THEN
        FindNearestTrackSpan gCarWorldX, gCarWorldZ, TUNNEL_A_START, TUNNEL_A_END, gCarRoadX, gRoadHalf, roadYVal, gNearestIndex
        roadYVal = gCarDriveYLock
    ELSE
        FindNearestTrack gCarWorldX, gCarWorldZ, gCarRoadX, gRoadHalf, roadYVal, gNearestIndex
    END IF
    GetGroundHeightAtWorld gCarWorldX, gCarWorldZ, groundYVal
    gCarX = gCarRoadX
    IF gCarWorldY < groundYVal + CAR_GROUND_BIAS THEN gCarWorldY = groundYVal + CAR_GROUND_BIAS
END SUB



' Sub ResetCarToRoad: vrati auto na nejblizsi bezpecne misto na vozovce.

SUB ResetCarToRoad
    DIM idxVal AS LONG
    DIM nextIndex AS LONG
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE

    idxVal = gNearestIndex
    IF idxVal < 0 OR idxVal >= trackCount THEN idxVal = 0

    gCarWorldX = trackPath(idxVal).x
    gCarWorldZ = trackPath(idxVal).z
    gCarWorldY = trackPath(idxVal).y
    gCarVertSpeed = 0
    gCarOnRoad = -1
    gCarDriveMode = DRIVE_NORMAL
    gCarDriveZoneId = 0
    gCarDriveYLock = gCarWorldY
    gCarSpeed = 0
    gCarRoadX = 0
    gCarX = 0
    gRoadHalf = trackPath(idxVal).halfWidth
    gNearestIndex = idxVal
    gPrevTrackIndex = gNearestIndex
    gLapReady = 0
    gStuckTimer = 0
    gStuckPrompt = 0

    nextIndex = idxVal + 6
    DO WHILE nextIndex >= trackCount
        nextIndex = nextIndex - trackCount
    LOOP

    dxVal = trackPath(nextIndex).x - trackPath(idxVal).x
    dzVal = trackPath(nextIndex).z - trackPath(idxVal).z
    CalcYawFromDelta dxVal, dzVal, gCarYaw
END SUB



' Sub MoveCarToRoadEdge: posune auto z mantinelu zpet na sjizdny okraj vozovky.

SUB MoveCarToRoadEdge (sideSign AS SINGLE, insetVal AS SINGLE)
    DIM sideVal AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM groundYVal AS SINGLE
    DIM nearIndex AS LONG
    DIM nextIndex AS LONG
    DIM axVal AS SINGLE
    DIM azVal AS SINGLE
    DIM bxVal AS SINGLE
    DIM bzVal AS SINGLE
    DIM segDx AS SINGLE
    DIM segDz AS SINGLE
    DIM segLenSq AS SINGLE
    DIM tVal AS SINGLE
    DIM closeX AS SINGLE
    DIM closeZ AS SINGLE
    DIM edgeSide AS SINGLE

    FindNearestTrack gCarWorldX, gCarWorldZ, sideVal, halfVal, roadYVal, nearIndex

    IF nearIndex < 0 OR nearIndex >= trackCount THEN nearIndex = 0
    nextIndex = nearIndex + 1
    IF nextIndex >= trackCount THEN nextIndex = 0

    axVal = trackPath(nearIndex).x
    azVal = trackPath(nearIndex).z
    bxVal = trackPath(nextIndex).x
    bzVal = trackPath(nextIndex).z

    segDx = bxVal - axVal
    segDz = bzVal - azVal
    segLenSq = segDx * segDx + segDz * segDz

    IF segLenSq > .0001 THEN
        tVal = ((gCarWorldX - axVal) * segDx + (gCarWorldZ - azVal) * segDz) / segLenSq
        IF tVal < 0 THEN tVal = 0
        IF tVal > 1 THEN tVal = 1
    ELSE
        tVal = 0
    END IF

    closeX = axVal + segDx * tVal
    closeZ = azVal + segDz * tVal
    halfVal = trackPath(nearIndex).halfWidth + (trackPath(nextIndex).halfWidth - trackPath(nearIndex).halfWidth) * tVal

    edgeSide = halfVal - insetVal
    IF edgeSide < 0 THEN edgeSide = 0
    edgeSide = edgeSide * sideSign

    gCarWorldX = closeX + trackPath(nearIndex).nx * edgeSide
    gCarWorldZ = closeZ + trackPath(nearIndex).nz * edgeSide

    FindNearestTrack gCarWorldX, gCarWorldZ, gCarRoadX, gRoadHalf, roadYVal, gNearestIndex
    GetGroundHeightAtWorld gCarWorldX, gCarWorldZ, groundYVal
    gCarX = gCarRoadX

    IF gCarWorldY < roadYVal + .30 THEN
        gCarWorldY = roadYVal
        gCarVertSpeed = 0
        gCarOnRoad = -1
    ELSEIF gCarWorldY < groundYVal + CAR_GROUND_BIAS THEN
        gCarWorldY = groundYVal + CAR_GROUND_BIAS
    END IF
END SUB



' Sub ResolveBarrierCollision: resi kolize auta s mantinely a mostnimi mantinely.

SUB ResolveBarrierCollision (oldX AS SINGLE, oldY AS SINGLE, oldZ AS SINGLE, oldSpeed AS SINGLE, oldVertSpeed AS SINGLE)
    DIM objIndex AS LONG
    DIM pointIndex AS LONG
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM alongVal AS SINGLE
    DIM sideDist AS SINGLE
    DIM sideSign AS SINGLE
    DIM barrierSide AS SINGLE
    DIM safeSide AS SINGLE
    DIM lengthHalf AS SINGLE
    DIM centerX AS SINGLE
    DIM centerZ AS SINGLE
    DIM roadYVal AS SINGLE
    DIM groundYVal AS SINGLE
    DIM kindVal AS LONG
    DIM curSide AS SINGLE
    DIM curHalf AS SINGLE
    DIM curRoadY AS SINGLE
    DIM curNear AS LONG

    ' Mantinely a billboardy jsou vedle trati. Platna asfaltova stopa ma vzdy
    ' prednost, jinak dlouhy panel v zatacce dokaze zastavit auto primo na draze.
    FindNearestTrack gCarWorldX, gCarWorldZ, curSide, curHalf, curRoadY, curNear
    IF ABS(curSide) <= curHalf + 1.25 THEN
        IF ABS(gCarWorldY - curRoadY) <= 4.0 THEN EXIT SUB
    END IF

    FOR objIndex = 0 TO MAX_SCENERY - 1
        IF sceneObj(objIndex).active THEN
            kindVal = sceneObj(objIndex).kindVal
            IF kindVal >= OBJ_BARRIER0 AND kindVal <= OBJ_BARRIER5 THEN
                pointIndex = sceneObj(objIndex).pathIndex
                dxVal = gCarWorldX - trackPath(pointIndex).x
                dzVal = gCarWorldZ - trackPath(pointIndex).z
                alongVal = dxVal * trackPath(pointIndex).tx + dzVal * trackPath(pointIndex).tz
                lengthHalf = sceneObj(objIndex).widthVal * .5 + 1.6

                IF ABS(alongVal) <= lengthHalf THEN
                    sideSign = sceneObj(objIndex).sideSign
                    sideDist = dxVal * trackPath(pointIndex).nx + dzVal * trackPath(pointIndex).nz
                    barrierSide = sideSign * (trackPath(pointIndex).halfWidth + sceneObj(objIndex).offsetVal)
                    safeSide = barrierSide - sideSign * BARRIER_COLLISION_PAD

                    ' Koliduj jen s mantinelem na strane, kde auto skutecne je.
                    ' Tim se odstrani blokovani vozovky na koncich dlouhych panelu
                    ' v zatacce.
                    IF sideSign * curSide > curHalf + .35 THEN
                        IF (sideSign > 0 AND sideDist > safeSide) OR (sideSign < 0 AND sideDist < safeSide) THEN
                            ' Do not leave the car parked inside the billboard barrier zone.
                            ' Push it back onto the drivable edge of the nearest road segment,
                            ' otherwise repeated frames can pin it against the guardrail.
                            MoveCarToRoadEdge sideSign, BARRIER_REENTRY_INSET
                            gCarSpeed = oldSpeed * BARRIER_SPEED_LOSS
                            IF ABS(gCarSpeed) < BARRIER_STUCK_CUT THEN gCarSpeed = 0
                            IF gCarVertSpeed < 0 THEN gCarVertSpeed = oldVertSpeed
                            EXIT SUB
                        END IF
                    END IF
                END IF
            END IF
        END IF
    NEXT
END SUB



' Sub UpdateGame: hlavni fyzikalni update auta, ovladani, gravitace a kolize.

SUB UpdateGame (dt AS SINGLE)
    DIM steerDir AS SINGLE
    DIM accelDir AS SINGLE
    DIM brakeHeld AS _BYTE
    DIM speedAbs AS SINGLE
    DIM accelVal AS SINGLE
    DIM frictionVal AS SINGLE
    DIM visualStep AS SINGLE
    DIM turnPower AS SINGLE
    DIM turnRate AS SINGLE
    DIM yawLimit AS SINGLE
    DIM roadYVal AS SINGLE
    DIM groundYVal AS SINGLE
    DIM hAhead AS SINGLE
    DIM hBehind AS SINGLE
    DIM slopeVal AS SINGLE
    DIM targetPitch AS SINGLE
    DIM pitchStep AS SINGLE
    DIM offAmount AS SINGLE
    DIM dragVal AS SINGLE
    DIM barrierLimit AS SINGLE
    DIM barrierOver AS SINGLE
    DIM barrierSign AS SINGLE
    DIM roadCandidate AS _BYTE
    DIM heightDelta AS SINGLE
    DIM roadLiftVal AS SINGLE
    DIM roadKindVal AS LONG
    DIM rejoinAllowed AS _BYTE
    DIM bridgeBarrierActive AS _BYTE
    DIM bridgeHeightDelta AS SINGLE
    DIM hitVal AS LONG
    DIM ratioVal AS DOUBLE
    DIM gearMaxSpeed AS DOUBLE
    DIM aeroDragVal AS SINGLE
    DIM oldWorldX AS SINGLE
    DIM oldWorldY AS SINGLE
    DIM oldWorldZ AS SINGLE
    DIM oldSpeed AS SINGLE
    DIM oldVertSpeed AS SINGLE
    DIM moveXVal AS SINGLE
    DIM moveZVal AS SINGLE
    DIM movedDist AS SINGLE
    DIM moveSpeedVal AS SINGLE

    steerDir = 0
    accelDir = 0
    brakeHeld = 0
    gThrottle = 0

    hitVal = _KEYHIT
    SELECT CASE hitVal
        CASE 32
            IF gCurrentGear < GEAR_LAST THEN gCurrentGear = gCurrentGear + 1
        CASE 122, 90, 121, 89
            IF gCurrentGear > GEAR_REVERSE THEN gCurrentGear = gCurrentGear - 1
        CASE 114, 82
            ResetCarToRoad
    END SELECT

    IF _KEYDOWN(19200) THEN steerDir = steerDir - 1
    IF _KEYDOWN(19712) THEN steerDir = steerDir + 1

    IF _KEYDOWN(18432) THEN
        accelDir = 1
        gThrottle = -1
    END IF
    IF _KEYDOWN(20480) THEN brakeHeld = -1

    IF brakeHeld THEN
        frictionVal = 38.0 * dt
        IF gCarSpeed > frictionVal THEN
            gCarSpeed = gCarSpeed - frictionVal
        ELSEIF gCarSpeed < -frictionVal THEN
            gCarSpeed = gCarSpeed + frictionVal
        ELSE
            gCarSpeed = 0
        END IF
    ELSEIF accelDir <> 0 THEN
        SELECT CASE gCurrentGear
            CASE GEAR_REVERSE
                accelVal = 11.0
                gCarSpeed = gCarSpeed - accelVal * dt
            CASE GEAR_NEUTRAL
                accelVal = 0.0
            CASE 1
                accelVal = 22.0
                gCarSpeed = gCarSpeed + accelVal * dt
            CASE 2
                accelVal = 19.5
                gCarSpeed = gCarSpeed + accelVal * dt
            CASE 3
                accelVal = 18.0
                gCarSpeed = gCarSpeed + accelVal * dt
            CASE 4
                accelVal = 16.8
                gCarSpeed = gCarSpeed + accelVal * dt
            CASE 5
                accelVal = 15.6
                gCarSpeed = gCarSpeed + accelVal * dt
            CASE 6
                accelVal = 14.6
                gCarSpeed = gCarSpeed + accelVal * dt
            CASE 7
                accelVal = 13.7
                gCarSpeed = gCarSpeed + accelVal * dt
            CASE ELSE
                accelVal = 13.0
                gCarSpeed = gCarSpeed + accelVal * dt
        END SELECT
    ELSE
        frictionVal = 4.8 * dt
        IF gCarSpeed > frictionVal THEN
            gCarSpeed = gCarSpeed - frictionVal
        ELSEIF gCarSpeed < -frictionVal THEN
            gCarSpeed = gCarSpeed + frictionVal
        ELSE
            gCarSpeed = 0
        END IF
    END IF

    aeroDragVal = gCarSpeed * ABS(gCarSpeed) * .0009 * dt
    gCarSpeed = gCarSpeed - aeroDragVal

    visualStep = dt * 5.6
    IF visualStep > 1 THEN visualStep = 1
    gSteerVisual = gSteerVisual + (steerDir - gSteerVisual) * visualStep

    speedAbs = ABS(gCarSpeed)
    turnPower = .32 + speedAbs * .011
    IF turnPower > 1.22 THEN turnPower = 1.22
    IF speedAbs < 4.0 THEN turnPower = turnPower * (speedAbs / 4.0)

    turnRate = gSteerVisual * turnPower * dt
    IF gCarSpeed < 0 THEN turnRate = -turnRate

    gCarYaw = gCarYaw + turnRate

    yawLimit = PI_VAL
    DO WHILE gCarYaw > yawLimit
        gCarYaw = gCarYaw - yawLimit * 2.0
    LOOP
    DO WHILE gCarYaw < -yawLimit
        gCarYaw = gCarYaw + yawLimit * 2.0
    LOOP

    IF gCarOnRoad THEN
        IF gCarDriveMode <> DRIVE_NORMAL THEN
            slopeVal = 0
        ELSE
            GetRoadHeightAtWorld gCarWorldX + SIN(gCarYaw) * PITCH_SAMPLE_DIST, gCarWorldZ + COS(gCarYaw) * PITCH_SAMPLE_DIST, hAhead
            GetRoadHeightAtWorld gCarWorldX - SIN(gCarYaw) * PITCH_SAMPLE_DIST, gCarWorldZ - COS(gCarYaw) * PITCH_SAMPLE_DIST, hBehind
            slopeVal = (hAhead - hBehind) / (PITCH_SAMPLE_DIST * 2.0)
            gCarSpeed = gCarSpeed - slopeVal * HILL_SPEED_EFFECT * dt
        END IF
    ELSE
        slopeVal = 0
    END IF

    IF gCurrentGear = GEAR_REVERSE THEN
        ratioVal = GEAR_REVERSE_RATIO
    ELSE
        GetGearRatio gCurrentGear, ratioVal
    END IF

    gEngineLimiter = 0

    IF gCurrentGear > GEAR_NEUTRAL AND ratioVal > 0 THEN
        gearMaxSpeed = (ENGINE_MAX_RPM - ENGINE_IDLE_RPM) / ratioVal
        IF gCarSpeed > gearMaxSpeed THEN
            gCarSpeed = gearMaxSpeed
            gEngineLimiter = -1
        END IF
    ELSEIF gCurrentGear = GEAR_REVERSE THEN
        gearMaxSpeed = (ENGINE_MAX_RPM - ENGINE_IDLE_RPM) / ratioVal
        IF gCarSpeed < -gearMaxSpeed THEN
            gCarSpeed = -gearMaxSpeed
            gEngineLimiter = -1
        END IF
    END IF

    IF gCarSpeed > 145 THEN gCarSpeed = 145
    IF gCarSpeed < -34 THEN gCarSpeed = -34

    oldWorldX = gCarWorldX
    oldWorldY = gCarWorldY
    oldWorldZ = gCarWorldZ
    oldSpeed = gCarSpeed
    oldVertSpeed = gCarVertSpeed

    gCarWorldX = gCarWorldX + SIN(gCarYaw) * gCarSpeed * dt
    gCarWorldZ = gCarWorldZ + COS(gCarYaw) * gCarSpeed * dt

    HardBlockSupport oldWorldX, oldWorldY, oldWorldZ, oldSpeed, oldVertSpeed, roadYVal, groundYVal
    ResolveBarrierCollision oldWorldX, oldWorldY, oldWorldZ, oldSpeed, oldVertSpeed
    ResolveFacilityCollision oldWorldX, oldWorldY, oldWorldZ, oldSpeed, oldVertSpeed
    ResolveTunnelCollision oldWorldX, oldWorldY, oldWorldZ, oldSpeed, oldVertSpeed

    UpdateDriveZone oldWorldX, oldWorldZ
    IF gCarDriveMode <> DRIVE_NORMAL THEN
        roadYVal = gCarDriveYLock
    ELSE
        FindNearestTrack gCarWorldX, gCarWorldZ, gCarRoadX, gRoadHalf, roadYVal, gNearestIndex
        gCarX = gCarRoadX
    END IF
    GetGroundHeightAtWorld gCarWorldX, gCarWorldZ, groundYVal

    IF gCarDriveMode = DRIVE_NORMAL THEN
        IF ABS(gCarRoadX) > gRoadHalf + CAR_OFFROAD_EDGE_PAD THEN
            ' Auto opustilo vozovku. Odpoj ho od asfaltove vrstvy hned,
            ' jinak muze zustat viset ve vysce silnice a na trave jet
            ' napul zaborene nebo ve vzduchu.
            IF gCarOnRoad THEN
                gCarOnRoad = 0
                IF gCarWorldY > groundYVal + CAR_GROUND_BIAS THEN
                    IF gCarVertSpeed > -CAR_OFFROAD_DROP_MIN THEN gCarVertSpeed = -CAR_OFFROAD_DROP_MIN
                END IF
            END IF
        END IF
        KeepCarAboveRoad roadYVal, groundYVal
    END IF

    bridgeBarrierActive = 0
    IF gCarDriveMode = DRIVE_BRIDGE THEN
        bridgeHeightDelta = ABS(gCarWorldY - roadYVal)
        IF bridgeHeightDelta <= BRIDGE_BARRIER_HEIGHT_LOCK THEN bridgeBarrierActive = -1
    END IF

    IF bridgeBarrierActive THEN
        barrierLimit = gRoadHalf + BRIDGE_BARRIER_COLLISION_PAD

        IF ABS(gCarRoadX) > barrierLimit THEN
            IF gCarRoadX < 0 THEN
                barrierSign = -1
            ELSE
                barrierSign = 1
            END IF

            barrierOver = ABS(gCarRoadX) - barrierLimit
            MoveCarToRoadEdge barrierSign, BARRIER_REENTRY_INSET
            gCarSpeed = gCarSpeed * BRIDGE_BARRIER_SPEED_LOSS
            IF ABS(gCarSpeed) < BARRIER_STUCK_CUT THEN gCarSpeed = 0
        END IF
    END IF

    roadCandidate = 0

    IF gCarDriveMode = DRIVE_TUNNEL THEN
        ' In a latched tunnel the whole tunnel profile is a valid flat drive plane.
        ' Do not let a wall bump push the car just outside gRoadHalf and then fall
        ' through/into the asphalt before the wall collision corrects it again.
        IF ABS(gCarRoadX) <= gRoadHalf + TUNNEL_SIDE_PAD THEN roadCandidate = -1
    ELSEIF ABS(gCarRoadX) <= gRoadHalf THEN
        heightDelta = gCarWorldY - roadYVal
        roadLiftVal = roadYVal - groundYVal
        IF roadLiftVal < 0 THEN roadLiftVal = 0

        IF gCarOnRoad OR gCarDriveMode <> DRIVE_NORMAL THEN
            IF ABS(heightDelta) < 3.0 THEN roadCandidate = -1
        ELSE
            ' Off-road zustava pod kontrolou hrace. Zpet na asfalt se smi auto
            ' prilepit jen tehdy, kdyz opravdu prejde do pudorysu bezne pozemni
            ' vozovky. Limit .22 byl prilis tvrdy: bezna vozovka je u teto verze
            ' casto asi 1.15 nad travou, takze navrat na trat vubec neprosel.
            rejoinAllowed = -1
            roadKindVal = ROAD_NORMAL
            IF gNearestIndex >= 0 AND gNearestIndex < trackCount THEN roadKindVal = trackPath(gNearestIndex).bridgeMode
            IF roadKindVal = ROAD_BRIDGE THEN rejoinAllowed = 0
            IF roadLiftVal > CAR_ROAD_REJOIN_STEP_MAX THEN rejoinAllowed = 0

            IF rejoinAllowed THEN
                IF heightDelta >= -CAR_ROAD_REJOIN_STEP_MAX AND heightDelta <= CAR_ROAD_SNAP_UP THEN roadCandidate = -1
            END IF
        END IF
    END IF

    IF roadCandidate THEN
        gCarWorldY = roadYVal
        gCarVertSpeed = 0
        gCarOnRoad = -1
    ELSE
        gCarOnRoad = 0
        gCarVertSpeed = gCarVertSpeed - CAR_GRAVITY * dt
        IF gCarVertSpeed < -CAR_FALL_SPEED_MAX THEN gCarVertSpeed = -CAR_FALL_SPEED_MAX

        gCarWorldY = gCarWorldY + gCarVertSpeed * dt

        IF gCarWorldY < groundYVal + CAR_GROUND_BIAS THEN
            gCarWorldY = groundYVal + CAR_GROUND_BIAS
            gCarVertSpeed = 0
        END IF
    END IF

    IF gCarDriveMode = DRIVE_NORMAL THEN KeepCarAboveRoad roadYVal, groundYVal

    HardBlockSupport oldWorldX, oldWorldY, oldWorldZ, oldSpeed, oldVertSpeed, roadYVal, groundYVal
    ResolveBarrierCollision oldWorldX, oldWorldY, oldWorldZ, oldSpeed, oldVertSpeed
    ResolveFacilityCollision oldWorldX, oldWorldY, oldWorldZ, oldSpeed, oldVertSpeed
    ResolveTunnelCollision oldWorldX, oldWorldY, oldWorldZ, oldSpeed, oldVertSpeed

    IF gCarOnRoad = 0 OR ABS(gCarRoadX) > gRoadHalf THEN
        ' Grass is grass everywhere.  Do not increase drag with distance from the track;
        ' that made the car stop at 0 km/h when it was farther away from the road.
        dragVal = 3.2 * dt

        IF gCarSpeed > dragVal THEN
            gCarSpeed = gCarSpeed - dragVal
        ELSEIF gCarSpeed < -dragVal THEN
            gCarSpeed = gCarSpeed + dragVal
        ELSE
            gCarSpeed = 0
        END IF

        IF gCarSpeed > GRASS_SPEED_MAX THEN gCarSpeed = GRASS_SPEED_MAX
        IF gCarSpeed < -GRASS_SPEED_MAX THEN gCarSpeed = -GRASS_SPEED_MAX
    END IF

    targetPitch = ATN(slopeVal)
    IF gCarOnRoad = 0 THEN targetPitch = 0

    pitchStep = dt * 4.5
    IF pitchStep > 1 THEN pitchStep = 1
    gCarPitch = gCarPitch + (targetPitch - gCarPitch) * pitchStep

    gCarVX = SIN(gCarYaw) * gCarSpeed

    ' Detekce zaseknuti: neposuzuj jen rychlost v promenne gCarSpeed.
    ' Pri kolizi muze rychlost kratce zustat nenulova, i kdyz se auto fyzicky
    ' neposouva. Proto se rozhoduje podle skutecne ujete vzdalenosti v tomto framu.
    moveXVal = gCarWorldX - oldWorldX
    moveZVal = gCarWorldZ - oldWorldZ
    movedDist = SQR(moveXVal * moveXVal + moveZVal * moveZVal)
    IF dt > 0 THEN
        moveSpeedVal = movedDist / dt
    ELSE
        moveSpeedVal = 0
    END IF

    ' Jakmile se vyzva PRESS R jednou zobrazi, nesmi problikavat podle
    ' drobnych koliznich poskoku. Drz ji, dokud se auto opravdu nerozjede,
    ' nebo dokud hrac nestiskne R/r, ktere vola ResetCarToRoad a stav vynuluje.
    IF gStuckPrompt THEN
        IF moveSpeedVal > 2.0 THEN
            gStuckPrompt = 0
            gStuckTimer = 0
        END IF
    ELSE
        IF accelDir <> 0 AND gCurrentGear <> GEAR_NEUTRAL AND moveSpeedVal < 1.2 THEN
            gStuckTimer = gStuckTimer + dt
            IF gStuckTimer > .65 THEN gStuckPrompt = -1
        ELSE
            gStuckTimer = 0
        END IF
    END IF

    UpdateTunnelFX dt
    UpdateLapCounter
END SUB



' Sub UpdateLapCounter: zapocita kolo pri prujezdu startovni branou spravnym smerem.

SUB UpdateLapCounter
    DIM armIndex AS LONG
    DIM wrapHigh AS LONG
    DIM wrapLow AS LONG

    IF trackCount <= 0 THEN EXIT SUB

    armIndex = trackCount \ 3
    wrapHigh = (trackCount * 3) \ 4
    wrapLow = trackCount \ 4

    IF gNearestIndex < 0 OR gNearestIndex >= trackCount THEN EXIT SUB

    IF gLapReady = 0 THEN
        IF gNearestIndex > armIndex AND gNearestIndex < wrapHigh THEN gLapReady = -1
    ELSE
        IF gPrevTrackIndex > wrapHigh AND gNearestIndex < wrapLow AND gCarSpeed > 5.0 AND gCarOnRoad THEN
            gLapCount = gLapCount + 1
            gLapReady = 0
        END IF
    END IF

    gPrevTrackIndex = gNearestIndex
END SUB



' Sub CreateTexSlot: vytvori zdrojovy obrazek a metadata pro jednu texturu.

SUB CreateTexSlot (slotIndex AS LONG, w AS LONG, h AS LONG, hasAlpha AS _BYTE, repeatTex AS _BYTE)
    tex(slotIndex).imgHandle = _NEWIMAGE(w, h, 32)
    tex(slotIndex).w = w
    tex(slotIndex).h = h
    tex(slotIndex).hasAlpha = hasAlpha
    tex(slotIndex).repeatTex = repeatTex
    tex(slotIndex).loaded = 0
    tex(slotIndex).glId = 0
END SUB



' Sub MakeRoadImage: vygeneruje bitmapovou texturu asfaltu.

SUB MakeRoadImage (imgHandle AS LONG)
    DIM oldDest AS LONG
    DIM xVal AS LONG
    DIM yVal AS LONG
    DIM shadeVal AS LONG
    DIM cellVal AS LONG
    DIM streakVal AS LONG
    DIM speckVal AS LONG

    oldDest = _DEST
    _DEST imgHandle

    ' Puvodni asfalt byl per-pixel nahodny sum. Bez mipmap v OpenGL 1.1 se
    ' takova textura pri minifikaci trese/crawluje a pusobi jako neustale
    ' prepisovani silnice. Tohle je stabilnejsi nizkofrekvencni vzor.
    FOR yVal = 0 TO _HEIGHT(imgHandle) - 1
        FOR xVal = 0 TO _WIDTH(imgHandle) - 1
            cellVal = ((xVal \ 8) * 7 + (yVal \ 8) * 11 + ((xVal + yVal) \ 32) * 3) MOD 18
            streakVal = ((xVal * 3 + yVal * 13) AND 15)
            speckVal = ((xVal * 17 + yVal * 31) AND 7)
            shadeVal = 54 + cellVal
            IF streakVal < 2 THEN shadeVal = shadeVal + 5
            IF speckVal = 0 THEN shadeVal = shadeVal + 4
            IF shadeVal > 86 THEN shadeVal = 86
            PSET (xVal, yVal), _RGBA32(shadeVal, shadeVal, shadeVal, 255)
        NEXT
    NEXT

    _DEST oldDest
END SUB



' Sub MakeGrassImage: vygeneruje bitmapovou texturu travy.

SUB MakeGrassImage (imgHandle AS LONG)
    DIM oldDest AS LONG
    DIM xVal AS LONG
    DIM yVal AS LONG
    DIM gVal AS LONG
    DIM rVal AS LONG

    oldDest = _DEST
    _DEST imgHandle

    FOR yVal = 0 TO _HEIGHT(imgHandle) - 1
        FOR xVal = 0 TO _WIDTH(imgHandle) - 1
            gVal = 75 + INT(RND * 95)
            rVal = 14 + INT(RND * 30)
            IF RND < .035 THEN gVal = gVal + 50
            IF gVal > 255 THEN gVal = 255
            PSET (xVal, yVal), _RGBA32(rVal, gVal, 28, 255)
        NEXT
    NEXT

    _DEST oldDest
END SUB



' Sub MakeRockImage: vygeneruje opakovatelnou kamenitou texturu elipsoidu.

SUB MakeRockImage (imgHandle AS LONG)
    DIM oldDest AS LONG
    DIM xVal AS LONG
    DIM yVal AS LONG
    DIM shadeVal AS LONG
    DIM veinVal AS LONG
    DIM grainVal AS LONG
    DIM crackVal AS LONG

    oldDest = _DEST
    _DEST imgHandle

    FOR yVal = 0 TO _HEIGHT(imgHandle) - 1
        FOR xVal = 0 TO _WIDTH(imgHandle) - 1
            veinVal = ((xVal \ 11) * 9 + (yVal \ 7) * 13 + ((xVal + yVal) \ 29) * 5) MOD 44
            grainVal = ((xVal * 17 + yVal * 31) AND 15)
            crackVal = ((xVal * 5 - yVal * 3 + (xVal \ 19) * 23) AND 63)
            shadeVal = 82 + veinVal
            IF grainVal < 3 THEN shadeVal = shadeVal + 18
            IF crackVal < 3 THEN shadeVal = shadeVal - 34
            IF shadeVal < 42 THEN shadeVal = 42
            IF shadeVal > 154 THEN shadeVal = 154
            PSET (xVal, yVal), _RGBA32(shadeVal, shadeVal - 6, shadeVal - 13, 255)
        NEXT
    NEXT

    _DEST oldDest
END SUB



' Sub MakeCurbImage: vygeneruje bitmapovou texturu obrubniku.

SUB MakeCurbImage (imgHandle AS LONG)
    DIM oldDest AS LONG
    DIM xVal AS LONG
    DIM yVal AS LONG
    DIM stripeIndex AS LONG

    oldDest = _DEST
    _DEST imgHandle

    FOR yVal = 0 TO _HEIGHT(imgHandle) - 1
        FOR xVal = 0 TO _WIDTH(imgHandle) - 1
            stripeIndex = ((xVal + yVal) \ 28) MOD 2
            IF stripeIndex = 0 THEN
                PSET (xVal, yVal), _RGBA32(220, 22, 22, 255)
            ELSE
                PSET (xVal, yVal), _RGBA32(238, 238, 225, 255)
            END IF
        NEXT
    NEXT

    _DEST oldDest
END SUB



' Sub MakeTreeImage: vygeneruje bitmapovou texturu stromu s alfou.

SUB MakeTreeImage (imgHandle AS LONG)
    DIM oldDest AS LONG
    DIM xVal AS LONG
    DIM yVal AS LONG
    DIM dxVal AS SINGLE
    DIM dyVal AS SINGLE
    DIM e1 AS SINGLE
    DIM e2 AS SINGLE
    DIM e3 AS SINGLE

    oldDest = _DEST
    _DEST imgHandle

    LINE (0, 0)-(_WIDTH(imgHandle) - 1, _HEIGHT(imgHandle) - 1), _RGBA32(0, 0, 0, 0), BF

    FOR yVal = 0 TO _HEIGHT(imgHandle) - 1
        FOR xVal = 0 TO _WIDTH(imgHandle) - 1
            IF xVal >= 57 AND xVal <= 70 AND yVal >= 62 AND yVal <= 126 THEN
                PSET (xVal, yVal), _RGBA32(96, 58, 28, 255)
            END IF

            dxVal = (xVal - 64) / 42
            dyVal = (yVal - 46) / 38
            e1 = dxVal * dxVal + dyVal * dyVal

            dxVal = (xVal - 44) / 31
            dyVal = (yVal - 61) / 30
            e2 = dxVal * dxVal + dyVal * dyVal

            dxVal = (xVal - 84) / 31
            dyVal = (yVal - 61) / 30
            e3 = dxVal * dxVal + dyVal * dyVal

            IF e1 <= 1 OR e2 <= 1 OR e3 <= 1 THEN
                PSET (xVal, yVal), _RGBA32(22 + INT(RND * 28), 105 + INT(RND * 70), 30 + INT(RND * 24), 255)
            END IF
        NEXT
    NEXT

    _DEST oldDest
END SUB



' Sub MakeCockpitImage: vygeneruje bitmapu kokpitu / palubni casti.

SUB MakeCockpitImage (imgHandle AS LONG)
    DIM oldDest AS LONG

    oldDest = _DEST
    _DEST imgHandle

    LINE (0, 0)-(_WIDTH(imgHandle) - 1, _HEIGHT(imgHandle) - 1), _RGBA32(0, 0, 0, 0), BF

    LINE (0, 342)-(511, 511), _RGBA32(10, 12, 16, 215), BF
    LINE (42, 374)-(470, 430), _RGBA32(24, 27, 33, 230), BF
    LINE (195, 365)-(317, 430), _RGBA32(5, 7, 10, 235), BF
    LINE (130, 438)-(382, 511), _RGBA32(7, 8, 11, 225), BF
    LINE (166, 450)-(346, 511), _RGBA32(13, 15, 20, 235), BF
    LINE (220, 382)-(292, 402), _RGBA32(45, 48, 54, 255), BF
    LINE (238, 386)-(274, 398), _RGBA32(120, 25, 22, 255), BF

    _DEST oldDest
END SUB



' Sub MakeWheelImage: vygeneruje bitmapu kola / volantu.

SUB MakeWheelImage (imgHandle AS LONG)
    DIM oldDest AS LONG
    DIM xVal AS LONG
    DIM yVal AS LONG
    DIM dxVal AS SINGLE
    DIM dyVal AS SINGLE
    DIM distVal AS SINGLE

    oldDest = _DEST
    _DEST imgHandle

    LINE (0, 0)-(_WIDTH(imgHandle) - 1, _HEIGHT(imgHandle) - 1), _RGBA32(0, 0, 0, 0), BF

    FOR yVal = 0 TO 255
        FOR xVal = 0 TO 255
            dxVal = xVal - 128
            dyVal = yVal - 128
            distVal = SQR(dxVal * dxVal + dyVal * dyVal)

            IF distVal >= 88 AND distVal <= 108 THEN PSET (xVal, yVal), _RGBA32(4, 4, 5, 245)
            IF distVal >= 59 AND distVal <= 68 AND yVal > 118 THEN PSET (xVal, yVal), _RGBA32(35, 37, 42, 235)
        NEXT
    NEXT

    LINE (121, 127)-(135, 214), _RGBA32(18, 19, 23, 245), BF
    LINE (58, 126)-(198, 139), _RGBA32(18, 19, 23, 245), BF
    LINE (118, 122)-(138, 142), _RGBA32(42, 44, 50, 250), BF
    LINE (123, 127)-(133, 137), _RGBA32(135, 135, 130, 255), BF

    _DEST oldDest
END SUB



' Sub MakeBannerImage: vygeneruje reklamni texturu billboardu s textem a grafikou.

SUB MakeBannerImage (imgHandle AS LONG, textVal AS STRING, bgR AS LONG, bgG AS LONG, bgB AS LONG)
    DIM oldDest AS LONG
    DIM oldFont AS LONG
    DIM textX AS LONG
    DIM textY AS LONG
    DIM decoIndex AS LONG
    DIM decoX AS LONG
    DIM decoY AS LONG
    DIM decoW AS LONG
    DIM decoH AS LONG

    oldDest = _DEST
    oldFont = _FONT
    _DEST imgHandle
    LINE (0, 0)-(_WIDTH(imgHandle) - 1, _HEIGHT(imgHandle) - 1), _RGBA32(bgR, bgG, bgB, 255), BF
    LINE (0, 0)-(_WIDTH(imgHandle) - 1, _HEIGHT(imgHandle) - 1), _RGBA32(255, 255, 255, 255), B
    LINE (0, 10)-(_WIDTH(imgHandle) - 1, 19), _RGBA32(255, 255, 255, 90), BF
    LINE (0, _HEIGHT(imgHandle) - 20)-(_WIDTH(imgHandle) - 1, _HEIGHT(imgHandle) - 11), _RGBA32(0, 0, 0, 70), BF

    ' Random visual junk on billboard backgrounds: fake logos, speed streaks,
    ' abstract sponsor blocks.  Text stays readable on top.
    FOR decoIndex = 0 TO 8
        decoX = 18 + INT(RND * (_WIDTH(imgHandle) - 120))
        decoY = 18 + INT(RND * (_HEIGHT(imgHandle) - 58))
        decoW = 26 + INT(RND * 92)
        decoH = 8 + INT(RND * 28)
        LINE (decoX, decoY)-(decoX + decoW, decoY + decoH), _RGBA32(255 - bgR \ 2, 255 - bgG \ 2, 255 - bgB \ 2, 55 + INT(RND * 70)), BF
        LINE (decoX, decoY)-(decoX + decoW, decoY + decoH), _RGBA32(255, 255, 255, 80), B
    NEXT

    IF gFontBanner > 0 THEN _FONT gFontBanner
    _PRINTMODE _KEEPBACKGROUND
    textX = (_WIDTH(imgHandle) - _PRINTWIDTH(textVal)) \ 2
    IF textX < 8 THEN textX = 8
    textY = (_HEIGHT(imgHandle) - 28) \ 2
    COLOR _RGBA32(0, 0, 0, 255)
    _PRINTSTRING (textX + 2, textY + 2), textVal
    COLOR _RGBA32(255, 255, 255, 255)
    _PRINTSTRING (textX, textY), textVal

    IF oldFont > 0 THEN _FONT oldFont
    _DEST oldDest
END SUB



' Sub MakeSignImage: vygeneruje texturu dopravni / brzdne cedule.

SUB MakeSignImage (imgHandle AS LONG, textVal AS STRING, arrowDir AS LONG, warnVal AS _BYTE)
    DIM oldDest AS LONG
    DIM oldFont AS LONG
    DIM textX AS LONG
    DIM textY AS LONG
    DIM cxVal AS LONG
    DIM cyVal AS LONG

    oldDest = _DEST
    oldFont = _FONT
    _DEST imgHandle

    IF warnVal THEN
        LINE (0, 0)-(_WIDTH(imgHandle) - 1, _HEIGHT(imgHandle) - 1), _RGBA32(245, 214, 28, 255), BF
    ELSE
        LINE (0, 0)-(_WIDTH(imgHandle) - 1, _HEIGHT(imgHandle) - 1), _RGBA32(245, 245, 238, 255), BF
    END IF
    LINE (0, 0)-(_WIDTH(imgHandle) - 1, _HEIGHT(imgHandle) - 1), _RGBA32(18, 18, 18, 255), B
    LINE (4, 4)-(_WIDTH(imgHandle) - 5, _HEIGHT(imgHandle) - 5), _RGBA32(18, 18, 18, 255), B

    IF gFontSign > 0 THEN _FONT gFontSign
    _PRINTMODE _KEEPBACKGROUND
    textX = (_WIDTH(imgHandle) - _PRINTWIDTH(textVal)) \ 2
    IF textX < 4 THEN textX = 4
    IF warnVal THEN
        textY = 42
    ELSE
        textY = 20
    END IF
    COLOR _RGBA32(80, 80, 80, 255)
    _PRINTSTRING (textX + 2, textY + 2), textVal
    COLOR _RGBA32(0, 0, 0, 255)
    _PRINTSTRING (textX, textY), textVal

    IF arrowDir <> 0 THEN
        cxVal = _WIDTH(imgHandle) \ 2
        cyVal = 118
        LINE (cxVal - 58 * arrowDir, cyVal)-(cxVal + 58 * arrowDir, cyVal), _RGBA32(0, 0, 0, 255)
        LINE (cxVal + 58 * arrowDir, cyVal)-(cxVal + 20 * arrowDir, cyVal - 28), _RGBA32(0, 0, 0, 255)
        LINE (cxVal + 58 * arrowDir, cyVal)-(cxVal + 20 * arrowDir, cyVal + 28), _RGBA32(0, 0, 0, 255)
        LINE (cxVal - 58 * arrowDir, cyVal + 1)-(cxVal + 58 * arrowDir, cyVal + 1), _RGBA32(0, 0, 0, 255)
        LINE (cxVal - 58 * arrowDir, cyVal - 1)-(cxVal + 58 * arrowDir, cyVal - 1), _RGBA32(0, 0, 0, 255)
    END IF

    IF oldFont > 0 THEN _FONT oldFont
    _DEST oldDest
END SUB



' Sub MakeHouseImage: vygeneruje texturu fasady domu s okny, dvermi a balkony.

SUB MakeHouseImage (imgHandle AS LONG, styleVal AS LONG)
    DIM oldDest AS LONG
    DIM rowVal AS LONG
    DIM colVal AS LONG
    DIM xVal AS LONG
    DIM yVal AS LONG
    DIM winW AS LONG
    DIM winH AS LONG
    DIM gapX AS LONG
    DIM gapY AS LONG
    DIM baseR AS LONG
    DIM baseG AS LONG
    DIM baseB AS LONG
    DIM winR AS LONG
    DIM winG AS LONG
    DIM winB AS LONG
    DIM decoR AS LONG
    DIM decoG AS LONG
    DIM decoB AS LONG
    DIM bandY AS LONG

    oldDest = _DEST
    _DEST imgHandle

    SELECT CASE styleVal
        CASE 0
            baseR = 118: baseG = 132: baseB = 152
            winR = 52: winG = 92: winB = 148
            decoR = 84: decoG = 90: decoB = 100
        CASE 1
            baseR = 190: baseG = 176: baseB = 164
            winR = 58: winG = 96: winB = 142
            decoR = 132: decoG = 88: decoB = 78
        CASE 2
            baseR = 172: baseG = 184: baseB = 204
            winR = 70: winG = 110: winB = 164
            decoR = 146: decoG = 132: decoB = 82
        CASE ELSE
            baseR = 168: baseG = 154: baseB = 132
            winR = 72: winG = 106: winB = 152
            decoR = 124: decoG = 68: decoB = 60
    END SELECT

    LINE (0, 0)-(_WIDTH(imgHandle) - 1, _HEIGHT(imgHandle) - 1), _RGBA32(baseR, baseG, baseB, 255), BF
    FOR bandY = 0 TO _HEIGHT(imgHandle) - 1 STEP 32
        LINE (0, bandY)-(_WIDTH(imgHandle) - 1, bandY + 14), _RGBA32(baseR + 8, baseG + 8, baseB + 8, 255), BF
    NEXT
    LINE (0, 0)-(_WIDTH(imgHandle) - 1, 18), _RGBA32(235, 235, 235, 255), BF
    LINE (0, _HEIGHT(imgHandle) - 26)-(_WIDTH(imgHandle) - 1, _HEIGHT(imgHandle) - 1), _RGBA32(110, 110, 112, 255), BF

    gapX = 74
    gapY = 64
    winW = 34
    winH = 42

    FOR rowVal = 0 TO 5
        FOR colVal = 0 TO 4
            xVal = 50 + colVal * gapX
            yVal = 42 + rowVal * gapY
            LINE (xVal, yVal)-(xVal + winW, yVal + winH), _RGBA32(winR, winG, winB, 255), BF
            LINE (xVal, yVal)-(xVal + winW, yVal + winH), _RGBA32(28, 28, 28, 255), B
            LINE (xVal + winW \ 2, yVal)-(xVal + winW \ 2, yVal + winH), _RGBA32(210, 210, 220, 170)
            LINE (xVal, yVal + winH \ 2)-(xVal + winW, yVal + winH \ 2), _RGBA32(210, 210, 220, 170)
            IF styleVal = 1 THEN
                LINE (xVal - 8, yVal + winH + 2)-(xVal + winW + 8, yVal + winH + 10), _RGBA32(decoR, decoG, decoB, 255), BF
                LINE (xVal - 8, yVal + winH + 1)-(xVal + winW + 8, yVal + winH + 1), _RGBA32(56, 56, 56, 255)
            ELSEIF styleVal = 2 THEN
                LINE (xVal - 3, yVal - 4)-(xVal + winW + 3, yVal), _RGBA32(decoR, decoG, decoB, 255), BF
            END IF
        NEXT
    NEXT

    IF styleVal = 0 OR styleVal = 2 THEN
        FOR colVal = 0 TO 4
            xVal = 48 + colVal * gapX
            LINE (xVal, 24)-(xVal + 40, 28), _RGBA32(decoR, decoG, decoB, 255), BF
        NEXT
    END IF

    LINE (_WIDTH(imgHandle) \ 2 - 28, _HEIGHT(imgHandle) - 112)-(_WIDTH(imgHandle) \ 2 + 28, _HEIGHT(imgHandle) - 28), _RGBA32(72, 46, 26, 255), BF
    LINE (_WIDTH(imgHandle) \ 2 - 28, _HEIGHT(imgHandle) - 112)-(_WIDTH(imgHandle) \ 2 + 28, _HEIGHT(imgHandle) - 28), _RGBA32(30, 24, 18, 255), B
    IF styleVal = 3 THEN
        LINE (_WIDTH(imgHandle) \ 2 - 48, _HEIGHT(imgHandle) - 130)-(_WIDTH(imgHandle) \ 2 + 48, _HEIGHT(imgHandle) - 118), _RGBA32(decoR, decoG, decoB, 255), BF
        LINE (_WIDTH(imgHandle) \ 2 - 48, _HEIGHT(imgHandle) - 118)-(_WIDTH(imgHandle) \ 2 + 48, _HEIGHT(imgHandle) - 116), _RGBA32(40, 40, 40, 255), BF
    END IF

    _DEST oldDest
END SUB



' Sub EnsureTextures: nahraje vsechny zatim nenahrane bitmapy do OpenGL textur.

SUB EnsureTextures
    DIM slotIndex AS LONG

    IF gUploaded THEN EXIT SUB

    FOR slotIndex = 0 TO TEX_COUNT - 1
        UploadTexture slotIndex
    NEXT

    gUploaded = -1
END SUB



' Sub UploadTexture: prenese jeden QB64 obrazek do OpenGL textury.

SUB UploadTexture (slotIndex AS LONG)
    DIM texId AS _UNSIGNED LONG
    DIM memBlock AS _MEM
    DIM sourceImg AS LONG
    DIM internalFmt AS LONG

    sourceImg = tex(slotIndex).imgHandle
    IF sourceImg = 0 THEN EXIT SUB

    _GLGENTEXTURES 1, _OFFSET(texId)
    _GLBINDTEXTURE _GL_TEXTURE_2D, texId

    _GLPIXELSTOREI _GL_UNPACK_ALIGNMENT, 1

    IF tex(slotIndex).repeatTex THEN
        _GLTEXPARAMETERI _GL_TEXTURE_2D, _GL_TEXTURE_WRAP_S, _GL_REPEAT
        _GLTEXPARAMETERI _GL_TEXTURE_2D, _GL_TEXTURE_WRAP_T, _GL_REPEAT
    ELSE
        _GLTEXPARAMETERI _GL_TEXTURE_2D, _GL_TEXTURE_WRAP_S, _GL_CLAMP
        _GLTEXPARAMETERI _GL_TEXTURE_2D, _GL_TEXTURE_WRAP_T, _GL_CLAMP
    END IF

    _GLTEXPARAMETERI _GL_TEXTURE_2D, _GL_TEXTURE_MAG_FILTER, _GL_LINEAR
    _GLTEXPARAMETERI _GL_TEXTURE_2D, _GL_TEXTURE_MIN_FILTER, _GL_LINEAR

    memBlock = _MEMIMAGE(sourceImg)

    internalFmt = _GL_RGBA
    _GLTEXIMAGE2D _GL_TEXTURE_2D, 0, internalFmt, _WIDTH(sourceImg), _HEIGHT(sourceImg), 0, _GL_BGRA_EXT, _GL_UNSIGNED_BYTE, memBlock.OFFSET

    _MEMFREE memBlock

    tex(slotIndex).glId = texId
    tex(slotIndex).loaded = -1
END SUB



' Sub InitRenderData: inicializuje staticka a dynamicka vnorena pole render-cache.

SUB InitRenderData
    DIM meshIndex AS LONG
    DIM statIndex AS LONG

    gDrawCache.ready = 0
    FOR statIndex = 0 TO STATIC_LIST_COUNT - 1
        gDrawCache.listId(statIndex) = 0
    NEXT
    FOR statIndex = 0 TO 7
        gDrawCache.statVal(statIndex) = 0
    NEXT

    FOR meshIndex = 0 TO ROAD_MESH_COUNT - 1
        gDynMesh(meshIndex).vertCount = 0
        gDynMesh(meshIndex).vertCap = 0
        gDynMesh(meshIndex).texOn = 0
        DynMeshReserve meshIndex, 16, 0
    NEXT
END SUB



' Sub EnsureRenderCache: vytvori display-list sablony statickych tvaru.

SUB EnsureRenderCache
    IF gDrawCache.ready THEN EXIT SUB

    gDrawCache.listId(STATIC_LIST_BLOCK_SIDES) = GLREF_LIST_BLOCK_SIDES
    gDrawCache.listId(STATIC_LIST_BLOCK_TOP) = GLREF_LIST_BLOCK_TOP
    gDrawCache.listId(STATIC_LIST_VSPRITE) = GLREF_LIST_VSPRITE
    gDrawCache.listId(STATIC_LIST_HQUAD) = GLREF_LIST_HQUAD

    _GLNEWLIST gDrawCache.listId(STATIC_LIST_BLOCK_SIDES), _GL_COMPILE
    _GLBEGIN _GL_QUADS
    _GLVERTEX3F -.5, 0, -.5
    _GLVERTEX3F .5, 0, -.5
    _GLVERTEX3F .5, 1, -.5
    _GLVERTEX3F -.5, 1, -.5
    _GLVERTEX3F .5, 0, -.5
    _GLVERTEX3F .5, 0, .5
    _GLVERTEX3F .5, 1, .5
    _GLVERTEX3F .5, 1, -.5
    _GLVERTEX3F .5, 0, .5
    _GLVERTEX3F -.5, 0, .5
    _GLVERTEX3F -.5, 1, .5
    _GLVERTEX3F .5, 1, .5
    _GLVERTEX3F -.5, 0, .5
    _GLVERTEX3F -.5, 0, -.5
    _GLVERTEX3F -.5, 1, -.5
    _GLVERTEX3F -.5, 1, .5
    _GLEND
    _GLENDLIST

    _GLNEWLIST gDrawCache.listId(STATIC_LIST_BLOCK_TOP), _GL_COMPILE
    _GLBEGIN _GL_QUADS
    _GLVERTEX3F -.5, 1, -.5
    _GLVERTEX3F .5, 1, -.5
    _GLVERTEX3F .5, 1, .5
    _GLVERTEX3F -.5, 1, .5
    _GLEND
    _GLENDLIST

    _GLNEWLIST gDrawCache.listId(STATIC_LIST_VSPRITE), _GL_COMPILE
    _GLBEGIN _GL_QUADS
    _GLTEXCOORD2F 0, 1
    _GLVERTEX3F -.5, 0, 0
    _GLTEXCOORD2F 1, 1
    _GLVERTEX3F .5, 0, 0
    _GLTEXCOORD2F 1, 0
    _GLVERTEX3F .5, 1, 0
    _GLTEXCOORD2F 0, 0
    _GLVERTEX3F -.5, 1, 0
    _GLEND
    _GLENDLIST

    _GLNEWLIST gDrawCache.listId(STATIC_LIST_HQUAD), _GL_COMPILE
    _GLBEGIN _GL_QUADS
    _GLTEXCOORD2F 0, 0
    _GLVERTEX3F -.5, 0, -.5
    _GLTEXCOORD2F 1, 0
    _GLVERTEX3F .5, 0, -.5
    _GLTEXCOORD2F 1, 1
    _GLVERTEX3F .5, 0, .5
    _GLTEXCOORD2F 0, 1
    _GLVERTEX3F -.5, 0, .5
    _GLEND
    _GLENDLIST

    gDrawCache.ready = -1
END SUB



' Sub ClearDynMesh: vynuluje aktualni pocet vrcholu dynamickeho meshe.

SUB ClearDynMesh (meshIndex AS LONG)
    IF meshIndex < 0 OR meshIndex >= ROAD_MESH_COUNT THEN EXIT SUB
    gDynMesh(meshIndex).vertCount = 0
END SUB



' Sub DynMeshReserve: zvetsi dynamicka vnorena pole meshe.

SUB DynMeshReserve (meshIndex AS LONG, newCap AS LONG, useTex AS _BYTE)
    IF meshIndex < 0 OR meshIndex >= ROAD_MESH_COUNT THEN EXIT SUB
    IF newCap < 4 THEN newCap = 4
    IF newCap <= gDynMesh(meshIndex).vertCap THEN
        gDynMesh(meshIndex).texOn = useTex
        EXIT SUB
    END IF

    REDIM _RETAIN gDynMesh(meshIndex).v(0 To newCap * 3 - 1) AS SINGLE
    REDIM _RETAIN gDynMesh(meshIndex).t(0 To newCap * 2 - 1) AS SINGLE
    gDynMesh(meshIndex).vertCap = newCap
    gDynMesh(meshIndex).texOn = useTex
END SUB



' Sub DynMeshAddVert: prida jeden vrchol do dynamickeho meshe.

SUB DynMeshAddVert (meshIndex AS LONG, xVal AS SINGLE, yVal AS SINGLE, zVal AS SINGLE, uVal AS SINGLE, vVal AS SINGLE)
    DIM vertSlot AS LONG
    DIM arrIndex AS LONG
    DIM texIndex AS LONG
    DIM growCap AS LONG

    IF meshIndex < 0 OR meshIndex >= ROAD_MESH_COUNT THEN EXIT SUB

    IF gDynMesh(meshIndex).vertCount >= gDynMesh(meshIndex).vertCap THEN
        growCap = gDynMesh(meshIndex).vertCap * 2
        IF growCap < 64 THEN growCap = 64
        DynMeshReserve meshIndex, growCap, gDynMesh(meshIndex).texOn
    END IF

    vertSlot = gDynMesh(meshIndex).vertCount
    arrIndex = vertSlot * 3
    texIndex = vertSlot * 2

    gDynMesh(meshIndex).v(arrIndex) = xVal
    gDynMesh(meshIndex).v(arrIndex + 1) = yVal
    gDynMesh(meshIndex).v(arrIndex + 2) = zVal
    gDynMesh(meshIndex).t(texIndex) = uVal
    gDynMesh(meshIndex).t(texIndex + 1) = vVal

    gDynMesh(meshIndex).vertCount = vertSlot + 1
END SUB



' Sub DynMeshAddQuad: prida quad jako 4 vrcholy pro GL_QUADS.

SUB DynMeshAddQuad (meshIndex AS LONG, x0 AS SINGLE, y0 AS SINGLE, z0 AS SINGLE, x1 AS SINGLE, y1 AS SINGLE, z1 AS SINGLE, x2 AS SINGLE, y2 AS SINGLE, z2 AS SINGLE, x3 AS SINGLE, y3 AS SINGLE, z3 AS SINGLE, u0 AS SINGLE, tv0 AS SINGLE, u1 AS SINGLE, tv1 AS SINGLE, u2 AS SINGLE, tv2 AS SINGLE, u3 AS SINGLE, tv3 AS SINGLE)
    DynMeshAddVert meshIndex, x0, y0, z0, u0, tv0
    DynMeshAddVert meshIndex, x1, y1, z1, u1, tv1
    DynMeshAddVert meshIndex, x2, y2, z2, u2, tv2
    DynMeshAddVert meshIndex, x3, y3, z3, u3, tv3
END SUB



' Sub DrawDynMeshArrays: vykresli dynamicky mesh pres OpenGL 1.1 vertex arrays.

SUB DrawDynMeshArrays (meshIndex AS LONG, textured AS _BYTE, texSlot AS LONG)
    IF meshIndex < 0 OR meshIndex >= ROAD_MESH_COUNT THEN EXIT SUB
    IF gDynMesh(meshIndex).vertCount <= 0 THEN EXIT SUB

    IF textured THEN
        IF texSlot < 0 OR texSlot > TEX_COUNT - 1 THEN EXIT SUB
        _GLENABLE _GL_TEXTURE_2D
        _GLBINDTEXTURE _GL_TEXTURE_2D, tex(texSlot).glId
        _GLENABLECLIENTSTATE _GL_TEXTURE_COORD_ARRAY
        _GLTEXCOORDPOINTER 2, _GL_FLOAT, 0, _OFFSET(gDynMesh(meshIndex).t())
    ELSE
        _GLDISABLE _GL_TEXTURE_2D
        _GLDISABLECLIENTSTATE _GL_TEXTURE_COORD_ARRAY
    END IF

    _GLENABLECLIENTSTATE _GL_VERTEX_ARRAY
    _GLVERTEXPOINTER 3, _GL_FLOAT, 0, _OFFSET(gDynMesh(meshIndex).v())
    _GLDRAWARRAYS _GL_QUADS, 0, gDynMesh(meshIndex).vertCount
    _GLDISABLECLIENTSTATE _GL_VERTEX_ARRAY

    IF textured THEN
        _GLDISABLECLIENTSTATE _GL_TEXTURE_COORD_ARRAY
        _GLDISABLE _GL_TEXTURE_2D
    END IF
END SUB



' Sub _GL: hlavni OpenGL render smycka volana QB64PE.

SUB _GL
    IF NOT gReady THEN EXIT SUB

    gGlFrame = gGlFrame + 1
    ResetGLFrameState
    EnsureTextures
    EnsureRenderCache

    IF gSceneReady = 0 THEN
        IF gTunnelRock.active THEN
            IF gTunnelRock.listReady = 0 THEN
                gLoadMessage = "Building rock tunnel..."
                _TITLE gLoadMessage
                GenerateRockEllipsoid
            END IF
        END IF
        BuildNextSceneChunkList
        ResetGLFrameState
        DrawLoadingGL
        EXIT SUB
    END IF

    ResetGLFrameState
    _GLVIEWPORT 0, 0, SCR_W, SCR_H
    _GLCLEARCOLOR .50, .68, .92, 1
    _GLCLEAR _GL_COLOR_BUFFER_BIT OR _GL_DEPTH_BUFFER_BIT

    DrawSkyLife
    DrawGroundBase

    _GLVIEWPORT 0, 0, SCR_W, SCR_H
    _GLENABLE _GL_DEPTH_TEST
    _GLDEPTHFUNC _GL_LEQUAL
    _GLDISABLE _GL_CULL_FACE
    _GLDISABLE _GL_LIGHTING

    _GLMATRIXMODE _GL_PROJECTION
    _GLLOADIDENTITY
    gluPerspective 58, SCR_W / SCR_H, .28, 900

    SetDriveCamera

    DrawWorld
    DrawTunnelScreenFade
    DrawCockpit
    DrawRearMirrors
    DrawMiniMap
    DrawStuckPrompt
END SUB




' Sub DrawTunnelHeadlight: falesny svetelny kuzel pred formuli uvnitr tunelu.
' Nezapina skutecne OpenGL svetlo; kresli pruh na vozovce a slaby odlesk sten.

SUB DrawTunnelHeadlight
    DIM relIndex AS LONG
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM midX AS SINGLE
    DIM midZ AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM nextLocalX AS SINGLE
    DIM nextForwardVal AS SINGLE
    DIM t0 AS SINGLE
    DIM t1 AS SINGLE
    DIM alphaVal AS SINGLE
    DIM coreAlpha AS SINGLE
    DIM wallAlpha AS SINGLE
    DIM half0Val AS SINGLE
    DIM half1Val AS SINGLE
    DIM core0Val AS SINGLE
    DIM core1Val AS SINGLE
    DIM wall0Val AS SINGLE
    DIM wall1Val AS SINGLE
    DIM sideSlot AS LONG
    DIM sideSign AS SINGLE
    DIM p0X AS SINGLE
    DIM p0Z AS SINGLE
    DIM p1X AS SINGLE
    DIM p1Z AS SINGLE
    DIM p2X AS SINGLE
    DIM p2Z AS SINGLE
    DIM p3X AS SINGLE
    DIM p3Z AS SINGLE
    DIM view0X AS SINGLE
    DIM view0Z AS SINGLE
    DIM view1X AS SINGLE
    DIM view1Z AS SINGLE
    DIM view2X AS SINGLE
    DIM view2Z AS SINGLE
    DIM view3X AS SINGLE
    DIM view3Z AS SINGLE
    DIM y0a AS SINGLE
    DIM y1a AS SINGLE
    DIM y0b AS SINGLE
    DIM y1b AS SINGLE

    IF TUNNEL_HEADLIGHT_ON = 0 THEN EXIT SUB
    IF TUNNEL_TEST_ON = 0 THEN EXIT SUB
    IF gTunnelFX <= .01 THEN EXIT SUB
    IF trackCount < 2 THEN EXIT SUB

    _GLDISABLE _GL_TEXTURE_2D
    _GLDISABLECLIENTSTATE _GL_VERTEX_ARRAY
    _GLDISABLECLIENTSTATE _GL_TEXTURE_COORD_ARRAY
    _GLDISABLE _GL_CULL_FACE
    _GLENABLE _GL_BLEND
    _GLBLENDFUNC _GL_SRC_ALPHA, _GL_ONE_MINUS_SRC_ALPHA
    _GLDEPTHMASK _GL_FALSE

    FOR relIndex = 1 TO ROAD_SEG_FRONT
        pointIndex = gNearestIndex + relIndex
        DO WHILE pointIndex < 0
            pointIndex = pointIndex + trackCount
        LOOP
        DO WHILE pointIndex >= trackCount
            pointIndex = pointIndex - trackCount
        LOOP

        IF pointIndex >= TUNNEL_A_START AND pointIndex < TUNNEL_A_END THEN
            nextIndex = pointIndex + 1
            IF nextIndex >= trackCount THEN nextIndex = 0
            IF nextIndex >= TUNNEL_A_END THEN nextIndex = TUNNEL_A_END - 1
            IF nextIndex < 0 THEN nextIndex = 0

            midX = trackPath(pointIndex).x
            midZ = trackPath(pointIndex).z
            WorldToLocal midX, midZ, localX, forwardVal
            WorldToLocal trackPath(nextIndex).x, trackPath(nextIndex).z, nextLocalX, nextForwardVal

            IF forwardVal >= TUNNEL_HEADLIGHT_NEAR AND forwardVal <= TUNNEL_HEADLIGHT_LEN THEN
                t0 = (forwardVal - TUNNEL_HEADLIGHT_NEAR) / (TUNNEL_HEADLIGHT_LEN - TUNNEL_HEADLIGHT_NEAR)
                t1 = (nextForwardVal - TUNNEL_HEADLIGHT_NEAR) / (TUNNEL_HEADLIGHT_LEN - TUNNEL_HEADLIGHT_NEAR)
                IF t0 < 0.0 THEN t0 = 0.0
                IF t0 > 1.0 THEN t0 = 1.0
                IF t1 < 0.0 THEN t1 = 0.0
                IF t1 > 1.0 THEN t1 = 1.0

                alphaVal = (1.0 - t0) * TUNNEL_HEADLIGHT_ALPHA * gTunnelFX
                IF alphaVal > TUNNEL_HEADLIGHT_ALPHA THEN alphaVal = TUNNEL_HEADLIGHT_ALPHA
                IF alphaVal < .015 THEN alphaVal = .015
                coreAlpha = alphaVal * .58
                wallAlpha = (1.0 - t0) * TUNNEL_HEADLIGHT_WALL_A * gTunnelFX

                half0Val = TUNNEL_HEADLIGHT_CORE + (TUNNEL_HEADLIGHT_FAR_W - TUNNEL_HEADLIGHT_CORE) * t0
                half1Val = TUNNEL_HEADLIGHT_CORE + (TUNNEL_HEADLIGHT_FAR_W - TUNNEL_HEADLIGHT_CORE) * t1
                IF half0Val > trackPath(pointIndex).halfWidth * .92 THEN half0Val = trackPath(pointIndex).halfWidth * .92
                IF half1Val > trackPath(nextIndex).halfWidth * .92 THEN half1Val = trackPath(nextIndex).halfWidth * .92
                IF half0Val < .40 THEN half0Val = .40
                IF half1Val < .40 THEN half1Val = .40

                p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * half0Val
                p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * half0Val
                p1X = trackPath(nextIndex).x + trackPath(nextIndex).nx * half1Val
                p1Z = trackPath(nextIndex).z + trackPath(nextIndex).nz * half1Val
                p2X = trackPath(nextIndex).x - trackPath(nextIndex).nx * half1Val
                p2Z = trackPath(nextIndex).z - trackPath(nextIndex).nz * half1Val
                p3X = trackPath(pointIndex).x - trackPath(pointIndex).nx * half0Val
                p3Z = trackPath(pointIndex).z - trackPath(pointIndex).nz * half0Val
                WorldToView p0X, p0Z, view0X, view0Z
                WorldToView p1X, p1Z, view1X, view1Z
                WorldToView p2X, p2Z, view2X, view2Z
                WorldToView p3X, p3Z, view3X, view3Z
                y0a = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + .105
                y1a = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + .105

                _GLCOLOR4F .98, .92, .56, alphaVal
                _GLBEGIN _GL_QUADS
                _GLVERTEX3F view0X, y0a, view0Z
                _GLVERTEX3F view1X, y1a, view1Z
                _GLVERTEX3F view2X, y1a, view2Z
                _GLVERTEX3F view3X, y0a, view3Z
                _GLEND

                core0Val = TUNNEL_HEADLIGHT_CORE * (1.0 - t0 * .22)
                core1Val = TUNNEL_HEADLIGHT_CORE * (1.0 - t1 * .22)
                IF core0Val < .70 THEN core0Val = .70
                IF core1Val < .70 THEN core1Val = .70

                p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * core0Val
                p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * core0Val
                p1X = trackPath(nextIndex).x + trackPath(nextIndex).nx * core1Val
                p1Z = trackPath(nextIndex).z + trackPath(nextIndex).nz * core1Val
                p2X = trackPath(nextIndex).x - trackPath(nextIndex).nx * core1Val
                p2Z = trackPath(nextIndex).z - trackPath(nextIndex).nz * core1Val
                p3X = trackPath(pointIndex).x - trackPath(pointIndex).nx * core0Val
                p3Z = trackPath(pointIndex).z - trackPath(pointIndex).nz * core0Val
                WorldToView p0X, p0Z, view0X, view0Z
                WorldToView p1X, p1Z, view1X, view1Z
                WorldToView p2X, p2Z, view2X, view2Z
                WorldToView p3X, p3Z, view3X, view3Z

                _GLCOLOR4F 1.0, .96, .66, coreAlpha
                _GLBEGIN _GL_QUADS
                _GLVERTEX3F view0X, y0a + .018, view0Z
                _GLVERTEX3F view1X, y1a + .018, view1Z
                _GLVERTEX3F view2X, y1a + .018, view2Z
                _GLVERTEX3F view3X, y0a + .018, view3Z
                _GLEND

                IF wallAlpha > .012 THEN
                    FOR sideSlot = 0 TO 1
                        IF sideSlot = 0 THEN
                            sideSign = -1.0
                        ELSE
                            sideSign = 1.0
                        END IF
                        wall0Val = trackPath(pointIndex).halfWidth + TUNNEL_SIDE_PAD - .11
                        wall1Val = trackPath(nextIndex).halfWidth + TUNNEL_SIDE_PAD - .11
                        p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * wall0Val * sideSign
                        p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * wall0Val * sideSign
                        p1X = trackPath(nextIndex).x + trackPath(nextIndex).nx * wall1Val * sideSign
                        p1Z = trackPath(nextIndex).z + trackPath(nextIndex).nz * wall1Val * sideSign
                        WorldToView p0X, p0Z, view0X, view0Z
                        WorldToView p1X, p1Z, view1X, view1Z
                        y0a = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + .58
                        y1a = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + .58
                        y0b = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + 2.70
                        y1b = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + 2.70

                        _GLCOLOR4F .98, .90, .55, wallAlpha
                        _GLBEGIN _GL_QUADS
                        _GLVERTEX3F view0X, y0a, view0Z
                        _GLVERTEX3F view1X, y1a, view1Z
                        _GLVERTEX3F view1X, y1b, view1Z
                        _GLVERTEX3F view0X, y0b, view0Z
                        _GLEND
                    NEXT
                END IF
            END IF
        END IF
    NEXT

    _GLDEPTHMASK _GL_TRUE
    _GLDISABLE _GL_BLEND
    _GLCOLOR4F 1, 1, 1, 1
END SUB



' Sub DrawTunnelScreenFade: jemne ztmavi 3D vyhled pri vjezdu do tunelu.
' Kresli se po svete a pred kokpitem/HUD, aby se neztmavily ovladaci prvky.

SUB DrawTunnelScreenFade
    DIM alphaVal AS SINGLE

    IF TUNNEL_DARK_ON = 0 THEN EXIT SUB
    IF gTunnelFX <= .01 THEN EXIT SUB

    alphaVal = gTunnelFX * TUNNEL_DARK_ALPHA
    IF alphaVal > .75 THEN alphaVal = .75

    _GLMATRIXMODE _GL_PROJECTION
    _GLLOADIDENTITY
    _GLORTHO 0, SCR_W, SCR_H, 0, -1, 1

    _GLMATRIXMODE _GL_MODELVIEW
    _GLLOADIDENTITY

    _GLDISABLE _GL_DEPTH_TEST
    _GLDISABLE _GL_TEXTURE_2D
    _GLENABLE _GL_BLEND
    _GLBLENDFUNC _GL_SRC_ALPHA, _GL_ONE_MINUS_SRC_ALPHA

    _GLCOLOR4F .015, .018, .022, alphaVal
    _GLBEGIN _GL_QUADS
    _GLVERTEX2F 0, 0
    _GLVERTEX2F SCR_W, 0
    _GLVERTEX2F SCR_W, SCR_H
    _GLVERTEX2F 0, SCR_H
    _GLEND

    _GLDISABLE _GL_BLEND
    _GLENABLE _GL_DEPTH_TEST
END SUB




' Sub DrawSkyLife: kresli 2D oblohu, mraky a ptaky v pozadi.

SUB DrawSkyLife
    DIM cloudIndex AS LONG
    DIM birdIndex AS LONG
    DIM cxVal AS SINGLE
    DIM cyVal AS SINGLE
    DIM sizeVal AS SINGLE
    DIM phaseVal AS SINGLE
    DIM bxVal AS SINGLE
    DIM byValue AS SINGLE
    DIM wingVal AS SINGLE
    DIM wrapVal AS SINGLE

    _GLMATRIXMODE _GL_PROJECTION
    _GLLOADIDENTITY
    _GLORTHO 0, SCR_W, SCR_H, 0, -1, 1

    _GLMATRIXMODE _GL_MODELVIEW
    _GLLOADIDENTITY

    _GLDISABLE _GL_DEPTH_TEST
    _GLDISABLE _GL_TEXTURE_2D
    _GLENABLE _GL_BLEND
    _GLBLENDFUNC _GL_SRC_ALPHA, _GL_ONE_MINUS_SRC_ALPHA

    FOR cloudIndex = 0 TO 4
        phaseVal = gTotalTime * (.85 + cloudIndex * .18) + cloudIndex * 137.0
        wrapVal = cloudIndex * 230 + phaseVal
        wrapVal = wrapVal - INT(wrapVal / (SCR_W + 260)) * (SCR_W + 260)
        cxVal = wrapVal - 130
        cyVal = 44 + (cloudIndex MOD 3) * 24 + SIN(gTotalTime * .13 + cloudIndex) * 5.0
        sizeVal = 22 + (cloudIndex MOD 4) * 5

        _GLCOLOR4F 1, 1, 1, .16
        DrawFilledCircle2D cxVal, cyVal, sizeVal
        DrawFilledCircle2D cxVal + sizeVal * .55, cyVal + 4, sizeVal * .75
        DrawFilledCircle2D cxVal - sizeVal * .55, cyVal + 7, sizeVal * .62
        DrawFilledCircle2D cxVal + sizeVal * 1.05, cyVal + 9, sizeVal * .50
    NEXT

    _GLCOLOR4F .05, .06, .07, .75
    FOR birdIndex = 0 TO 13
        wrapVal = birdIndex * 81 + gTotalTime * (38.0 + birdIndex * .6)
        wrapVal = wrapVal - INT(wrapVal / (SCR_W + 120)) * (SCR_W + 120)
        bxVal = wrapVal - 60
        byValue = 95 + (birdIndex MOD 5) * 28 + SIN(gTotalTime * 1.7 + birdIndex) * 10.0
        wingVal = 5.0 + SIN(gTotalTime * 9.0 + birdIndex) * 3.0

        _GLBEGIN _GL_LINE_STRIP
        _GLVERTEX2F bxVal - 8, byValue + wingVal
        _GLVERTEX2F bxVal, byValue
        _GLVERTEX2F bxVal + 8, byValue + wingVal
        _GLEND
    NEXT

    _GLDISABLE _GL_BLEND
    _GLENABLE _GL_DEPTH_TEST
END SUB



' Sub DrawGroundBase: kresli 2D zaklad vzdalenych travnatych pasu.

SUB DrawGroundBase
    DIM yHorizon AS SINGLE
    DIM yTextureStart AS SINGLE
    DIM yFarBand AS SINGLE

    yHorizon = SCR_H * GROUND_HORIZON_Y
    yTextureStart = SCR_H * GROUND_TEXTURE_START_Y
    yFarBand = SCR_H * GROUND_FAR_BAND_Y

    _GLMATRIXMODE _GL_PROJECTION
    _GLLOADIDENTITY
    _GLORTHO 0, SCR_W, SCR_H, 0, -1, 1

    _GLMATRIXMODE _GL_MODELVIEW
    _GLLOADIDENTITY

    _GLDISABLE _GL_DEPTH_TEST

    ' Distant grass band. This is drawn before the 3D road, so the road remains authoritative.
    _GLDISABLE _GL_TEXTURE_2D
    _GLBEGIN _GL_QUADS
    _GLCOLOR3F .10, .45, .08
    _GLVERTEX2F 0, yHorizon
    _GLVERTEX2F SCR_W, yHorizon
    _GLCOLOR3F .05, .30, .055
    _GLVERTEX2F SCR_W, yFarBand
    _GLVERTEX2F 0, yFarBand
    _GLEND

    ' Near textured grass. Starts above the old 50% line so the road does not appear to float in sky.
    _GLENABLE _GL_TEXTURE_2D
    _GLBINDTEXTURE _GL_TEXTURE_2D, tex(TEX_GRASS).glId
    _GLCOLOR3F 1, 1, 1

    _GLBEGIN _GL_QUADS
    _GLTEXCOORD2F 0, 0
    _GLVERTEX2F 0, yTextureStart
    _GLTEXCOORD2F 10, 0
    _GLVERTEX2F SCR_W, yTextureStart
    _GLTEXCOORD2F 10, 5
    _GLVERTEX2F SCR_W, SCR_H
    _GLTEXCOORD2F 0, 5
    _GLVERTEX2F 0, SCR_H
    _GLEND

    _GLDISABLE _GL_TEXTURE_2D
    _GLENABLE _GL_DEPTH_TEST
END SUB



' Sub DrawWorld: centralni poradi kresleni cele 3D sceny.

SUB DrawWorld
    ' Poradi pro skalni tunel je zamerne pevne:
    ' 1) staticka skala, 2) betonovy tunel, 3) asfalt/trasa.
    DrawTunnelTerrain
    DrawTunnelShell
    DrawRoadAndCurbs
    DrawRunoffZones
    DrawTunnelHeadlight

    SetWorldCamera
    DrawWorldSceneChunks

    SetDriveCamera
    DrawStaticSceneObjects
    DrawDynamicSceneObjects
END SUB



' Sub DrawStaticSceneObjects: staticka/vetsinou staticka scenerie kolem trate.

SUB DrawStaticSceneObjects
    DrawRoadSupports
    DrawBridgeParts
    DrawRailBridge
    DrawStartGate
    DrawPitArea
    DrawLakes

    IF PERF_DRAW_LEGACY_CITY THEN DrawCitySkyline
    IF PERF_DRAW_LEGACY_PARKING THEN DrawParkingLot
    IF PERF_DRAW_LEGACY_STANDS THEN DrawTrackGrandstands
    IF PERF_DRAW_LEGACY_TREES THEN DrawTrees
    IF PERF_DRAW_LEGACY_SCENERY THEN DrawSceneryObjects
END SUB



' Sub DrawDynamicSceneObjects: objekty s casovou animaci nebo zmenou stavu.

SUB DrawDynamicSceneObjects
    DrawTrackLife
    DrawMarshals
END SUB



' Sub DrawRailBridge: kresli zeleznicni most, koleje, pilire a obcasny vlak.

SUB DrawRailBridge
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM deckY AS SINGLE
    DIM baseY AS SINGLE
    DIM pX AS SINGLE
    DIM pZ AS SINGLE
    DIM gY AS SINGLE
    DIM offsVal AS SINGLE
    DIM tieIndex AS LONG
    DIM tieX AS SINGLE
    DIM tieZ AS SINGLE
    DIM phaseVal AS SINGLE
    DIM trainPos AS SINGLE
    DIM carPos AS SINGLE
    DIM carIndex AS LONG
    DIM carLen AS SINGLE
    DIM bodyH AS SINGLE
    DIM bodyY AS SINGLE
    DIM carR AS SINGLE
    DIM carG AS SINGLE
    DIM carB AS SINGLE
    DIM cityX AS SINGLE
    DIM cityZ AS SINGLE
    DIM pierSide AS LONG
    DIM pierRow AS LONG
    DIM pierOffset AS SINGLE
    DIM roadClear AS SINGLE

    IF railOn = 0 THEN EXIT SUB

    WorldToLocal railX, railZ, localX, forwardVal
    IF forwardVal < -120.0 OR forwardVal > 1600.0 OR ABS(localX) > 1000.0 THEN EXIT SUB

    roadYVal = trackPath(railIdx).y
    deckY = roadYVal + 15.0
    baseY = deckY - 1.1

    cityX = railX - railDX * (railLen * .5 + 24.0)
    cityZ = railZ - railDZ * (railLen * .5 + 24.0)
    DrawBlock3D cityX, trackPath(railIdx).groundY, cityZ, railDX, railDZ, 36.0, 10.0, 1.0, .30, .30, .32
    cityX = railX + railDX * (railLen * .5 + 24.0)
    cityZ = railZ + railDZ * (railLen * .5 + 24.0)
    DrawBlock3D cityX, trackPath(railIdx).groundY, cityZ, railDX, railDZ, 36.0, 10.0, 1.0, .30, .30, .32

    DrawBlock3D railX, baseY, railZ, railDX, railDZ, railLen, 8.0, 1.0, .44, .46, .52
    DrawBlock3D railX + railNX * 2.1, deckY, railZ + railNZ * 2.1, railDX, railDZ, railLen, .20, .20, .62, .62, .64
    DrawBlock3D railX - railNX * 2.1, deckY, railZ - railNZ * 2.1, railDX, railDZ, railLen, .20, .20, .62, .62, .64
    DrawBlock3D railX + railNX * 3.5, deckY - .8, railZ + railNZ * 3.5, railDX, railDZ, railLen, .30, 1.5, .66, .20, .20 ', .22
    DrawBlock3D railX - railNX * 3.5, deckY - .8, railZ - railNZ * 3.5, railDX, railDZ, railLen, .30, 1.5, .66, .20, .20 ', .22

    ' Piers are side-only. Never place a support on the drivable formula road.
    roadClear = trackPath(railIdx).halfWidth + 13.0
    FOR pierSide = -1 TO 1 STEP 2
        FOR pierRow = 0 TO 1
            pierOffset = pierSide * (roadClear + pierRow * 38.0)
            pX = railX + railDX * pierOffset
            pZ = railZ + railDZ * pierOffset
            GetGroundHeightAtWorld pX, pZ, gY
            DrawBlock3D pX, gY, pZ, railNX, railNZ, 3.0, 3.0, baseY - gY + .2, .58, .58, .60
        NEXT
    NEXT

    FOR tieIndex = -14 TO 14
        tieX = railX + railDX * (tieIndex * 7.2)
        tieZ = railZ + railDZ * (tieIndex * 7.2)
        DrawBlock3D tieX, deckY + .02, tieZ, railNX, railNZ, 4.8, .30, .20, .34, .20, .12
    NEXT

    phaseVal = gTotalTime - INT(gTotalTime / 34.0) * 34.0
    IF phaseVal < 15.0 THEN
        trainPos = -railLen * .5 - 24.0 + phaseVal * 11.5
        FOR carIndex = 0 TO 5
            carPos = trainPos - carIndex * 14.5
            IF carPos > -railLen * .5 - 34.0 AND carPos < railLen * .5 + 34.0 THEN
                IF carIndex = 0 THEN
                    carLen = 11.0
                    bodyH = 3.2
                    carR = .80: carG = .16: carB = .14
                ELSEIF carIndex = 1 THEN
                    carLen = 12.0
                    bodyH = 2.8
                    carR = .92: carG = .92: carB = .94
                ELSEIF (carIndex AND 1) = 0 THEN
                    carLen = 11.8
                    bodyH = 2.7
                    carR = .24: carG = .48: carB = .86
                ELSE
                    carLen = 11.8
                    bodyH = 2.7
                    carR = .82: carG = .68: carB = .18
                END IF
                bodyY = deckY + .24
                pX = railX + railDX * carPos
                pZ = railZ + railDZ * carPos
                DrawBlock3D pX, bodyY, pZ, railDX, railDZ, carLen, 3.2, bodyH, carR, carG, carB
                DrawBlock3D pX, bodyY + bodyH, pZ, railDX, railDZ, carLen * .56, 2.6, .42, .18, .18, .18
            END IF
        NEXT
    END IF
END SUB



' Sub DrawRoadAndCurbs: kresli asfalt, pruhovane obrubniky a stredovou caru.

SUB DrawRoadAndCurbs
    BuildRoadMeshes

    _GLCOLOR3F 1, 1, 1
    DrawDynMeshArrays ROAD_MESH_ASPHALT, -1, TEX_ROAD

    _GLCOLOR3F .58, .58, .60
    DrawDynMeshArrays ROAD_MESH_SLOPE, 0, 0

    _GLCOLOR4F .90, .05, .04, .95
    DrawDynMeshArrays ROAD_MESH_CURB_RED, 0, 0

    _GLCOLOR4F .92, .92, .86, .95
    DrawDynMeshArrays ROAD_MESH_CURB_WHITE, 0, 0

    _GLCOLOR4F .94, .90, .60, .82
    DrawDynMeshArrays ROAD_MESH_CENTER, 0, 0
END SUB




' Sub DrawRunoffZones: kresli vyrazne unikove zony na vnejsi strane zatacek.

SUB DrawRunoffZones
    DIM relIndex AS LONG
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM midX AS SINGLE
    DIM midZ AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM side0 AS SINGLE
    DIM side1 AS SINGLE
    DIM inner0 AS SINGLE
    DIM inner1 AS SINGLE
    DIM outer0 AS SINGLE
    DIM outer1 AS SINGLE
    DIM w0 AS SINGLE
    DIM w1 AS SINGLE
    DIM x0 AS SINGLE
    DIM z0 AS SINGLE
    DIM x1 AS SINGLE
    DIM z1 AS SINGLE
    DIM x2 AS SINGLE
    DIM z2 AS SINGLE
    DIM x3 AS SINGLE
    DIM z3 AS SINGLE
    DIM vx0 AS SINGLE
    DIM vz0 AS SINGLE
    DIM vx1 AS SINGLE
    DIM vz1 AS SINGLE
    DIM vx2 AS SINGLE
    DIM vz2 AS SINGLE
    DIM vx3 AS SINGLE
    DIM vz3 AS SINGLE
    DIM y0 AS SINGLE
    DIM y1 AS SINGLE
    DIM stripeVal AS LONG

    IF trackCount < 2 THEN EXIT SUB

    _GLDISABLE _GL_TEXTURE_2D
    _GLDISABLE _GL_BLEND

    FOR relIndex = -ROAD_SEG_BACK TO ROAD_SEG_FRONT
        pointIndex = gNearestIndex + relIndex
        DO WHILE pointIndex < 0
            pointIndex = pointIndex + trackCount
        LOOP
        DO WHILE pointIndex >= trackCount
            pointIndex = pointIndex - trackCount
        LOOP

        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        w0 = trackPath(pointIndex).runoffWidth
        w1 = trackPath(nextIndex).runoffWidth

        IF w0 > .4 OR w1 > .4 THEN
            midX = (trackPath(pointIndex).x + trackPath(nextIndex).x) * .5
            midZ = (trackPath(pointIndex).z + trackPath(nextIndex).z) * .5
            WorldToLocal midX, midZ, localX, forwardVal

            IF forwardVal > -18.0 AND forwardVal < ROAD_DRAW_FORWARD AND ABS(localX) < ROAD_DRAW_SIDE_LIMIT THEN
                side0 = trackPath(pointIndex).turnDir
                side1 = trackPath(nextIndex).turnDir
                IF side0 = 0 THEN side0 = 1
                IF side1 = 0 THEN side1 = side0

                inner0 = trackPath(pointIndex).halfWidth + ROAD_RUNOFF_INNER_PAD
                inner1 = trackPath(nextIndex).halfWidth + ROAD_RUNOFF_INNER_PAD
                outer0 = inner0 + w0
                outer1 = inner1 + w1

                x0 = trackPath(pointIndex).x + trackPath(pointIndex).nx * inner0 * side0
                z0 = trackPath(pointIndex).z + trackPath(pointIndex).nz * inner0 * side0
                x1 = trackPath(nextIndex).x + trackPath(nextIndex).nx * inner1 * side1
                z1 = trackPath(nextIndex).z + trackPath(nextIndex).nz * inner1 * side1
                x2 = trackPath(nextIndex).x + trackPath(nextIndex).nx * outer1 * side1
                z2 = trackPath(nextIndex).z + trackPath(nextIndex).nz * outer1 * side1
                x3 = trackPath(pointIndex).x + trackPath(pointIndex).nx * outer0 * side0
                z3 = trackPath(pointIndex).z + trackPath(pointIndex).nz * outer0 * side0

                WorldToView x0, z0, vx0, vz0
                WorldToView x1, z1, vx1, vz1
                WorldToView x2, z2, vx2, vz2
                WorldToView x3, z3, vx3, vz3

                y0 = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + .026
                y1 = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + .026

                stripeVal = pointIndex MOD 6
                IF stripeVal < 3 THEN
                    _GLCOLOR3F .62, .57, .45
                ELSE
                    _GLCOLOR3F .53, .50, .40
                END IF

                _GLBEGIN _GL_QUADS
                _GLVERTEX3F vx0, y0, vz0
                _GLVERTEX3F vx1, y1, vz1
                _GLVERTEX3F vx2, y1, vz2
                _GLVERTEX3F vx3, y0, vz3
                _GLEND
            END IF
        END IF
    NEXT

    _GLCOLOR4F 1, 1, 1, 1
END SUB



' Sub BuildRoadMeshes: naplni dynamicka pole silnice pro glDrawArrays.

SUB BuildRoadMeshes
    DIM relIndex AS LONG
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM midX AS SINGLE
    DIM midZ AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE

    DIM lx0 AS SINGLE
    DIM lz0 AS SINGLE
    DIM rx0 AS SINGLE
    DIM rz0 AS SINGLE
    DIM lx1 AS SINGLE
    DIM lz1 AS SINGLE
    DIM rx1 AS SINGLE
    DIM rz1 AS SINGLE

    DIM vx0 AS SINGLE
    DIM vz0 AS SINGLE
    DIM vx1 AS SINGLE
    DIM vz1 AS SINGLE
    DIM vx2 AS SINGLE
    DIM vz2 AS SINGLE
    DIM vx3 AS SINGLE
    DIM vz3 AS SINGLE

    DIM py0 AS SINGLE
    DIM py1 AS SINGLE
    DIM tex0 AS SINGLE
    DIM tex1 AS SINGLE
    DIM curbW AS SINGLE
    DIM stripeStep AS LONG
    DIM dashStep AS LONG
    DIM lineW0 AS SINGLE
    DIM lineW1 AS SINGLE
    DIM cx0 AS SINGLE
    DIM cz0 AS SINGLE
    DIM cx1 AS SINGLE
    DIM cz1 AS SINGLE
    DIM cnx0 AS SINGLE
    DIM cnz0 AS SINGLE
    DIM cnx1 AS SINGLE
    DIM cnz1 AS SINGLE
    DIM curbMeshA AS LONG
    DIM curbMeshB AS LONG
    DIM segDxVal AS SINGLE
    DIM segDzVal AS SINGLE
    DIM segDistVal AS SINGLE
    DIM embank0Val AS SINGLE
    DIM embank1Val AS SINGLE
    DIM top0Y AS SINGLE
    DIM top1Y AS SINGLE
    DIM bot0Y AS SINGLE
    DIM bot1Y AS SINGLE

    DynMeshReserve ROAD_MESH_ASPHALT, ROAD_MESH_START_CAP, -1
    DynMeshReserve ROAD_MESH_CURB_RED, ROAD_MESH_START_CAP, 0
    DynMeshReserve ROAD_MESH_CURB_WHITE, ROAD_MESH_START_CAP, 0
    DynMeshReserve ROAD_MESH_CENTER, ROAD_MESH_START_CAP \ 3, 0
    DynMeshReserve ROAD_MESH_SLOPE, ROAD_MESH_START_CAP, 0

    ClearDynMesh ROAD_MESH_ASPHALT
    ClearDynMesh ROAD_MESH_CURB_RED
    ClearDynMesh ROAD_MESH_CURB_WHITE
    ClearDynMesh ROAD_MESH_CENTER
    ClearDynMesh ROAD_MESH_SLOPE

    curbW = .56

    FOR relIndex = -ROAD_SEG_BACK TO ROAD_SEG_FRONT
        pointIndex = gNearestIndex + relIndex
        DO WHILE pointIndex < 0
            pointIndex = pointIndex + trackCount
        LOOP
        DO WHILE pointIndex >= trackCount
            pointIndex = pointIndex - trackCount
        LOOP

        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        midX = (trackPath(pointIndex).x + trackPath(nextIndex).x) * .5
        midZ = (trackPath(pointIndex).z + trackPath(nextIndex).z) * .5
        WorldToLocal midX, midZ, localX, forwardVal

        IF forwardVal > -18.0 AND forwardVal < ROAD_DRAW_FORWARD AND ABS(localX) < ROAD_DRAW_SIDE_LIMIT THEN
            lx0 = trackPath(pointIndex).x + trackPath(pointIndex).nx * trackPath(pointIndex).halfWidth
            lz0 = trackPath(pointIndex).z + trackPath(pointIndex).nz * trackPath(pointIndex).halfWidth
            rx0 = trackPath(pointIndex).x - trackPath(pointIndex).nx * trackPath(pointIndex).halfWidth
            rz0 = trackPath(pointIndex).z - trackPath(pointIndex).nz * trackPath(pointIndex).halfWidth

            lx1 = trackPath(nextIndex).x + trackPath(nextIndex).nx * trackPath(nextIndex).halfWidth
            lz1 = trackPath(nextIndex).z + trackPath(nextIndex).nz * trackPath(nextIndex).halfWidth
            rx1 = trackPath(nextIndex).x - trackPath(nextIndex).nx * trackPath(nextIndex).halfWidth
            rz1 = trackPath(nextIndex).z - trackPath(nextIndex).nz * trackPath(nextIndex).halfWidth

            WorldToView lx0, lz0, vx0, vz0
            WorldToView rx0, rz0, vx1, vz1
            WorldToView rx1, rz1, vx2, vz2
            WorldToView lx1, lz1, vx3, vz3

            py0 = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS
            py1 = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS
            tex0 = trackPath(pointIndex).distVal * ROAD_TEX_REPEAT_SCALE
            tex1 = trackPath(nextIndex).distVal * ROAD_TEX_REPEAT_SCALE

            ' Kdyz se smycka trate preklopi z posledniho bodu na bod 0, distVal skoci
            ' z celkove delky zpet na nulu. Pro texturu asfaltu by to byl jeden quad s
            ' obrovskym UV skokem, ktery pri pohybu vypada jako nahodne prepsany snimek.
            IF tex1 < tex0 THEN
                segDxVal = trackPath(nextIndex).x - trackPath(pointIndex).x
                segDzVal = trackPath(nextIndex).z - trackPath(pointIndex).z
                segDistVal = SQR(segDxVal * segDxVal + segDzVal * segDzVal)
                tex1 = tex0 + segDistVal * ROAD_TEX_REPEAT_SCALE
            END IF

            ' Near-camera asfalt se nesmi vynechavat: jinak pred formul? vznikne pruh travy.
            ' Pripadne blikani je nutne resit stabilni texturou nebo korektnim near-plane
            ' clippingem, ne zahazovanim celeho road quadu.
            DynMeshAddQuad ROAD_MESH_ASPHALT, vx0, py0, vz0, vx1, py0, vz1, vx2, py1, vz2, vx3, py1, vz3, 0, tex0, 1, tex0, 1, tex1, 0, tex1

            py0 = trackPath(pointIndex).y - gCarWorldY + CURB_Y_BIAS
            py1 = trackPath(nextIndex).y - gCarWorldY + CURB_Y_BIAS
            stripeStep = pointIndex AND 1

            IF (stripeStep AND 1) = 0 THEN
                curbMeshA = ROAD_MESH_CURB_RED
                curbMeshB = ROAD_MESH_CURB_WHITE
            ELSE
                curbMeshA = ROAD_MESH_CURB_WHITE
                curbMeshB = ROAD_MESH_CURB_RED
            END IF

            lx0 = trackPath(pointIndex).x + trackPath(pointIndex).nx * (trackPath(pointIndex).halfWidth + curbW)
            lz0 = trackPath(pointIndex).z + trackPath(pointIndex).nz * (trackPath(pointIndex).halfWidth + curbW)
            rx0 = trackPath(pointIndex).x + trackPath(pointIndex).nx * trackPath(pointIndex).halfWidth
            rz0 = trackPath(pointIndex).z + trackPath(pointIndex).nz * trackPath(pointIndex).halfWidth
            rx1 = trackPath(nextIndex).x + trackPath(nextIndex).nx * trackPath(nextIndex).halfWidth
            rz1 = trackPath(nextIndex).z + trackPath(nextIndex).nz * trackPath(nextIndex).halfWidth
            lx1 = trackPath(nextIndex).x + trackPath(nextIndex).nx * (trackPath(nextIndex).halfWidth + curbW)
            lz1 = trackPath(nextIndex).z + trackPath(nextIndex).nz * (trackPath(nextIndex).halfWidth + curbW)

            WorldToView lx0, lz0, vx0, vz0
            WorldToView rx0, rz0, vx1, vz1
            WorldToView rx1, rz1, vx2, vz2
            WorldToView lx1, lz1, vx3, vz3
            DynMeshAddQuad curbMeshA, vx0, py0, vz0, vx1, py0, vz1, vx2, py1, vz2, vx3, py1, vz3, 0, 0, 0, 0, 0, 0, 0, 0

            lx0 = trackPath(pointIndex).x - trackPath(pointIndex).nx * trackPath(pointIndex).halfWidth
            lz0 = trackPath(pointIndex).z - trackPath(pointIndex).nz * trackPath(pointIndex).halfWidth
            rx0 = trackPath(pointIndex).x - trackPath(pointIndex).nx * (trackPath(pointIndex).halfWidth + curbW)
            rz0 = trackPath(pointIndex).z - trackPath(pointIndex).nz * (trackPath(pointIndex).halfWidth + curbW)
            rx1 = trackPath(nextIndex).x - trackPath(nextIndex).nx * (trackPath(nextIndex).halfWidth + curbW)
            rz1 = trackPath(nextIndex).z - trackPath(nextIndex).nz * (trackPath(nextIndex).halfWidth + curbW)
            lx1 = trackPath(nextIndex).x - trackPath(nextIndex).nx * trackPath(nextIndex).halfWidth
            lz1 = trackPath(nextIndex).z - trackPath(nextIndex).nz * trackPath(nextIndex).halfWidth

            WorldToView lx0, lz0, vx0, vz0
            WorldToView rx0, rz0, vx1, vz1
            WorldToView rx1, rz1, vx2, vz2
            WorldToView lx1, lz1, vx3, vz3
            DynMeshAddQuad curbMeshB, vx0, py0, vz0, vx1, py0, vz1, vx2, py1, vz2, vx3, py1, vz3, 0, 0, 0, 0, 0, 0, 0, 0

            embank0Val = trackPath(pointIndex).y - trackPath(pointIndex).groundY
            embank1Val = trackPath(nextIndex).y - trackPath(nextIndex).groundY
            IF trackPath(pointIndex).bridgeMode <> ROAD_BRIDGE AND trackPath(nextIndex).bridgeMode <> ROAD_BRIDGE THEN
                IF embank0Val > ROAD_EMBANKMENT_MIN OR embank1Val > ROAD_EMBANKMENT_MIN THEN
                    top0Y = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS - .02
                    top1Y = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS - .02
                    bot0Y = trackPath(pointIndex).groundY - gCarWorldY + .02
                    bot1Y = trackPath(nextIndex).groundY - gCarWorldY + .02

                    lx0 = trackPath(pointIndex).x + trackPath(pointIndex).nx * (trackPath(pointIndex).halfWidth + curbW + ROAD_EMBANKMENT_RUN)
                    lz0 = trackPath(pointIndex).z + trackPath(pointIndex).nz * (trackPath(pointIndex).halfWidth + curbW + ROAD_EMBANKMENT_RUN)
                    rx0 = trackPath(pointIndex).x + trackPath(pointIndex).nx * (trackPath(pointIndex).halfWidth + curbW)
                    rz0 = trackPath(pointIndex).z + trackPath(pointIndex).nz * (trackPath(pointIndex).halfWidth + curbW)
                    rx1 = trackPath(nextIndex).x + trackPath(nextIndex).nx * (trackPath(nextIndex).halfWidth + curbW)
                    rz1 = trackPath(nextIndex).z + trackPath(nextIndex).nz * (trackPath(nextIndex).halfWidth + curbW)
                    lx1 = trackPath(nextIndex).x + trackPath(nextIndex).nx * (trackPath(nextIndex).halfWidth + curbW + ROAD_EMBANKMENT_RUN)
                    lz1 = trackPath(nextIndex).z + trackPath(nextIndex).nz * (trackPath(nextIndex).halfWidth + curbW + ROAD_EMBANKMENT_RUN)
                    WorldToView lx0, lz0, vx0, vz0
                    WorldToView rx0, rz0, vx1, vz1
                    WorldToView rx1, rz1, vx2, vz2
                    WorldToView lx1, lz1, vx3, vz3
                    DynMeshAddQuad ROAD_MESH_SLOPE, vx0, bot0Y, vz0, vx1, top0Y, vz1, vx2, top1Y, vz2, vx3, bot1Y, vz3, 0, 0, 0, 0, 0, 0, 0, 0

                    lx0 = trackPath(pointIndex).x - trackPath(pointIndex).nx * (trackPath(pointIndex).halfWidth + curbW)
                    lz0 = trackPath(pointIndex).z - trackPath(pointIndex).nz * (trackPath(pointIndex).halfWidth + curbW)
                    rx0 = trackPath(pointIndex).x - trackPath(pointIndex).nx * (trackPath(pointIndex).halfWidth + curbW + ROAD_EMBANKMENT_RUN)
                    rz0 = trackPath(pointIndex).z - trackPath(pointIndex).nz * (trackPath(pointIndex).halfWidth + curbW + ROAD_EMBANKMENT_RUN)
                    rx1 = trackPath(nextIndex).x - trackPath(nextIndex).nx * (trackPath(nextIndex).halfWidth + curbW + ROAD_EMBANKMENT_RUN)
                    rz1 = trackPath(nextIndex).z - trackPath(nextIndex).nz * (trackPath(nextIndex).halfWidth + curbW + ROAD_EMBANKMENT_RUN)
                    lx1 = trackPath(nextIndex).x - trackPath(nextIndex).nx * (trackPath(nextIndex).halfWidth + curbW)
                    lz1 = trackPath(nextIndex).z - trackPath(nextIndex).nz * (trackPath(nextIndex).halfWidth + curbW)
                    WorldToView lx0, lz0, vx0, vz0
                    WorldToView rx0, rz0, vx1, vz1
                    WorldToView rx1, rz1, vx2, vz2
                    WorldToView lx1, lz1, vx3, vz3
                    DynMeshAddQuad ROAD_MESH_SLOPE, vx0, top0Y, vz0, vx1, bot0Y, vz1, vx2, bot1Y, vz2, vx3, top1Y, vz3, 0, 0, 0, 0, 0, 0, 0, 0
                END IF
            END IF

            dashStep = pointIndex AND 3
            IF dashStep < 2 THEN
                lineW0 = .18
                lineW1 = .18
                cx0 = trackPath(pointIndex).x
                cz0 = trackPath(pointIndex).z
                cx1 = trackPath(nextIndex).x
                cz1 = trackPath(nextIndex).z
                cnx0 = trackPath(pointIndex).nx
                cnz0 = trackPath(pointIndex).nz
                cnx1 = trackPath(nextIndex).nx
                cnz1 = trackPath(nextIndex).nz

                lx0 = cx0 + cnx0 * lineW0
                lz0 = cz0 + cnz0 * lineW0
                rx0 = cx0 - cnx0 * lineW0
                rz0 = cz0 - cnz0 * lineW0
                rx1 = cx1 - cnx1 * lineW1
                rz1 = cz1 - cnz1 * lineW1
                lx1 = cx1 + cnx1 * lineW1
                lz1 = cz1 + cnz1 * lineW1

                WorldToView lx0, lz0, vx0, vz0
                WorldToView rx0, rz0, vx1, vz1
                WorldToView rx1, rz1, vx2, vz2
                WorldToView lx1, lz1, vx3, vz3

                py0 = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + .035
                py1 = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + .035
                DynMeshAddQuad ROAD_MESH_CENTER, vx0, py0, vz0, vx1, py0, vz1, vx2, py1, vz2, vx3, py1, vz3, 0, 0, 0, 0, 0, 0, 0, 0
            END IF
        END IF
    NEXT
END SUB





' Sub TunnelRockPoint: svetovy bod povrchu skutecneho uzavreneho skalniho elipsoidu.

SUB TunnelRockPoint (longAng AS SINGLE, ringAng AS SINGLE, worldX AS SINGLE, worldY AS SINGLE, worldZ AS SINGLE, texU AS SINGLE, texV AS SINGLE)
    DIM crossVal AS SINGLE
    DIM longNorm AS SINGLE
    DIM sideNorm AS SINGLE
    DIM riseNorm AS SINGLE
    DIM roughVal AS SINGLE
    DIM longDist AS SINGLE
    DIM sideDist AS SINGLE

    crossVal = COS(longAng)
    IF crossVal < 0 THEN crossVal = 0

    longNorm = SIN(longAng)
    sideNorm = COS(ringAng) * crossVal
    riseNorm = SIN(ringAng) * crossVal

    roughVal = 1.0 + SIN(longAng * 5.0 + gTunnelRock.phaseA) * .070 + COS(ringAng * 6.0 + gTunnelRock.phaseB) * .060 + SIN((longAng + ringAng) * 9.0) * .038
    roughVal = roughVal + SIN(longAng * 11.0 - ringAng * 2.0 + gTunnelRock.phaseA) * .025
    IF roughVal < .82 THEN roughVal = .82
    IF roughVal > 1.22 THEN roughVal = 1.22

    longDist = longNorm * gTunnelRock.radLen * (1.0 + SIN(ringAng * 3.0 + gTunnelRock.phaseB) * .026)
    sideDist = sideNorm * gTunnelRock.radSide * roughVal
    worldY = gTunnelRock.centerY + riseNorm * gTunnelRock.radY * roughVal

    worldX = gTunnelRock.centerX + gTunnelRock.dirX * longDist + gTunnelRock.faceX * sideDist
    worldZ = gTunnelRock.centerZ + gTunnelRock.dirZ * longDist + gTunnelRock.faceZ * sideDist

    texU = (longNorm + 1.0) * gTunnelRock.radLen * TUNNEL_ROCK_TEX_SCALE
    texV = ringAng * gTunnelRock.radSide * TUNNEL_ROCK_TEX_SCALE * .18
END SUB



' Sub TunnelRockCutHit: true, kdyz bod patri do tuneloveho prurazu.

SUB TunnelRockCutHit (longAng AS SINGLE, ringAng AS SINGLE, hitVal AS _BYTE)
    DIM worldX AS SINGLE
    DIM worldY AS SINGLE
    DIM worldZ AS SINGLE
    DIM texU AS SINGLE
    DIM texV AS SINGLE

    hitVal = 0
    IF gTunnelRock.active = 0 THEN EXIT SUB

    TunnelRockPoint longAng, ringAng, worldX, worldY, worldZ, texU, texV
    TunnelRockWorldCutHit worldX, worldY, worldZ, hitVal
END SUB



' Sub TunnelRockWorldCutHit: rez povrchu skaly pouze u dvou usti tunelu.
'
' Predchozi verze pouzivala test cele tunelove roury a mazala kazdy polygon
' elipsoidu, ktery se potkal s profilem tunelu. To z boku udelalo vykousnutou
' skorepinu a odhalilo vnitrni steny tunelu. Spravne se z povrchu elipsoidu
' odstrani jen material v miste, kde tunel skutecne vychazi z telesa ven.
' Stredni cast skaly zustava uzavrena a schovava betonovou rouru.

SUB TunnelRockWorldCutHit (worldX AS SINGLE, worldY AS SINGLE, worldZ AS SINGLE, hitVal AS _BYTE)
    DIM longVal AS SINGLE
    DIM sideVal AS SINGLE
    DIM sideDist AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM nearIndex AS LONG
    DIM holeHalf AS SINGLE
    DIM yLo AS SINGLE
    DIM yHi AS SINGLE

    hitVal = 0
    IF gTunnelRock.active = 0 THEN EXIT SUB
    IF trackCount < 2 THEN EXIT SUB

    RockLocalPos worldX, worldZ, longVal, sideVal

    ' Nejsme u konce elipsoidu: povrch musi zustat cely. Tunel je uvnitr
    ' skaly a nesmi byt z boku videt pres dlouhou vyhryznutou diru.
    IF ABS(longVal) < gTunnelRock.radLen - TUNNEL_ROCK_MOUTH_CUT_DEPTH THEN EXIT SUB

    FindNearestTrackSpan worldX, worldZ, TUNNEL_A_START, TUNNEL_A_END, sideDist, halfVal, roadYVal, nearIndex
    IF nearIndex < TUNNEL_A_START OR nearIndex > TUNNEL_A_END THEN EXIT SUB

    holeHalf = halfVal + TUNNEL_SIDE_PAD + TUNNEL_ROCK_MOUTH_SIDE_PAD
    yLo = roadYVal - TUNNEL_ROCK_MOUTH_FLOOR
    yHi = roadYVal + TUNNEL_WALL_H + TUNNEL_ROCK_MOUTH_ROOF

    IF ABS(sideDist) <= holeHalf THEN
        IF worldY >= yLo AND worldY <= yHi THEN hitVal = -1
    END IF
END SUB



' Sub TunnelRockQuadCutHit: testuje i stredy hran a stred quadu.
' Samotne ctyri rohy nestaci: u hrubeho meshe pak skala prezila mezi rohy
' a fyzicky zasahovala do tunelu.

SUB TunnelRockQuadCutHit (longAng0 AS SINGLE, ringAng0 AS SINGLE, longAng1 AS SINGLE, ringAng1 AS SINGLE, hitVal AS _BYTE)
    DIM probeVal AS _BYTE
    DIM longMid AS SINGLE
    DIM ringMid AS SINGLE

    hitVal = 0
    longMid = (longAng0 + longAng1) * .5
    ringMid = (ringAng0 + ringAng1) * .5

    TunnelRockCutHit longAng0, ringAng0, probeVal
    IF probeVal THEN hitVal = -1: EXIT SUB
    TunnelRockCutHit longAng1, ringAng0, probeVal
    IF probeVal THEN hitVal = -1: EXIT SUB
    TunnelRockCutHit longAng1, ringAng1, probeVal
    IF probeVal THEN hitVal = -1: EXIT SUB
    TunnelRockCutHit longAng0, ringAng1, probeVal
    IF probeVal THEN hitVal = -1: EXIT SUB

    TunnelRockCutHit longMid, ringAng0, probeVal
    IF probeVal THEN hitVal = -1: EXIT SUB
    TunnelRockCutHit longAng1, ringMid, probeVal
    IF probeVal THEN hitVal = -1: EXIT SUB
    TunnelRockCutHit longMid, ringAng1, probeVal
    IF probeVal THEN hitVal = -1: EXIT SUB
    TunnelRockCutHit longAng0, ringMid, probeVal
    IF probeVal THEN hitVal = -1: EXIT SUB

    TunnelRockCutHit longMid, ringMid, probeVal
    IF probeVal THEN hitVal = -1
END SUB



' Sub TunnelRockFaceIndex: najde bod trate, kde betonovy tunel protina skalni elipsoid.
' sideSign < 0 = vjezdovy konec, sideSign > 0 = vyjezdovy konec.

SUB TunnelRockFaceIndex (sideSign AS LONG, faceIndex AS LONG)
    DIM pointIndex AS LONG
    DIM startIndex AS LONG
    DIM endIndex AS LONG
    DIM longVal AS SINGLE
    DIM sideVal AS SINGLE
    DIM targetLong AS SINGLE
    DIM scoreVal AS SINGLE
    DIM bestScore AS SINGLE

    faceIndex = TUNNEL_A_START
    IF sideSign > 0 THEN faceIndex = TUNNEL_A_END
    IF gTunnelRock.active = 0 THEN EXIT SUB
    IF trackCount < 2 THEN EXIT SUB

    startIndex = TUNNEL_A_START
    endIndex = TUNNEL_A_END
    IF startIndex < 0 THEN startIndex = 0
    IF endIndex >= trackCount THEN endIndex = trackCount - 1
    IF endIndex <= startIndex THEN EXIT SUB

    targetLong = gTunnelRock.radLen
    IF sideSign < 0 THEN targetLong = -gTunnelRock.radLen
    bestScore = 1000000000.0

    FOR pointIndex = startIndex TO endIndex
        RockLocalPos trackPath(pointIndex).x, trackPath(pointIndex).z, longVal, sideVal
        scoreVal = ABS(longVal - targetLong)
        IF scoreVal < bestScore THEN
            bestScore = scoreVal
            faceIndex = pointIndex
        END IF
    NEXT
END SUB



' Sub TunnelRockPrismHit: testuje jen otvor na povrchu skaly u usti.
'
' Tohle se pouziva pouze pri stavbe statickeho display-listu skaly. Nesmi
' delat prubezny rez stredem elipsoidu, protoze ten pak zvenku odhali tunel.

SUB TunnelRockPrismHit (worldX AS SINGLE, worldY AS SINGLE, worldZ AS SINGLE, hitVal AS _BYTE)
    TunnelRockWorldCutHit worldX, worldY, worldZ, hitVal
END SUB



' Sub TunnelRockQuadBlocked: vymaze polygon jen u usti tunelu.
'
' Hruba pojistka stale existuje, ale je omezena na dve tenke oblasti u koncu
' elipsoidu. Zadny stredovy ani bocni polygon skaly se kvuli tunelove roure
' nesmi zahodit. Tim zustane skalni teleso z boku plne a pevne zavrene.

SUB TunnelRockQuadBlocked (worldX0 AS SINGLE, worldY0 AS SINGLE, worldZ0 AS SINGLE, worldX1 AS SINGLE, worldY1 AS SINGLE, worldZ1 AS SINGLE, worldX2 AS SINGLE, worldY2 AS SINGLE, worldZ2 AS SINGLE, worldX3 AS SINGLE, worldY3 AS SINGLE, worldZ3 AS SINGLE, hitVal AS _BYTE)
    DIM l0 AS SINGLE
    DIM l1 AS SINGLE
    DIM l2 AS SINGLE
    DIM l3 AS SINGLE
    DIM s0 AS SINGLE
    DIM s1 AS SINGLE
    DIM s2 AS SINGLE
    DIM s3 AS SINGLE
    DIM minLong AS SINGLE
    DIM maxLong AS SINGLE
    DIM minSide AS SINGLE
    DIM maxSide AS SINGLE
    DIM minY AS SINGLE
    DIM maxY AS SINGLE
    DIM holeHalf AS SINGLE
    DIM yLo AS SINGLE
    DIM yHi AS SINGLE
    DIM probeHit AS _BYTE
    DIM probeX AS SINGLE
    DIM probeY AS SINGLE
    DIM probeZ AS SINGLE
    DIM nearMouth AS _BYTE

    hitVal = 0
    IF gTunnelRock.active = 0 THEN EXIT SUB

    ' Prime bodove testy: rohy, stred a stredy hran. Zachyti vlastni otvor
    ' na usti, ale protoze TunnelRockPrismHit je omezeny na usti, nemuze
    ' vyhryzat bok ani stred skaly.
    TunnelRockPrismHit worldX0, worldY0, worldZ0, probeHit
    IF probeHit THEN hitVal = -1: EXIT SUB
    TunnelRockPrismHit worldX1, worldY1, worldZ1, probeHit
    IF probeHit THEN hitVal = -1: EXIT SUB
    TunnelRockPrismHit worldX2, worldY2, worldZ2, probeHit
    IF probeHit THEN hitVal = -1: EXIT SUB
    TunnelRockPrismHit worldX3, worldY3, worldZ3, probeHit
    IF probeHit THEN hitVal = -1: EXIT SUB

    probeX = (worldX0 + worldX1 + worldX2 + worldX3) * .25
    probeY = (worldY0 + worldY1 + worldY2 + worldY3) * .25
    probeZ = (worldZ0 + worldZ1 + worldZ2 + worldZ3) * .25
    TunnelRockPrismHit probeX, probeY, probeZ, probeHit
    IF probeHit THEN hitVal = -1: EXIT SUB

    probeX = (worldX0 + worldX1) * .5
    probeY = (worldY0 + worldY1) * .5
    probeZ = (worldZ0 + worldZ1) * .5
    TunnelRockPrismHit probeX, probeY, probeZ, probeHit
    IF probeHit THEN hitVal = -1: EXIT SUB

    probeX = (worldX1 + worldX2) * .5
    probeY = (worldY1 + worldY2) * .5
    probeZ = (worldZ1 + worldZ2) * .5
    TunnelRockPrismHit probeX, probeY, probeZ, probeHit
    IF probeHit THEN hitVal = -1: EXIT SUB

    probeX = (worldX2 + worldX3) * .5
    probeY = (worldY2 + worldY3) * .5
    probeZ = (worldZ2 + worldZ3) * .5
    TunnelRockPrismHit probeX, probeY, probeZ, probeHit
    IF probeHit THEN hitVal = -1: EXIT SUB

    probeX = (worldX3 + worldX0) * .5
    probeY = (worldY3 + worldY0) * .5
    probeZ = (worldZ3 + worldZ0) * .5
    TunnelRockPrismHit probeX, probeY, probeZ, probeHit
    IF probeHit THEN hitVal = -1: EXIT SUB

    ' Bounding-box pojistka uz ma striktni podminku: polygon musi byt u usti
    ' elipsoidu. Stred skaly se nikdy nesmi mazat.
    RockLocalPos worldX0, worldZ0, l0, s0
    RockLocalPos worldX1, worldZ1, l1, s1
    RockLocalPos worldX2, worldZ2, l2, s2
    RockLocalPos worldX3, worldZ3, l3, s3

    minLong = l0: maxLong = l0
    IF l1 < minLong THEN minLong = l1
    IF l2 < minLong THEN minLong = l2
    IF l3 < minLong THEN minLong = l3
    IF l1 > maxLong THEN maxLong = l1
    IF l2 > maxLong THEN maxLong = l2
    IF l3 > maxLong THEN maxLong = l3

    nearMouth = 0
    IF maxLong >= gTunnelRock.radLen - TUNNEL_ROCK_MOUTH_CUT_DEPTH THEN nearMouth = -1
    IF minLong <= -gTunnelRock.radLen + TUNNEL_ROCK_MOUTH_CUT_DEPTH THEN nearMouth = -1
    IF nearMouth = 0 THEN EXIT SUB

    minSide = s0: maxSide = s0
    IF s1 < minSide THEN minSide = s1
    IF s2 < minSide THEN minSide = s2
    IF s3 < minSide THEN minSide = s3
    IF s1 > maxSide THEN maxSide = s1
    IF s2 > maxSide THEN maxSide = s2
    IF s3 > maxSide THEN maxSide = s3

    minY = worldY0: maxY = worldY0
    IF worldY1 < minY THEN minY = worldY1
    IF worldY2 < minY THEN minY = worldY2
    IF worldY3 < minY THEN minY = worldY3
    IF worldY1 > maxY THEN maxY = worldY1
    IF worldY2 > maxY THEN maxY = worldY2
    IF worldY3 > maxY THEN maxY = worldY3

    holeHalf = gTunnelRock.roadHalf + TUNNEL_SIDE_PAD + TUNNEL_ROCK_MOUTH_SIDE_PAD
    yLo = gTunnelRock.roadY - TUNNEL_ROCK_MOUTH_FLOOR
    yHi = gTunnelRock.roadY + TUNNEL_WALL_H + TUNNEL_ROCK_MOUTH_ROOF

    IF maxSide < -holeHalf THEN EXIT SUB
    IF minSide > holeHalf THEN EXIT SUB
    IF maxY < yLo THEN EXIT SUB
    IF minY > yHi THEN EXIT SUB

    hitVal = -1
END SUB



' Sub BuildTunnelRockList: zkompiluje statickou skalu do OpenGL display-listu.

SUB BuildTunnelRockList
    DIM longSlot AS LONG
    DIM ringSlot AS LONG
    DIM longAng0 AS SINGLE
    DIM longAng1 AS SINGLE
    DIM ringAng0 AS SINGLE
    DIM ringAng1 AS SINGLE
    DIM w0x AS SINGLE
    DIM w0y AS SINGLE
    DIM w0z AS SINGLE
    DIM w1x AS SINGLE
    DIM w1y AS SINGLE
    DIM w1z AS SINGLE
    DIM w2x AS SINGLE
    DIM w2y AS SINGLE
    DIM w2z AS SINGLE
    DIM w3x AS SINGLE
    DIM w3y AS SINGLE
    DIM w3z AS SINGLE
    DIM u0 AS SINGLE
    DIM tv0 AS SINGLE
    DIM u1 AS SINGLE
    DIM tv1 AS SINGLE
    DIM u2 AS SINGLE
    DIM tv2 AS SINGLE
    DIM u3 AS SINGLE
    DIM tv3 AS SINGLE
    DIM hQuad AS _BYTE

    IF gTunnelRock.active = 0 THEN InitTunnelRock
    IF gTunnelRock.active = 0 THEN EXIT SUB

    gTunnelRock.listId = GLREF_TUNNEL_ROCK

    _GLNEWLIST gTunnelRock.listId, _GL_COMPILE
    _GLDISABLE _GL_LIGHTING
    _GLENABLE _GL_TEXTURE_2D
    _GLBINDTEXTURE _GL_TEXTURE_2D, tex(TEX_ROCK).glId
    _GLCOLOR3F 1, 1, 1
    _GLDISABLE _GL_CULL_FACE

    _GLBEGIN _GL_QUADS

    FOR longSlot = 0 TO TUNNEL_ROCK_L_STEPS - 1
        longAng0 = -PI_VAL * .5 + PI_VAL * longSlot / TUNNEL_ROCK_L_STEPS
        longAng1 = -PI_VAL * .5 + PI_VAL * (longSlot + 1) / TUNNEL_ROCK_L_STEPS

        FOR ringSlot = 0 TO TUNNEL_ROCK_RING_STEPS - 1
            ringAng0 = PI_VAL * 2.0 * ringSlot / TUNNEL_ROCK_RING_STEPS
            ringAng1 = PI_VAL * 2.0 * (ringSlot + 1) / TUNNEL_ROCK_RING_STEPS

            TunnelRockPoint longAng0, ringAng0, w0x, w0y, w0z, u0, tv0
            TunnelRockPoint longAng1, ringAng0, w1x, w1y, w1z, u1, tv1
            TunnelRockPoint longAng1, ringAng1, w2x, w2y, w2z, u2, tv2
            TunnelRockPoint longAng0, ringAng1, w3x, w3y, w3z, u3, tv3

            TunnelRockQuadBlocked w0x, w0y, w0z, w1x, w1y, w1z, w2x, w2y, w2z, w3x, w3y, w3z, hQuad
            IF hQuad = 0 THEN TunnelRockQuadCutHit longAng0, ringAng0, longAng1, ringAng1, hQuad

            IF hQuad = 0 THEN
                _GLTEXCOORD2F u0, tv0
                _GLVERTEX3F w0x, w0y, w0z
                _GLTEXCOORD2F u1, tv1
                _GLVERTEX3F w1x, w1y, w1z
                _GLTEXCOORD2F u2, tv2
                _GLVERTEX3F w2x, w2y, w2z
                _GLTEXCOORD2F u3, tv3
                _GLVERTEX3F w3x, w3y, w3z
            END IF
        NEXT
    NEXT

    _GLEND

    ' Zadna rovna kamenna maska pred tunelem: vjezd ma byt rez skutecnym
    ' elipsoidem, ne dalsi vertikalni stit.  Na povrchu skaly jsou jen
    ' staticke stromove karty mimo prujezd.
    DrawRockStaticTrees

    _GLDISABLE _GL_TEXTURE_2D
    _GLENDLIST

    gTunnelRock.listReady = -1
END SUB




' Sub DrawRockMouthFace: kamenny prekryv okolo usti tunelu.
'
' Neni to dalsi fake skala pred tunelem.  Je to celni kamenna maska na
' skutecnem pruniku tunelu se skalnim telesem.  Zakryva zubaty okraj
' elipsoidniho meshe a hlavne nedovoli, aby byly z boku videt vnitrni
' steny tunelu.  Otvor pro vozovku zustava vynechany.

SUB DrawRockMouthFace (sideSign AS LONG)
    DIM faceIndex AS LONG
    DIM colIndex AS LONG
    DIM rowIndex AS LONG
    DIM s0 AS SINGLE
    DIM s1 AS SINGLE
    DIM y0 AS SINGLE
    DIM y1 AS SINGLE
    DIM sm AS SINGLE
    DIM ym AS SINGLE
    DIM baseX AS SINGLE
    DIM baseZ AS SINGLE
    DIM roadYVal AS SINGLE
    DIM innerHalf AS SINGLE
    DIM innerFloor AS SINGLE
    DIM shoulderY AS SINGLE
    DIM archRise AS SINGLE
    DIM outerHalf AS SINGLE
    DIM yMin AS SINGLE
    DIM yMax AS SINGLE
    DIM stepS AS SINGLE
    DIM stepY AS SINGLE
    DIM openVal AS _BYTE
    DIM bump0 AS SINGLE
    DIM bump1 AS SINGLE
    DIM bump2 AS SINGLE
    DIM bump3 AS SINGLE
    DIM outX AS SINGLE
    DIM outZ AS SINGLE
    DIM nxVal AS SINGLE
    DIM nzVal AS SINGLE
    DIM texMul AS SINGLE

    IF gTunnelRock.active = 0 THEN EXIT SUB
    IF trackCount < 2 THEN EXIT SUB

    TunnelRockFaceIndex sideSign, faceIndex
    IF faceIndex < 0 OR faceIndex >= trackCount THEN EXIT SUB

    baseX = trackPath(faceIndex).x
    baseZ = trackPath(faceIndex).z
    roadYVal = trackPath(faceIndex).y
    nxVal = trackPath(faceIndex).nx
    nzVal = trackPath(faceIndex).nz

    innerHalf = trackPath(faceIndex).halfWidth + TUNNEL_SIDE_PAD + 1.15
    innerFloor = roadYVal - .55
    shoulderY = roadYVal + TUNNEL_WALL_H * .58
    archRise = innerHalf * .72
    outerHalf = innerHalf + TUNNEL_ROCK_FACE_OUT_PAD
    yMin = innerFloor - TUNNEL_ROCK_FACE_DOWN_PAD
    yMax = shoulderY + archRise + TUNNEL_ROCK_FACE_UP_PAD
    stepS = (outerHalf * 2.0) / TUNNEL_ROCK_FACE_COLS
    stepY = (yMax - yMin) / TUNNEL_ROCK_FACE_ROWS
    texMul = TUNNEL_ROCK_TEX_SCALE * 2.2

    _GLCOLOR3F .86, .86, .84

    _GLBEGIN _GL_QUADS
    FOR rowIndex = 0 TO TUNNEL_ROCK_FACE_ROWS - 1
        y0 = yMin + stepY * rowIndex
        y1 = yMin + stepY * (rowIndex + 1)
        ym = (y0 + y1) * .5

        FOR colIndex = 0 TO TUNNEL_ROCK_FACE_COLS - 1
            s0 = -outerHalf + stepS * colIndex
            s1 = -outerHalf + stepS * (colIndex + 1)
            sm = (s0 + s1) * .5

            openVal = 0
            IF ym >= innerFloor THEN
                IF ym <= shoulderY THEN
                    IF ABS(sm) <= innerHalf THEN openVal = -1
                ELSE
                    IF ((sm / innerHalf) * (sm / innerHalf) + ((ym - shoulderY) / archRise) * ((ym - shoulderY) / archRise)) <= 1.0 THEN openVal = -1
                END IF
            END IF

            IF openVal = 0 THEN
                bump0 = SIN(s0 * .21 + y0 * .13 + gTunnelRock.phaseA) * .55 + COS(y0 * .29 + gTunnelRock.phaseB) * .32
                bump1 = SIN(s1 * .21 + y0 * .13 + gTunnelRock.phaseA) * .55 + COS(y0 * .29 + gTunnelRock.phaseB) * .32
                bump2 = SIN(s1 * .21 + y1 * .13 + gTunnelRock.phaseA) * .55 + COS(y1 * .29 + gTunnelRock.phaseB) * .32
                bump3 = SIN(s0 * .21 + y1 * .13 + gTunnelRock.phaseA) * .55 + COS(y1 * .29 + gTunnelRock.phaseB) * .32

                outX = gTunnelRock.dirX * sideSign
                outZ = gTunnelRock.dirZ * sideSign

                _GLTEXCOORD2F s0 * texMul, y0 * texMul
                _GLVERTEX3F baseX + nxVal * s0 + outX * (.90 + bump0), y0, baseZ + nzVal * s0 + outZ * (.90 + bump0)
                _GLTEXCOORD2F s1 * texMul, y0 * texMul
                _GLVERTEX3F baseX + nxVal * s1 + outX * (.90 + bump1), y0, baseZ + nzVal * s1 + outZ * (.90 + bump1)
                _GLTEXCOORD2F s1 * texMul, y1 * texMul
                _GLVERTEX3F baseX + nxVal * s1 + outX * (.90 + bump2), y1, baseZ + nzVal * s1 + outZ * (.90 + bump2)
                _GLTEXCOORD2F s0 * texMul, y1 * texMul
                _GLVERTEX3F baseX + nxVal * s0 + outX * (.90 + bump3), y1, baseZ + nzVal * s0 + outZ * (.90 + bump3)
            END IF
        NEXT
    NEXT
    _GLEND
END SUB




' Sub DrawRockStaticTrees: male staticke stromove karty na hornim povrchu skaly.
' Nejsou to generovane objekty v zakazane zone; jsou soucast staticke skaly
' a jsou vynechane v okoli portalu a nizkeho prujezdu.

SUB DrawRockStaticTrees
    DIM treeIndex AS LONG
    DIM longAng AS SINGLE
    DIM ringAng AS SINGLE
    DIM worldX AS SINGLE
    DIM worldY AS SINGLE
    DIM worldZ AS SINGLE
    DIM texU AS SINGLE
    DIM texV AS SINGLE
    DIM longVal AS SINGLE
    DIM sideVal AS SINGLE
    DIM treeW AS SINGLE
    DIM treeH AS SINGLE
    DIM canDraw AS _BYTE
    DIM seedA AS LONG
    DIM seedB AS LONG

    IF gTunnelRock.active = 0 THEN EXIT SUB
    IF TUNNEL_ROCK_STATIC_TREES <= 0 THEN EXIT SUB

    _GLENABLE _GL_TEXTURE_2D
    _GLBINDTEXTURE _GL_TEXTURE_2D, tex(TEX_TREE).glId
    _GLENABLE _GL_ALPHA_TEST
    _GLALPHAFUNC _GL_GREATER, .25
    _GLCOLOR3F 1, 1, 1

    FOR treeIndex = 0 TO TUNNEL_ROCK_STATIC_TREES - 1
        seedA = (treeIndex * 37 + 11) MOD 100
        seedB = (treeIndex * 53 + 19) MOD 100

        longAng = -1.03 + 2.06 * (seedA / 99.0)
        ringAng = .62 + 1.96 * (seedB / 99.0)

        TunnelRockPoint longAng, ringAng, worldX, worldY, worldZ, texU, texV
        RockLocalPos worldX, worldZ, longVal, sideVal

        canDraw = -1
        IF worldY < gTunnelRock.roadY + 8.0 THEN canDraw = 0
        IF ABS(longVal) > gTunnelRock.radLen - 32.0 THEN canDraw = 0
        IF ABS(sideVal) < gTunnelRock.roadHalf + TUNNEL_SIDE_PAD + 20.0 THEN
            IF worldY < gTunnelRock.roadY + TUNNEL_WALL_H + 18.0 THEN canDraw = 0
        END IF

        IF canDraw THEN
            treeW = 3.6 + ((treeIndex * 17) MOD 7) * .22
            treeH = 7.4 + ((treeIndex * 23) MOD 9) * .35
            EmitTreeCardWorld worldX, worldY - .15, worldZ, gTunnelRock.dirX, gTunnelRock.dirZ, treeW, treeH
            EmitTreeCardWorld worldX, worldY - .15, worldZ, gTunnelRock.faceX, gTunnelRock.faceZ, treeW, treeH
        END IF
    NEXT

    _GLDISABLE _GL_ALPHA_TEST
END SUB



' Sub TunnelRockVertex: pripravi jeden vrchol texturovaneho elipsoidu.

SUB TunnelRockVertex (longAng AS SINGLE, ringAng AS SINGLE, viewX AS SINGLE, viewY AS SINGLE, viewZ AS SINGLE, texU AS SINGLE, texV AS SINGLE)
    DIM worldX AS SINGLE
    DIM worldY AS SINGLE
    DIM worldZ AS SINGLE

    TunnelRockPoint longAng, ringAng, worldX, worldY, worldZ, texU, texV
    WorldToView worldX, worldZ, viewX, viewZ
    viewY = worldY - gCarWorldY
END SUB



' Sub DrawTunnelTerrain: vykresli skutecny staticky skalni elipsoid.
' Skala se generuje jednou do display-listu.  V kazdem frame se uz jen
' prehraje hotova geometrie ve world-space kamere, takze nema drtit CPU.

SUB DrawTunnelTerrain
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE

    IF TUNNEL_TEST_ON = 0 THEN EXIT SUB
    IF gTunnelRock.active = 0 THEN InitTunnelRock
    IF gTunnelRock.active = 0 THEN EXIT SUB
    IF trackCount < 2 THEN EXIT SUB

    WorldToLocal gTunnelRock.centerX, gTunnelRock.centerZ, localX, forwardVal
    IF forwardVal < -560.0 OR forwardVal > ROAD_DRAW_FORWARD + 620.0 THEN EXIT SUB
    IF ABS(localX) > ROAD_DRAW_SIDE_LIMIT + 620.0 THEN EXIT SUB

    IF gTunnelRock.listReady = 0 THEN BuildTunnelRockList
    IF gTunnelRock.listReady = 0 THEN EXIT SUB

    SetWorldCamera
    _GLDISABLE _GL_LIGHTING
    _GLDISABLECLIENTSTATE _GL_VERTEX_ARRAY
    _GLDISABLECLIENTSTATE _GL_TEXTURE_COORD_ARRAY
    _GLDISABLE _GL_BLEND
    _GLDEPTHMASK _GL_TRUE
    _GLCALLLIST gTunnelRock.listId
    SetDriveCamera
END SUB



' Sub DrawTunnelRockCutAt: hruby skalni rez kolem otvoru tunelu.
' Neni to samostatna kulisa; navazuje na stejne elipsoidni teleso.

SUB DrawTunnelRockCutAt (pointIndex AS LONG)
    DIM edgeVal AS SINGLE
    DIM ringSlot AS LONG
    DIM sideA AS SINGLE
    DIM sideB AS SINGLE
    DIM sideC AS SINGLE
    DIM sideD AS SINGLE
    DIM yA AS SINGLE
    DIM yB AS SINGLE
    DIM yC AS SINGLE
    DIM yD AS SINGLE
    DIM p0X AS SINGLE
    DIM p0Z AS SINGLE
    DIM p1X AS SINGLE
    DIM p1Z AS SINGLE
    DIM p2X AS SINGLE
    DIM p2Z AS SINGLE
    DIM p3X AS SINGLE
    DIM p3Z AS SINGLE
    DIM v0X AS SINGLE
    DIM v0Z AS SINGLE
    DIM v1X AS SINGLE
    DIM v1Z AS SINGLE
    DIM v2X AS SINGLE
    DIM v2Z AS SINGLE
    DIM v3X AS SINGLE
    DIM v3Z AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM floorY AS SINGLE
    DIM roofY AS SINGLE
    DIM topY AS SINGLE
    DIM outerSide AS SINGLE
    DIM u0 AS SINGLE
    DIM u1 AS SINGLE
    DIM tv0 AS SINGLE
    DIM tv1 AS SINGLE

    IF gTunnelRock.active = 0 THEN EXIT SUB
    IF pointIndex < 0 OR pointIndex >= trackCount THEN EXIT SUB

    WorldToLocal trackPath(pointIndex).x, trackPath(pointIndex).z, localX, forwardVal
    IF forwardVal < -32.0 OR forwardVal > ROAD_DRAW_FORWARD THEN EXIT SUB
    IF ABS(localX) > ROAD_DRAW_SIDE_LIMIT THEN EXIT SUB

    edgeVal = trackPath(pointIndex).halfWidth + TUNNEL_SIDE_PAD + TUNNEL_ROCK_HOLE_PAD * .82
    outerSide = edgeVal + 18.0
    floorY = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS - TUNNEL_ROCK_HOLE_FLOOR
    roofY = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + TUNNEL_WALL_H + TUNNEL_ROCK_HOLE_ROOF * .62
    topY = roofY + 14.0

    _GLBINDTEXTURE _GL_TEXTURE_2D, tex(TEX_ROCK).glId
    _GLCOLOR3F .86, .86, .84
    _GLBEGIN _GL_QUADS

    FOR ringSlot = 0 TO TUNNEL_ROCK_PORTAL_RING - 1
        sideA = edgeVal + (outerSide - edgeVal) * ringSlot / TUNNEL_ROCK_PORTAL_RING
        sideB = edgeVal + (outerSide - edgeVal) * (ringSlot + 1) / TUNNEL_ROCK_PORTAL_RING
        yA = roofY + (topY - roofY) * ringSlot / TUNNEL_ROCK_PORTAL_RING
        yB = roofY + (topY - roofY) * (ringSlot + 1) / TUNNEL_ROCK_PORTAL_RING

        ' Levy skalni bok rezu.
        p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * sideA
        p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * sideA
        p1X = trackPath(pointIndex).x + trackPath(pointIndex).nx * sideB
        p1Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * sideB
        WorldToView p0X, p0Z, v0X, v0Z
        WorldToView p1X, p1Z, v1X, v1Z
        u0 = ringSlot * .33
        u1 = (ringSlot + 1) * .33
        tv0 = pointIndex * .015
        tv1 = tv0 + 1.0
        _GLTEXCOORD2F u0, tv0
        _GLVERTEX3F v0X, floorY, v0Z
        _GLTEXCOORD2F u1, tv0
        _GLVERTEX3F v1X, floorY + .22, v1Z
        _GLTEXCOORD2F u1, tv1
        _GLVERTEX3F v1X, roofY + .18, v1Z
        _GLTEXCOORD2F u0, tv1
        _GLVERTEX3F v0X, roofY, v0Z

        ' Pravy skalni bok rezu.
        p2X = trackPath(pointIndex).x - trackPath(pointIndex).nx * sideA
        p2Z = trackPath(pointIndex).z - trackPath(pointIndex).nz * sideA
        p3X = trackPath(pointIndex).x - trackPath(pointIndex).nx * sideB
        p3Z = trackPath(pointIndex).z - trackPath(pointIndex).nz * sideB
        WorldToView p2X, p2Z, v2X, v2Z
        WorldToView p3X, p3Z, v3X, v3Z
        _GLTEXCOORD2F u0, tv0
        _GLVERTEX3F v3X, floorY + .22, v3Z
        _GLTEXCOORD2F u1, tv0
        _GLVERTEX3F v2X, floorY, v2Z
        _GLTEXCOORD2F u1, tv1
        _GLVERTEX3F v2X, roofY, v2Z
        _GLTEXCOORD2F u0, tv1
        _GLVERTEX3F v3X, roofY + .18, v3Z

        ' Horni skalni oblouk rezu.
        sideC = -sideA
        sideD = sideA
        p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * sideC
        p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * sideC
        p1X = trackPath(pointIndex).x + trackPath(pointIndex).nx * sideD
        p1Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * sideD
        p2X = trackPath(pointIndex).x + trackPath(pointIndex).nx * sideD * (1.0 + ringSlot * .018)
        p2Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * sideD * (1.0 + ringSlot * .018)
        p3X = trackPath(pointIndex).x + trackPath(pointIndex).nx * sideC * (1.0 + ringSlot * .018)
        p3Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * sideC * (1.0 + ringSlot * .018)
        WorldToView p0X, p0Z, v0X, v0Z
        WorldToView p1X, p1Z, v1X, v1Z
        WorldToView p2X, p2Z, v2X, v2Z
        WorldToView p3X, p3Z, v3X, v3Z
        yC = yA + SIN(ringSlot * 1.7 + gTunnelRock.phaseA) * .22
        yD = yB + COS(ringSlot * 1.4 + gTunnelRock.phaseB) * .25
        _GLTEXCOORD2F 0, u0
        _GLVERTEX3F v0X, yC, v0Z
        _GLTEXCOORD2F 1, u0
        _GLVERTEX3F v1X, yC + .15, v1Z
        _GLTEXCOORD2F 1, u1
        _GLVERTEX3F v2X, yD, v2Z
        _GLTEXCOORD2F 0, u1
        _GLVERTEX3F v3X, yD - .12, v3Z
    NEXT

    _GLEND
END SUB



' Sub DrawTunnelShell: prvni jednoducha geometrie testovaciho tunelu.
' Kresli se ve stejnem drive-camera prostoru jako silnice, aby se zatim
' nemusely menit chunk display-listy ani generator trate.

SUB DrawTunnelShell
    DIM relIndex AS LONG
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM midX AS SINGLE
    DIM midZ AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM left0X AS SINGLE
    DIM left0Z AS SINGLE
    DIM left1X AS SINGLE
    DIM left1Z AS SINGLE
    DIM right0X AS SINGLE
    DIM right0Z AS SINGLE
    DIM right1X AS SINGLE
    DIM right1Z AS SINGLE
    DIM center0X AS SINGLE
    DIM center0Z AS SINGLE
    DIM center1X AS SINGLE
    DIM center1Z AS SINGLE
    DIM viewL0X AS SINGLE
    DIM viewL0Z AS SINGLE
    DIM viewL1X AS SINGLE
    DIM viewL1Z AS SINGLE
    DIM viewR0X AS SINGLE
    DIM viewR0Z AS SINGLE
    DIM viewR1X AS SINGLE
    DIM viewR1Z AS SINGLE
    DIM viewC0X AS SINGLE
    DIM viewC0Z AS SINGLE
    DIM viewC1X AS SINGLE
    DIM viewC1Z AS SINGLE
    DIM floorY0 AS SINGLE
    DIM floorY1 AS SINGLE
    DIM roofY0 AS SINGLE
    DIM roofY1 AS SINGLE
    DIM edge0 AS SINGLE
    DIM edge1 AS SINGLE
    DIM slotVal AS LONG
    DIM phaseStep AS LONG
    DIM nearStep AS LONG
    DIM glowVal AS SINGLE
    DIM leftTone AS SINGLE
    DIM rightTone AS SINGLE
    DIM roofTone AS SINGLE
    DIM glBoost AS SINGLE
    DIM nearBoost AS SINGLE
    DIM leftNX AS SINGLE
    DIM leftNZ AS SINGLE
    DIM rightNX AS SINGLE
    DIM rightNZ AS SINGLE
    DIM magVal AS SINGLE
    DIM tunnelLightingOn AS LONG
    DIM rockLong AS SINGLE
    DIM rockSide AS SINGLE
    DIM drawSeg AS _BYTE
    DIM faceIndexVal AS LONG

    IF TUNNEL_TEST_ON = 0 THEN EXIT SUB
    IF trackCount < 2 THEN EXIT SUB

    _GLDISABLE _GL_TEXTURE_2D
    _GLDISABLECLIENTSTATE _GL_VERTEX_ARRAY
    _GLDISABLECLIENTSTATE _GL_TEXTURE_COORD_ARRAY
    _GLDISABLE _GL_CULL_FACE

    tunnelLightingOn = 0
    IF TUNNEL_GL_LIGHT_ON <> 0 AND gTunnelFX > .01 THEN
        SetupTunnelGLLights
        tunnelLightingOn = -1
    END IF

    FOR relIndex = -ROAD_SEG_BACK TO ROAD_SEG_FRONT
        pointIndex = gNearestIndex + relIndex
        DO WHILE pointIndex < 0
            pointIndex = pointIndex + trackCount
        LOOP
        DO WHILE pointIndex >= trackCount
            pointIndex = pointIndex - trackCount
        LOOP

        IF pointIndex >= TUNNEL_A_START AND pointIndex < TUNNEL_A_END THEN
            nextIndex = pointIndex + 1
            IF nextIndex >= trackCount THEN nextIndex = 0

            midX = (trackPath(pointIndex).x + trackPath(nextIndex).x) * .5
            midZ = (trackPath(pointIndex).z + trackPath(nextIndex).z) * .5
            drawSeg = -1
            IF gTunnelRock.active = 0 THEN InitTunnelRock
            IF gTunnelRock.active THEN
                RockLocalPos midX, midZ, rockLong, rockSide
                IF ABS(rockLong) > gTunnelRock.radLen - TUNNEL_ROCK_SHELL_RECESS THEN drawSeg = 0
            END IF

            IF drawSeg THEN
                WorldToLocal midX, midZ, localX, forwardVal

                IF forwardVal > -18.0 AND forwardVal < ROAD_DRAW_FORWARD AND ABS(localX) < ROAD_DRAW_SIDE_LIMIT THEN
                    edge0 = trackPath(pointIndex).halfWidth + TUNNEL_SIDE_PAD
                    edge1 = trackPath(nextIndex).halfWidth + TUNNEL_SIDE_PAD

                    center0X = trackPath(pointIndex).x
                    center0Z = trackPath(pointIndex).z
                    center1X = trackPath(nextIndex).x
                    center1Z = trackPath(nextIndex).z

                    left0X = center0X + trackPath(pointIndex).nx * edge0
                    left0Z = center0Z + trackPath(pointIndex).nz * edge0
                    right0X = center0X - trackPath(pointIndex).nx * edge0
                    right0Z = center0Z - trackPath(pointIndex).nz * edge0

                    left1X = center1X + trackPath(nextIndex).nx * edge1
                    left1Z = center1Z + trackPath(nextIndex).nz * edge1
                    right1X = center1X - trackPath(nextIndex).nx * edge1
                    right1Z = center1Z - trackPath(nextIndex).nz * edge1

                    WorldToView left0X, left0Z, viewL0X, viewL0Z
                    WorldToView left1X, left1Z, viewL1X, viewL1Z
                    WorldToView right0X, right0Z, viewR0X, viewR0Z
                    WorldToView right1X, right1Z, viewR1X, viewR1Z
                    WorldToView center0X, center0Z, viewC0X, viewC0Z
                    WorldToView center1X, center1Z, viewC1X, viewC1Z

                    floorY0 = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS - TUNNEL_WALL_FOOT_SINK
                    floorY1 = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS - TUNNEL_WALL_FOOT_SINK
                    roofY0 = floorY0 + TUNNEL_WALL_H + TUNNEL_ROOF_BIAS
                    roofY1 = floorY1 + TUNNEL_WALL_H + TUNNEL_ROOF_BIAS

                    slotVal = pointIndex - TUNNEL_A_START
                    phaseStep = slotVal MOD TUNNEL_LAMP_STEP
                    nearStep = phaseStep
                    IF TUNNEL_LAMP_STEP - phaseStep < nearStep THEN nearStep = TUNNEL_LAMP_STEP - phaseStep
                    glowVal = 1.0 - nearStep / (TUNNEL_LAMP_STEP * .5)
                    IF glowVal < 0.0 THEN glowVal = 0.0
                    IF glowVal > 1.0 THEN glowVal = 1.0

                    leftTone = .155 + glowVal * .085
                    rightTone = .135 + glowVal * .070
                    roofTone = .105 + glowVal * .060

                    IF tunnelLightingOn AND TUNNEL_GL_VIS_BOOST <> 0 THEN
                        nearBoost = 1.0 - ABS(forwardVal - 14.0) / TUNNEL_GL_NEAR_LEN
                        IF nearBoost < 0.0 THEN nearBoost = 0.0
                        IF nearBoost > 1.0 THEN nearBoost = 1.0
                        glBoost = (nearBoost * .65 + glowVal * .35) * TUNNEL_GL_COLOR_GAIN * gTunnelFX
                        leftTone = leftTone + glBoost
                        rightTone = rightTone + glBoost * .92
                        roofTone = roofTone + glBoost * 1.12
                        IF leftTone > .42 THEN leftTone = .42
                        IF rightTone > .39 THEN rightTone = .39
                        IF roofTone > .37 THEN roofTone = .37
                    END IF

                    leftNX = ((viewC0X + viewC1X) * .5) - ((viewL0X + viewL1X) * .5)
                    leftNZ = ((viewC0Z + viewC1Z) * .5) - ((viewL0Z + viewL1Z) * .5)
                    magVal = SQR(leftNX * leftNX + leftNZ * leftNZ)
                    IF magVal > .0001 THEN
                        leftNX = leftNX / magVal
                        leftNZ = leftNZ / magVal
                    ELSE
                        leftNX = -1
                        leftNZ = 0
                    END IF

                    rightNX = ((viewC0X + viewC1X) * .5) - ((viewR0X + viewR1X) * .5)
                    rightNZ = ((viewC0Z + viewC1Z) * .5) - ((viewR0Z + viewR1Z) * .5)
                    magVal = SQR(rightNX * rightNX + rightNZ * rightNZ)
                    IF magVal > .0001 THEN
                        rightNX = rightNX / magVal
                        rightNZ = rightNZ / magVal
                    ELSE
                        rightNX = 1
                        rightNZ = 0
                    END IF

                    _GLBEGIN _GL_QUADS

                    ' Leva stena.
                    _GLCOLOR3F leftTone, leftTone, leftTone + .012
                    IF tunnelLightingOn THEN _GLNORMAL3F leftNX, 0, leftNZ
                    _GLVERTEX3F viewL0X, floorY0, viewL0Z
                    _GLVERTEX3F viewL1X, floorY1, viewL1Z
                    _GLVERTEX3F viewL1X, roofY1, viewL1Z
                    _GLVERTEX3F viewL0X, roofY0, viewL0Z

                    ' Prava stena.
                    _GLCOLOR3F rightTone, rightTone, rightTone + .010
                    IF tunnelLightingOn THEN _GLNORMAL3F rightNX, 0, rightNZ
                    _GLVERTEX3F viewR1X, floorY1, viewR1Z
                    _GLVERTEX3F viewR0X, floorY0, viewR0Z
                    _GLVERTEX3F viewR0X, roofY0, viewR0Z
                    _GLVERTEX3F viewR1X, roofY1, viewR1Z

                    ' Strop.
                    _GLCOLOR3F roofTone, roofTone, roofTone + .010
                    IF tunnelLightingOn THEN _GLNORMAL3F 0, -1, 0
                    _GLVERTEX3F viewL0X, roofY0, viewL0Z
                    _GLVERTEX3F viewL1X, roofY1, viewL1Z
                    _GLVERTEX3F viewR1X, roofY1, viewR1Z
                    _GLVERTEX3F viewR0X, roofY0, viewR0Z

                    _GLEND

                    IF tunnelLightingOn THEN _GLDISABLE _GL_LIGHTING
                    DrawTunnelDetailAt pointIndex, nextIndex, slotVal
                    IF tunnelLightingOn THEN _GLENABLE _GL_LIGHTING
                END IF
            END IF
        END IF
    NEXT

    IF tunnelLightingOn THEN TeardownTunnelGLLights

    IF gTunnelRock.active = 0 THEN InitTunnelRock
    IF gTunnelRock.active THEN
        TunnelRockFaceIndex -1, faceIndexVal
        DrawTunnelPortalAt faceIndexVal
        TunnelRockFaceIndex 1, faceIndexVal
        DrawTunnelPortalAt faceIndexVal
    ELSE
        DrawTunnelPortalAt TUNNEL_A_START
        DrawTunnelPortalAt TUNNEL_A_END
    END IF
END SUB



' Sub SetupTunnelGLLights: zapne jemny fixed-pipeline lighting jen pro tunelove plochy.
' Lampy samotne zustavaji fake-emissive geometri?; lighting dava stenam a stropu plasti?nost.

SUB SetupTunnelGLLights
    DIM amb(0 TO 3) AS SINGLE
    DIM dif0(0 TO 3) AS SINGLE
    DIM spec0(0 TO 3) AS SINGLE
    DIM pos0(0 TO 3) AS SINGLE
    DIM dif1(0 TO 3) AS SINGLE
    DIM spec1(0 TO 3) AS SINGLE
    DIM pos1(0 TO 3) AS SINGLE

    amb(0) = TUNNEL_GL_AMBIENT: amb(1) = TUNNEL_GL_AMBIENT: amb(2) = TUNNEL_GL_AMBIENT + .015: amb(3) = 1

    dif0(0) = TUNNEL_GL_HEAD_DIFF
    dif0(1) = TUNNEL_GL_HEAD_DIFF * .97
    dif0(2) = TUNNEL_GL_HEAD_DIFF * .90
    dif0(3) = 1

    spec0(0) = TUNNEL_GL_SPEC
    spec0(1) = TUNNEL_GL_SPEC
    spec0(2) = TUNNEL_GL_SPEC * .95
    spec0(3) = 1

    pos0(0) = 0
    pos0(1) = 1.15
    pos0(2) = .25
    pos0(3) = 1

    dif1(0) = TUNNEL_GL_LAMP_DIFF
    dif1(1) = TUNNEL_GL_LAMP_DIFF * .98
    dif1(2) = TUNNEL_GL_LAMP_DIFF * .92
    dif1(3) = 1

    spec1(0) = TUNNEL_GL_SPEC * .55
    spec1(1) = TUNNEL_GL_SPEC * .55
    spec1(2) = TUNNEL_GL_SPEC * .50
    spec1(3) = 1

    pos1(0) = 0
    pos1(1) = TUNNEL_WALL_H - .45
    pos1(2) = -20.0
    pos1(3) = 1

    _GLSHADEMODEL _GL_SMOOTH
    _GLENABLE _GL_NORMALIZE
    _GLENABLE _GL_COLOR_MATERIAL
    _GLCOLORMATERIAL _GL_FRONT_AND_BACK, _GL_AMBIENT_AND_DIFFUSE
    _GLENABLE _GL_LIGHTING
    _GLENABLE _GL_LIGHT0
    _GLENABLE _GL_LIGHT1

    _GLLIGHTFV _GL_LIGHT0, _GL_AMBIENT, _OFFSET(amb(0))
    _GLLIGHTFV _GL_LIGHT0, _GL_DIFFUSE, _OFFSET(dif0(0))
    _GLLIGHTFV _GL_LIGHT0, _GL_SPECULAR, _OFFSET(spec0(0))
    _GLLIGHTFV _GL_LIGHT0, _GL_POSITION, _OFFSET(pos0(0))
    _GLLIGHTF _GL_LIGHT0, _GL_CONSTANT_ATTENUATION, 1
    _GLLIGHTF _GL_LIGHT0, _GL_LINEAR_ATTENUATION, .014

    _GLLIGHTFV _GL_LIGHT1, _GL_AMBIENT, _OFFSET(amb(0))
    _GLLIGHTFV _GL_LIGHT1, _GL_DIFFUSE, _OFFSET(dif1(0))
    _GLLIGHTFV _GL_LIGHT1, _GL_SPECULAR, _OFFSET(spec1(0))
    _GLLIGHTFV _GL_LIGHT1, _GL_POSITION, _OFFSET(pos1(0))
    _GLLIGHTF _GL_LIGHT1, _GL_CONSTANT_ATTENUATION, 1
    _GLLIGHTF _GL_LIGHT1, _GL_LINEAR_ATTENUATION, .010
END SUB



' Sub TeardownTunnelGLLights: vrati fixed-pipeline lighting zpet do bezpecneho stavu.

SUB TeardownTunnelGLLights
    _GLDISABLE _GL_LIGHT1
    _GLDISABLE _GL_LIGHT0
    _GLDISABLE _GL_LIGHTING
    _GLDISABLE _GL_COLOR_MATERIAL
    _GLDISABLE _GL_NORMALIZE
    _GLCOLOR4F 1, 1, 1, 1
END SUB


' Sub DrawTunnelDetailAt: vnitrni vybaveni tunelu a fake-light prvky.
' Svetla nejsou skutecne OpenGL zdroje; jde o geometrii a barevne zesvetleni.

SUB DrawTunnelDetailAt (pointIndex AS LONG, nextIndex AS LONG, slotVal AS LONG)
    DIM half0Val AS SINGLE
    DIM half1Val AS SINGLE
    DIM sideSlot AS LONG
    DIM sideSign AS SINGLE
    DIM off0Val AS SINGLE
    DIM off1Val AS SINGLE
    DIM p0X AS SINGLE
    DIM p0Z AS SINGLE
    DIM p1X AS SINGLE
    DIM p1Z AS SINGLE
    DIM p2X AS SINGLE
    DIM p2Z AS SINGLE
    DIM p3X AS SINGLE
    DIM p3Z AS SINGLE
    DIM view0X AS SINGLE
    DIM view0Z AS SINGLE
    DIM view1X AS SINGLE
    DIM view1Z AS SINGLE
    DIM view2X AS SINGLE
    DIM view2Z AS SINGLE
    DIM view3X AS SINGLE
    DIM view3Z AS SINGLE
    DIM y0a AS SINGLE
    DIM y0b AS SINGLE
    DIM y1a AS SINGLE
    DIM y1b AS SINGLE
    DIM yTop AS SINGLE
    DIM yBot AS SINGLE

    IF (slotVal MOD TUNNEL_LAMP_STEP) = 0 THEN
        half0Val = TUNNEL_LAMP_HALF_W
        half1Val = TUNNEL_LAMP_HALF_W
        p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * half0Val
        p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * half0Val
        p1X = trackPath(nextIndex).x + trackPath(nextIndex).nx * half1Val
        p1Z = trackPath(nextIndex).z + trackPath(nextIndex).nz * half1Val
        p2X = trackPath(nextIndex).x - trackPath(nextIndex).nx * half1Val
        p2Z = trackPath(nextIndex).z - trackPath(nextIndex).nz * half1Val
        p3X = trackPath(pointIndex).x - trackPath(pointIndex).nx * half0Val
        p3Z = trackPath(pointIndex).z - trackPath(pointIndex).nz * half0Val
        WorldToView p0X, p0Z, view0X, view0Z
        WorldToView p1X, p1Z, view1X, view1Z
        WorldToView p2X, p2Z, view2X, view2Z
        WorldToView p3X, p3Z, view3X, view3Z
        y0a = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + TUNNEL_WALL_H + TUNNEL_ROOF_BIAS - .045
        y1a = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + TUNNEL_WALL_H + TUNNEL_ROOF_BIAS - .045

        _GLCOLOR3F 1.00, .98, .72
        _GLBEGIN _GL_QUADS
        _GLVERTEX3F view0X, y0a, view0Z
        _GLVERTEX3F view1X, y1a, view1Z
        _GLVERTEX3F view2X, y1a, view2Z
        _GLVERTEX3F view3X, y0a, view3Z
        _GLEND

        _GLCOLOR3F .86, .78, .42
        _GLBEGIN _GL_LINES
        _GLVERTEX3F view0X, y0a - .18, view0Z
        _GLVERTEX3F view2X, y0a - .18, view2Z
        _GLVERTEX3F view3X, y0a - .28, view3Z
        _GLVERTEX3F view1X, y1a - .28, view1Z
        _GLEND

        half0Val = trackPath(pointIndex).halfWidth * .62
        half1Val = trackPath(nextIndex).halfWidth * .62
        p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * half0Val
        p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * half0Val
        p1X = trackPath(nextIndex).x + trackPath(nextIndex).nx * half1Val
        p1Z = trackPath(nextIndex).z + trackPath(nextIndex).nz * half1Val
        p2X = trackPath(nextIndex).x - trackPath(nextIndex).nx * half1Val
        p2Z = trackPath(nextIndex).z - trackPath(nextIndex).nz * half1Val
        p3X = trackPath(pointIndex).x - trackPath(pointIndex).nx * half0Val
        p3Z = trackPath(pointIndex).z - trackPath(pointIndex).nz * half0Val
        WorldToView p0X, p0Z, view0X, view0Z
        WorldToView p1X, p1Z, view1X, view1Z
        WorldToView p2X, p2Z, view2X, view2Z
        WorldToView p3X, p3Z, view3X, view3Z
        y0a = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + .075
        y1a = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + .075

        _GLCOLOR3F .58, .51, .25
        _GLBEGIN _GL_QUADS
        _GLVERTEX3F view0X, y0a, view0Z
        _GLVERTEX3F view1X, y1a, view1Z
        _GLVERTEX3F view2X, y1a, view2Z
        _GLVERTEX3F view3X, y0a, view3Z
        _GLEND
    END IF

    IF (slotVal MOD TUNNEL_VENT_STEP) = (TUNNEL_VENT_STEP \ 2) THEN
        half0Val = 2.05
        half1Val = 2.05
        p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * half0Val
        p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * half0Val
        p1X = trackPath(nextIndex).x + trackPath(nextIndex).nx * half1Val
        p1Z = trackPath(nextIndex).z + trackPath(nextIndex).nz * half1Val
        p2X = trackPath(nextIndex).x - trackPath(nextIndex).nx * half1Val
        p2Z = trackPath(nextIndex).z - trackPath(nextIndex).nz * half1Val
        p3X = trackPath(pointIndex).x - trackPath(pointIndex).nx * half0Val
        p3Z = trackPath(pointIndex).z - trackPath(pointIndex).nz * half0Val
        WorldToView p0X, p0Z, view0X, view0Z
        WorldToView p1X, p1Z, view1X, view1Z
        WorldToView p2X, p2Z, view2X, view2Z
        WorldToView p3X, p3Z, view3X, view3Z
        y0a = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + TUNNEL_WALL_H + TUNNEL_ROOF_BIAS - .030
        y1a = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + TUNNEL_WALL_H + TUNNEL_ROOF_BIAS - .030

        _GLCOLOR3F .045, .047, .050
        _GLBEGIN _GL_QUADS
        _GLVERTEX3F view0X, y0a, view0Z
        _GLVERTEX3F view1X, y1a, view1Z
        _GLVERTEX3F view2X, y1a, view2Z
        _GLVERTEX3F view3X, y0a, view3Z
        _GLEND
    END IF

    IF (slotVal MOD TUNNEL_PANEL_STEP) = 0 THEN
        _GLCOLOR3F .075, .078, .082
        FOR sideSlot = 0 TO 1
            IF sideSlot = 0 THEN
                sideSign = -1.0
            ELSE
                sideSign = 1.0
            END IF
            off0Val = trackPath(pointIndex).halfWidth + TUNNEL_SIDE_PAD - .035
            p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * off0Val * sideSign
            p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * off0Val * sideSign
            WorldToView p0X, p0Z, view0X, view0Z
            y0a = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS - TUNNEL_WALL_FOOT_SINK + .08
            y0b = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + TUNNEL_WALL_H - .15
            _GLBEGIN _GL_LINES
            _GLVERTEX3F view0X, y0a, view0Z
            _GLVERTEX3F view0X, y0b, view0Z
            _GLEND
        NEXT
    END IF

    IF (slotVal MOD TUNNEL_REFL_STEP) = 0 THEN
        _GLCOLOR3F .78, .70, .32
        FOR sideSlot = 0 TO 1
            IF sideSlot = 0 THEN
                sideSign = -1.0
            ELSE
                sideSign = 1.0
            END IF
            off0Val = trackPath(pointIndex).halfWidth + TUNNEL_SIDE_PAD - .075
            off1Val = trackPath(nextIndex).halfWidth + TUNNEL_SIDE_PAD - .075
            p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * off0Val * sideSign
            p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * off0Val * sideSign
            p1X = trackPath(nextIndex).x + trackPath(nextIndex).nx * off1Val * sideSign
            p1Z = trackPath(nextIndex).z + trackPath(nextIndex).nz * off1Val * sideSign
            WorldToView p0X, p0Z, view0X, view0Z
            WorldToView p1X, p1Z, view1X, view1Z
            y0a = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + .56
            y1a = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + .56
            y0b = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + .80
            y1b = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + .80
            _GLBEGIN _GL_QUADS
            _GLVERTEX3F view0X, y0a, view0Z
            _GLVERTEX3F view1X, y1a, view1Z
            _GLVERTEX3F view1X, y1b, view1Z
            _GLVERTEX3F view0X, y0b, view0Z
            _GLEND
        NEXT
    END IF

    IF slotVal > 3 AND (slotVal MOD TUNNEL_SOS_STEP) = 0 THEN
        IF ((slotVal \ TUNNEL_SOS_STEP) MOD 2) = 0 THEN
            sideSign = 1.0
        ELSE
            sideSign = -1.0
        END IF
        off0Val = trackPath(pointIndex).halfWidth + TUNNEL_SIDE_PAD - .065
        off1Val = trackPath(nextIndex).halfWidth + TUNNEL_SIDE_PAD - .065
        p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * off0Val * sideSign
        p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * off0Val * sideSign
        p1X = trackPath(nextIndex).x + trackPath(nextIndex).nx * off1Val * sideSign
        p1Z = trackPath(nextIndex).z + trackPath(nextIndex).nz * off1Val * sideSign
        WorldToView p0X, p0Z, view0X, view0Z
        WorldToView p1X, p1Z, view1X, view1Z
        y0a = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + 1.05
        y1a = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + 1.05
        y0b = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + 2.55
        y1b = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS + 2.55

        _GLBEGIN _GL_QUADS
        _GLCOLOR3F .10, .42, .22
        _GLVERTEX3F view0X, y0a, view0Z
        _GLVERTEX3F view1X, y1a, view1Z
        _GLVERTEX3F view1X, y1b, view1Z
        _GLVERTEX3F view0X, y0b, view0Z
        _GLCOLOR3F .92, .96, .82
        _GLVERTEX3F view0X, y0a + .67, view0Z
        _GLVERTEX3F view1X, y1a + .67, view1Z
        _GLVERTEX3F view1X, y1a + .87, view1Z
        _GLVERTEX3F view0X, y0a + .87, view0Z
        _GLEND
    END IF

    IF slotVal > 4 AND (slotVal MOD TUNNEL_SIGN_STEP) = 0 THEN
        half0Val = 3.15
        p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * half0Val
        p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * half0Val
        p1X = trackPath(pointIndex).x - trackPath(pointIndex).nx * half0Val
        p1Z = trackPath(pointIndex).z - trackPath(pointIndex).nz * half0Val
        WorldToView p0X, p0Z, view0X, view0Z
        WorldToView p1X, p1Z, view1X, view1Z
        yBot = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + TUNNEL_WALL_H - 1.62
        yTop = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS + TUNNEL_WALL_H - .72

        _GLCOLOR3F .055, .42, .30
        _GLBEGIN _GL_QUADS
        _GLVERTEX3F view0X, yBot, view0Z
        _GLVERTEX3F view1X, yBot, view1Z
        _GLVERTEX3F view1X, yTop, view1Z
        _GLVERTEX3F view0X, yTop, view0Z
        _GLEND

        half0Val = 1.55
        half1Val = .55
        p0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * half0Val
        p0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * half0Val
        p1X = trackPath(pointIndex).x - trackPath(pointIndex).nx * half0Val
        p1Z = trackPath(pointIndex).z - trackPath(pointIndex).nz * half0Val
        p2X = trackPath(pointIndex).x - trackPath(pointIndex).nx * half1Val
        p2Z = trackPath(pointIndex).z - trackPath(pointIndex).nz * half1Val
        p3X = trackPath(pointIndex).x + trackPath(pointIndex).nx * half1Val
        p3Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * half1Val
        WorldToView p0X, p0Z, view0X, view0Z
        WorldToView p1X, p1Z, view1X, view1Z
        WorldToView p2X, p2Z, view2X, view2Z
        WorldToView p3X, p3Z, view3X, view3Z
        _GLCOLOR3F .92, .98, .88
        _GLBEGIN _GL_QUADS
        _GLVERTEX3F view0X, yBot + .34, view0Z
        _GLVERTEX3F view1X, yBot + .34, view1Z
        _GLVERTEX3F view2X, yBot + .56, view2Z
        _GLVERTEX3F view3X, yBot + .56, view3Z
        _GLEND
    END IF
END SUB



' Sub DrawTunnelPortalAt: nakresli jen betonovy ram vstupu do prurazu.
' Skalni hmota uz neni fake celo portalu; kresli ji DrawTunnelTerrain.

SUB DrawTunnelPortalAt (pointIndex AS LONG)
    DIM edgeVal AS SINGLE
    DIM outerVal AS SINGLE
    DIM leftInX AS SINGLE
    DIM leftInZ AS SINGLE
    DIM leftOutX AS SINGLE
    DIM leftOutZ AS SINGLE
    DIM rightInX AS SINGLE
    DIM rightInZ AS SINGLE
    DIM rightOutX AS SINGLE
    DIM rightOutZ AS SINGLE
    DIM viewLIX AS SINGLE
    DIM viewLIZ AS SINGLE
    DIM viewLOX AS SINGLE
    DIM viewLOZ AS SINGLE
    DIM viewRIX AS SINGLE
    DIM viewRIZ AS SINGLE
    DIM viewROX AS SINGLE
    DIM viewROZ AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM floorY AS SINGLE
    DIM roofY AS SINGLE
    DIM topY AS SINGLE
    DIM rockOuter AS SINGLE
    DIM rockTopY AS SINGLE
    DIM rockLOX AS SINGLE
    DIM rockLOZ AS SINGLE
    DIM rockROX AS SINGLE
    DIM rockROZ AS SINGLE
    DIM viewRockLOX AS SINGLE
    DIM viewRockLOZ AS SINGLE
    DIM viewRockROX AS SINGLE
    DIM viewRockROZ AS SINGLE

    IF pointIndex < 0 OR pointIndex >= trackCount THEN EXIT SUB

    WorldToLocal trackPath(pointIndex).x, trackPath(pointIndex).z, localX, forwardVal
    IF forwardVal < -24.0 OR forwardVal > ROAD_DRAW_FORWARD THEN EXIT SUB
    IF ABS(localX) > ROAD_DRAW_SIDE_LIMIT THEN EXIT SUB

    edgeVal = trackPath(pointIndex).halfWidth + TUNNEL_SIDE_PAD
    outerVal = edgeVal + TUNNEL_PORTAL_SIDE_W
    rockOuter = edgeVal + TUNNEL_PORTAL_ROCK_SIDE

    leftInX = trackPath(pointIndex).x + trackPath(pointIndex).nx * edgeVal
    leftInZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * edgeVal
    leftOutX = trackPath(pointIndex).x + trackPath(pointIndex).nx * outerVal
    leftOutZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * outerVal

    rightInX = trackPath(pointIndex).x - trackPath(pointIndex).nx * edgeVal
    rightInZ = trackPath(pointIndex).z - trackPath(pointIndex).nz * edgeVal
    rightOutX = trackPath(pointIndex).x - trackPath(pointIndex).nx * outerVal
    rightOutZ = trackPath(pointIndex).z - trackPath(pointIndex).nz * outerVal
    rockLOX = trackPath(pointIndex).x + trackPath(pointIndex).nx * rockOuter
    rockLOZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * rockOuter
    rockROX = trackPath(pointIndex).x - trackPath(pointIndex).nx * rockOuter
    rockROZ = trackPath(pointIndex).z - trackPath(pointIndex).nz * rockOuter

    WorldToView leftInX, leftInZ, viewLIX, viewLIZ
    WorldToView leftOutX, leftOutZ, viewLOX, viewLOZ
    WorldToView rightInX, rightInZ, viewRIX, viewRIZ
    WorldToView rightOutX, rightOutZ, viewROX, viewROZ
    WorldToView rockLOX, rockLOZ, viewRockLOX, viewRockLOZ
    WorldToView rockROX, rockROZ, viewRockROX, viewRockROZ

    floorY = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS - TUNNEL_WALL_FOOT_SINK
    roofY = floorY + TUNNEL_WALL_H
    topY = roofY + TUNNEL_PORTAL_BEAM_H
    rockTopY = roofY + TUNNEL_PORTAL_ROCK_TOP

    _GLBEGIN _GL_QUADS

    _GLCOLOR3F .27, .27, .28

    ' Levy sloup portalu.
    _GLVERTEX3F viewLIX, floorY, viewLIZ
    _GLVERTEX3F viewLOX, floorY, viewLOZ
    _GLVERTEX3F viewLOX, topY, viewLOZ
    _GLVERTEX3F viewLIX, topY, viewLIZ

    ' Pravy sloup portalu.
    _GLVERTEX3F viewROX, floorY, viewROZ
    _GLVERTEX3F viewRIX, floorY, viewRIZ
    _GLVERTEX3F viewRIX, topY, viewRIZ
    _GLVERTEX3F viewROX, topY, viewROZ

    ' Horni pricnik portalu.
    _GLCOLOR3F .31, .31, .32
    _GLVERTEX3F viewLOX, roofY - .10, viewLOZ
    _GLVERTEX3F viewROX, roofY - .10, viewROZ
    _GLVERTEX3F viewROX, topY, viewROZ
    _GLVERTEX3F viewLOX, topY, viewLOZ

    _GLEND
END SUB



' Sub DrawRoadSupports: kresli betonove podpory pod vyvysenou silnici.

SUB DrawRoadSupports
    DIM relIndex AS LONG
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM midX AS SINGLE
    DIM midZ AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM sideDir AS LONG
    DIM outer0X AS SINGLE
    DIM outer0Z AS SINGLE
    DIM outer1X AS SINGLE
    DIM outer1Z AS SINGLE
    DIM inner0X AS SINGLE
    DIM inner0Z AS SINGLE
    DIM inner1X AS SINGLE
    DIM inner1Z AS SINGLE
    DIM vx0 AS SINGLE
    DIM vz0 AS SINGLE
    DIM vx1 AS SINGLE
    DIM vz1 AS SINGLE
    DIM vx2 AS SINGLE
    DIM vz2 AS SINGLE
    DIM vx3 AS SINGLE
    DIM vz3 AS SINGLE
    DIM topY0 AS SINGLE
    DIM topY1 AS SINGLE
    DIM botY0 AS SINGLE
    DIM botY1 AS SINGLE
    DIM edgeRaise0 AS SINGLE
    DIM edgeRaise1 AS SINGLE
    DIM edgeOff0 AS SINGLE
    DIM edgeOff1 AS SINGLE
    DIM curbW AS SINGLE

    curbW = .34
    _GLDISABLE _GL_TEXTURE_2D

    FOR relIndex = -ROAD_SEG_BACK TO ROAD_SEG_FRONT
        pointIndex = gNearestIndex + relIndex
        DO WHILE pointIndex < 0
            pointIndex = pointIndex + trackCount
        LOOP
        DO WHILE pointIndex >= trackCount
            pointIndex = pointIndex - trackCount
        LOOP

        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        midX = (trackPath(pointIndex).x + trackPath(nextIndex).x) * .5
        midZ = (trackPath(pointIndex).z + trackPath(nextIndex).z) * .5
        WorldToLocal midX, midZ, localX, forwardVal

        IF forwardVal > -8.0 AND forwardVal < ROAD_DRAW_FORWARD AND ABS(localX) < ROAD_DRAW_SIDE_LIMIT THEN
            topY0 = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS - .02
            topY1 = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS - .02
            botY0 = trackPath(pointIndex).groundY - gCarWorldY - SUPPORT_BASE_SINK
            botY1 = trackPath(nextIndex).groundY - gCarWorldY - SUPPORT_BASE_SINK
            edgeRaise0 = topY0 - botY0
            edgeRaise1 = topY1 - botY1

            IF edgeRaise0 > SUPPORT_MIN_HEIGHT OR edgeRaise1 > SUPPORT_MIN_HEIGHT THEN
                FOR sideDir = -1 TO 1 STEP 2
                    edgeOff0 = trackPath(pointIndex).halfWidth + curbW
                    edgeOff1 = trackPath(nextIndex).halfWidth + curbW

                    outer0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * edgeOff0 * sideDir
                    outer0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * edgeOff0 * sideDir
                    outer1X = trackPath(nextIndex).x + trackPath(nextIndex).nx * edgeOff1 * sideDir
                    outer1Z = trackPath(nextIndex).z + trackPath(nextIndex).nz * edgeOff1 * sideDir

                    inner0X = outer0X - trackPath(pointIndex).nx * SUPPORT_WALL_THICK * sideDir
                    inner0Z = outer0Z - trackPath(pointIndex).nz * SUPPORT_WALL_THICK * sideDir
                    inner1X = outer1X - trackPath(nextIndex).nx * SUPPORT_WALL_THICK * sideDir
                    inner1Z = outer1Z - trackPath(nextIndex).nz * SUPPORT_WALL_THICK * sideDir

                    WorldToView outer0X, outer0Z, vx0, vz0
                    WorldToView outer1X, outer1Z, vx1, vz1
                    WorldToView inner1X, inner1Z, vx2, vz2
                    WorldToView inner0X, inner0Z, vx3, vz3

                    _GLCOLOR3F .52, .52, .54
                    _GLBEGIN _GL_QUADS
                    _GLVERTEX3F vx0, botY0, vz0
                    _GLVERTEX3F vx1, botY1, vz1
                    _GLVERTEX3F vx1, topY1, vz1
                    _GLVERTEX3F vx0, topY0, vz0
                    _GLEND

                    _GLCOLOR3F .60, .60, .62
                    _GLBEGIN _GL_QUADS
                    _GLVERTEX3F vx0, topY0, vz0
                    _GLVERTEX3F vx1, topY1, vz1
                    _GLVERTEX3F vx2, topY1, vz2
                    _GLVERTEX3F vx3, topY0, vz3
                    _GLEND
                NEXT
            END IF
        END IF
    NEXT
END SUB



' Sub DrawStartGate: kresli startovni branu s dostatecnou vyskou nad trati.

SUB DrawStartGate
    DIM pointIndex AS LONG
    DIM leftWorldX AS SINGLE
    DIM leftWorldZ AS SINGLE
    DIM rightWorldX AS SINGLE
    DIM rightWorldZ AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM lvx AS SINGLE
    DIM lvz AS SINGLE
    DIM rvx AS SINGLE
    DIM rvz AS SINGLE
    DIM baseY AS SINGLE
    DIM topY AS SINGLE
    DIM beamY0 AS SINGLE
    DIM beamY1 AS SINGLE
    DIM panelY0 AS SINGLE
    DIM panelY1 AS SINGLE
    DIM postOff AS SINGLE
    DIM roadY AS SINGLE
    DIM groundY AS SINGLE
    DIM clearY AS SINGLE

    pointIndex = 0
    postOff = trackPath(pointIndex).halfWidth + START_GATE_SIDE_PAD
    leftWorldX = trackPath(pointIndex).x + trackPath(pointIndex).nx * postOff
    leftWorldZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * postOff
    rightWorldX = trackPath(pointIndex).x - trackPath(pointIndex).nx * postOff
    rightWorldZ = trackPath(pointIndex).z - trackPath(pointIndex).nz * postOff

    WorldToLocal trackPath(pointIndex).x, trackPath(pointIndex).z, localX, forwardVal
    IF forwardVal < -20.0 OR forwardVal > 260.0 THEN EXIT SUB

    WorldToView leftWorldX, leftWorldZ, lvx, lvz
    WorldToView rightWorldX, rightWorldZ, rvx, rvz

    GetGroundHeightAtWorld trackPath(pointIndex).x, trackPath(pointIndex).z, groundY
    GetRoadHeightAtWorld trackPath(pointIndex).x, trackPath(pointIndex).z, roadY
    baseY = groundY - gCarWorldY
    clearY = roadY - gCarWorldY + 5.6
    topY = baseY + START_GATE_POST_HEIGHT
    beamY0 = topY - START_GATE_CROSS_H
    IF beamY0 < clearY THEN
        beamY0 = clearY
        topY = beamY0 + START_GATE_CROSS_H
    END IF
    beamY1 = topY
    panelY0 = beamY0 + .14
    panelY1 = beamY1 - .14

    _GLDISABLE _GL_TEXTURE_2D
    _GLCOLOR3F .90, .90, .92
    _GLBEGIN _GL_QUADS
    _GLVERTEX3F lvx - START_GATE_POST_HALF_W, baseY, lvz
    _GLVERTEX3F lvx + START_GATE_POST_HALF_W, baseY, lvz
    _GLVERTEX3F lvx + START_GATE_POST_HALF_W, topY, lvz
    _GLVERTEX3F lvx - START_GATE_POST_HALF_W, topY, lvz
    _GLVERTEX3F rvx - START_GATE_POST_HALF_W, baseY, rvz
    _GLVERTEX3F rvx + START_GATE_POST_HALF_W, baseY, rvz
    _GLVERTEX3F rvx + START_GATE_POST_HALF_W, topY, rvz
    _GLVERTEX3F rvx - START_GATE_POST_HALF_W, topY, rvz
    _GLEND

    _GLCOLOR3F .95, .95, .97
    _GLBEGIN _GL_QUADS
    _GLVERTEX3F lvx - .15, beamY0, lvz
    _GLVERTEX3F rvx + .15, beamY0, rvz
    _GLVERTEX3F rvx + .15, beamY1, rvz
    _GLVERTEX3F lvx - .15, beamY1, lvz
    _GLEND

    _GLCOLOR3F .84, .08, .06
    _GLBEGIN _GL_QUADS
    _GLVERTEX3F lvx + .35, panelY0, lvz
    _GLVERTEX3F rvx - .35, panelY0, rvz
    _GLVERTEX3F rvx - .35, panelY1, rvz
    _GLVERTEX3F lvx + .35, panelY1, lvz
    _GLEND

    _GLCOLOR3F 1, 1, 1
    _GLBEGIN _GL_LINES
    _GLVERTEX3F lvx + 1.0, panelY1 - .16, lvz
    _GLVERTEX3F rvx - 1.0, panelY1 - .16, rvz
    _GLVERTEX3F lvx + 1.0, panelY0 + .18, lvz
    _GLVERTEX3F rvx - 1.0, panelY0 + .18, rvz
    _GLVERTEX3F lvx + 1.0, (panelY0 + panelY1) * .5, lvz
    _GLVERTEX3F rvx - 1.0, (panelY0 + panelY1) * .5, rvz
    _GLEND
END SUB



' Sub DrawBridgeParts: kresli mostovku, mostni boky a mostni pilire.

SUB DrawBridgeParts
    DIM relIndex AS LONG
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM onBridge AS _BYTE
    DIM sideVal AS LONG
    DIM offVal AS SINGLE
    DIM left0X AS SINGLE
    DIM left0Z AS SINGLE
    DIM right0X AS SINGLE
    DIM right0Z AS SINGLE
    DIM left1X AS SINGLE
    DIM left1Z AS SINGLE
    DIM right1X AS SINGLE
    DIM right1Z AS SINGLE
    DIM vx0 AS SINGLE
    DIM vz0 AS SINGLE
    DIM vx1 AS SINGLE
    DIM vz1 AS SINGLE
    DIM vx2 AS SINGLE
    DIM vz2 AS SINGLE
    DIM vx3 AS SINGLE
    DIM vz3 AS SINGLE
    DIM railX0 AS SINGLE
    DIM railZ0 AS SINGLE
    DIM railX1 AS SINGLE
    DIM railZ1 AS SINGLE
    DIM rvx0 AS SINGLE
    DIM rvz0 AS SINGLE
    DIM rvx1 AS SINGLE
    DIM rvz1 AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM deckTopY0 AS SINGLE
    DIM deckTopY1 AS SINGLE
    DIM deckBotY0 AS SINGLE
    DIM deckBotY1 AS SINGLE
    DIM railBaseY0 AS SINGLE
    DIM railBaseY1 AS SINGLE
    DIM railTopY0 AS SINGLE
    DIM railTopY1 AS SINGLE
    DIM pillarLow AS SINGLE
    DIM pillarHigh AS SINGLE
    DIM midX AS SINGLE
    DIM midZ AS SINGLE

    _GLDISABLE _GL_TEXTURE_2D

    FOR relIndex = -ROAD_SEG_BACK TO ROAD_SEG_FRONT
        pointIndex = gNearestIndex + relIndex
        DO WHILE pointIndex < 0
            pointIndex = pointIndex + trackCount
        LOOP
        DO WHILE pointIndex >= trackCount
            pointIndex = pointIndex - trackCount
        LOOP

        onBridge = 0
        IF trackPath(pointIndex).bridgeMode = ROAD_BRIDGE THEN onBridge = -1

        IF onBridge THEN
            nextIndex = pointIndex + 1
            IF nextIndex >= trackCount THEN nextIndex = 0

            midX = (trackPath(pointIndex).x + trackPath(nextIndex).x) * .5
            midZ = (trackPath(pointIndex).z + trackPath(nextIndex).z) * .5
            WorldToLocal midX, midZ, localX, forwardVal

            IF forwardVal > -8.0 AND forwardVal < 560.0 AND ABS(localX) < 270.0 THEN
                offVal = trackPath(pointIndex).halfWidth + BRIDGE_DECK_SIDE_PAD
                left0X = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal
                left0Z = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal
                right0X = trackPath(pointIndex).x - trackPath(pointIndex).nx * offVal
                right0Z = trackPath(pointIndex).z - trackPath(pointIndex).nz * offVal

                offVal = trackPath(nextIndex).halfWidth + BRIDGE_DECK_SIDE_PAD
                left1X = trackPath(nextIndex).x + trackPath(nextIndex).nx * offVal
                left1Z = trackPath(nextIndex).z + trackPath(nextIndex).nz * offVal
                right1X = trackPath(nextIndex).x - trackPath(nextIndex).nx * offVal
                right1Z = trackPath(nextIndex).z - trackPath(nextIndex).nz * offVal

                WorldToView left0X, left0Z, vx0, vz0
                WorldToView right0X, right0Z, vx1, vz1
                WorldToView right1X, right1Z, vx2, vz2
                WorldToView left1X, left1Z, vx3, vz3

                deckTopY0 = trackPath(pointIndex).y - gCarWorldY - .05
                deckTopY1 = trackPath(nextIndex).y - gCarWorldY - .05
                deckBotY0 = deckTopY0 - BRIDGE_DECK_THICKNESS
                deckBotY1 = deckTopY1 - BRIDGE_DECK_THICKNESS

                ' Concrete underside: hides the road texture from below and gives
                ' the overpass real thickness.
                _GLCOLOR3F .35, .35, .33
                _GLBEGIN _GL_QUADS
                _GLVERTEX3F vx0, deckBotY0, vz0
                _GLVERTEX3F vx1, deckBotY0, vz1
                _GLVERTEX3F vx2, deckBotY1, vz2
                _GLVERTEX3F vx3, deckBotY1, vz3
                _GLEND

                ' Left side face of deck.
                _GLCOLOR3F .31, .31, .30
                _GLBEGIN _GL_QUADS
                _GLVERTEX3F vx0, deckBotY0, vz0
                _GLVERTEX3F vx3, deckBotY1, vz3
                _GLVERTEX3F vx3, deckTopY1, vz3
                _GLVERTEX3F vx0, deckTopY0, vz0
                _GLEND

                ' Right side face of deck.
                _GLBEGIN _GL_QUADS
                _GLVERTEX3F vx1, deckBotY0, vz1
                _GLVERTEX3F vx2, deckBotY1, vz2
                _GLVERTEX3F vx2, deckTopY1, vz2
                _GLVERTEX3F vx1, deckTopY0, vz1
                _GLEND

                railBaseY0 = trackPath(pointIndex).y - gCarWorldY + .38
                railBaseY1 = trackPath(nextIndex).y - gCarWorldY + .38
                railTopY0 = trackPath(pointIndex).y - gCarWorldY + 1.55
                railTopY1 = trackPath(nextIndex).y - gCarWorldY + 1.55

                _GLCOLOR3F .42, .42, .40

                FOR sideVal = -1 TO 1 STEP 2
                    offVal = trackPath(pointIndex).halfWidth + .78
                    railX0 = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sideVal
                    railZ0 = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sideVal
                    offVal = trackPath(nextIndex).halfWidth + .78
                    railX1 = trackPath(nextIndex).x + trackPath(nextIndex).nx * offVal * sideVal
                    railZ1 = trackPath(nextIndex).z + trackPath(nextIndex).nz * offVal * sideVal

                    WorldToView railX0, railZ0, rvx0, rvz0
                    WorldToView railX1, railZ1, rvx1, rvz1

                    _GLBEGIN _GL_QUADS
                    _GLVERTEX3F rvx0, railBaseY0, rvz0
                    _GLVERTEX3F rvx1, railBaseY1, rvz1
                    _GLVERTEX3F rvx1, railTopY1, rvz1
                    _GLVERTEX3F rvx0, railTopY0, rvz0
                    _GLEND

                    IF pointIndex MOD 7 = 0 THEN
                        pillarLow = trackPath(pointIndex).groundY - gCarWorldY - BRIDGE_PILLAR_GROUND_BIAS
                        pillarHigh = deckBotY0 + .08

                        ' Bridge supports go down to the ground profile, not to a
                        ' fixed magic depth.  This prevents floating supports on
                        ' high or raised bridge sections.
                        _GLCOLOR3F .34, .34, .34
                        _GLBEGIN _GL_QUADS
                        _GLVERTEX3F rvx0 - .35, pillarLow, rvz0
                        _GLVERTEX3F rvx0 + .35, pillarLow, rvz0
                        _GLVERTEX3F rvx0 + .35, pillarHigh, rvz0
                        _GLVERTEX3F rvx0 - .35, pillarHigh, rvz0
                        _GLEND
                        _GLCOLOR3F .42, .42, .40
                    END IF
                NEXT
            END IF
        END IF
    NEXT
END SUB



' Sub DrawPitArea: kresli depo / pit budovy u startovni casti.

SUB DrawPitArea
    DIM relIndex AS LONG
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM midX AS SINGLE
    DIM midZ AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM sideCenter AS SINGLE
    DIM laneHalf AS SINGLE
    DIM pitDepth AS SINGLE
    DIM l0x AS SINGLE
    DIM l0z AS SINGLE
    DIM r0x AS SINGLE
    DIM r0z AS SINGLE
    DIM l1x AS SINGLE
    DIM l1z AS SINGLE
    DIM r1x AS SINGLE
    DIM r1z AS SINGLE
    DIM vx0 AS SINGLE
    DIM vz0 AS SINGLE
    DIM vx1 AS SINGLE
    DIM vz1 AS SINGLE
    DIM vx2 AS SINGLE
    DIM vz2 AS SINGLE
    DIM vx3 AS SINGLE
    DIM vz3 AS SINGLE
    DIM py0 AS SINGLE
    DIM py1 AS SINGLE
    DIM tex0 AS SINGLE
    DIM tex1 AS SINGLE
    DIM boxIndex AS LONG
    DIM baseIndex AS LONG
    DIM boxX AS SINGLE
    DIM boxZ AS SINGLE
    DIM boxVX AS SINGLE
    DIM boxVZ AS SINGLE
    DIM boxY0 AS SINGLE
    DIM boxY1 AS SINGLE
    DIM boxW AS SINGLE
    DIM pitNearOK AS _BYTE

    sideCenter = trackPath(0).halfWidth + 6.8
    laneHalf = 1.7
    pitDepth = 4.2

    _GLENABLE _GL_TEXTURE_2D
    _GLBINDTEXTURE _GL_TEXTURE_2D, tex(TEX_ROAD).glId
    _GLCOLOR3F .96, .96, .96

    FOR relIndex = 0 TO 34
        pointIndex = relIndex
        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN EXIT FOR

        midX = (trackPath(pointIndex).x + trackPath(nextIndex).x) * .5
        midZ = (trackPath(pointIndex).z + trackPath(nextIndex).z) * .5
        WorldToLocal midX, midZ, localX, forwardVal

        IF forwardVal > -18.0 AND forwardVal < ROAD_DRAW_FORWARD AND ABS(localX) < ROAD_DRAW_SIDE_LIMIT THEN
            l0x = trackPath(pointIndex).x - trackPath(pointIndex).nx * (sideCenter - laneHalf)
            l0z = trackPath(pointIndex).z - trackPath(pointIndex).nz * (sideCenter - laneHalf)
            r0x = trackPath(pointIndex).x - trackPath(pointIndex).nx * (sideCenter + laneHalf)
            r0z = trackPath(pointIndex).z - trackPath(pointIndex).nz * (sideCenter + laneHalf)
            l1x = trackPath(nextIndex).x - trackPath(nextIndex).nx * (sideCenter - laneHalf)
            l1z = trackPath(nextIndex).z - trackPath(nextIndex).nz * (sideCenter - laneHalf)
            r1x = trackPath(nextIndex).x - trackPath(nextIndex).nx * (sideCenter + laneHalf)
            r1z = trackPath(nextIndex).z - trackPath(nextIndex).nz * (sideCenter + laneHalf)

            WorldToView l0x, l0z, vx0, vz0
            WorldToView r0x, r0z, vx1, vz1
            WorldToView r1x, r1z, vx2, vz2
            WorldToView l1x, l1z, vx3, vz3
            py0 = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS - .01
            py1 = trackPath(nextIndex).y - gCarWorldY + ROAD_Y_BIAS - .01
            tex0 = trackPath(pointIndex).distVal * .12
            tex1 = trackPath(nextIndex).distVal * .12

            pitNearOK = -1
            IF vz0 >= 3.2 THEN pitNearOK = 0
            IF vz1 >= 3.2 THEN pitNearOK = 0
            IF vz2 >= 3.2 THEN pitNearOK = 0
            IF vz3 >= 3.2 THEN pitNearOK = 0
            IF vz0 < -950.0 THEN pitNearOK = 0
            IF vz1 < -950.0 THEN pitNearOK = 0
            IF vz2 < -950.0 THEN pitNearOK = 0
            IF vz3 < -950.0 THEN pitNearOK = 0

            IF pitNearOK THEN
                _GLBEGIN _GL_QUADS
                _GLTEXCOORD2F 0, tex0
                _GLVERTEX3F vx0, py0, vz0
                _GLTEXCOORD2F 1, tex0
                _GLVERTEX3F vx1, py0, vz1
                _GLTEXCOORD2F 1, tex1
                _GLVERTEX3F vx2, py1, vz2
                _GLTEXCOORD2F 0, tex1
                _GLVERTEX3F vx3, py1, vz3
                _GLEND
            END IF
        END IF
    NEXT

    _GLDISABLE _GL_TEXTURE_2D
    _GLCOLOR3F .76, .76, .78
    FOR boxIndex = 0 TO 5
        baseIndex = 4 + boxIndex * 5
        IF baseIndex < trackCount THEN
            boxX = trackPath(baseIndex).x - trackPath(baseIndex).nx * (sideCenter + pitDepth)
            boxZ = trackPath(baseIndex).z - trackPath(baseIndex).nz * (sideCenter + pitDepth)
            WorldToLocal boxX, boxZ, localX, forwardVal
            IF forwardVal > 10.0 AND forwardVal < 340.0 AND ABS(localX) < 250.0 THEN
                WorldToView boxX, boxZ, boxVX, boxVZ
                IF boxVZ < 3.2 THEN
                    boxY0 = trackPath(baseIndex).y - gCarWorldY + .02
                    boxY1 = boxY0 + 4.8
                    boxW = 5.6
                    _GLBEGIN _GL_QUADS
                    _GLVERTEX3F boxVX - boxW, boxY0, boxVZ
                    _GLVERTEX3F boxVX + boxW, boxY0, boxVZ
                    _GLVERTEX3F boxVX + boxW, boxY1, boxVZ
                    _GLVERTEX3F boxVX - boxW, boxY1, boxVZ
                    _GLEND
                    _GLCOLOR3F .20, .22, .26
                    _GLBEGIN _GL_QUADS
                    _GLVERTEX3F boxVX - boxW - .6, boxY1, boxVZ
                    _GLVERTEX3F boxVX + boxW + .6, boxY1, boxVZ
                    _GLVERTEX3F boxVX + boxW + .6, boxY1 + .55, boxVZ
                    _GLVERTEX3F boxVX - boxW - .6, boxY1 + .55, boxVZ
                    _GLEND

                    _GLCOLOR3F .64, .66, .70
                    _GLBEGIN _GL_QUADS
                    _GLVERTEX3F boxVX - boxW * .58, boxY0 + 1.1, boxVZ
                    _GLVERTEX3F boxVX + boxW * .58, boxY0 + 1.1, boxVZ
                    _GLVERTEX3F boxVX + boxW * .58, boxY0 + 3.9, boxVZ
                    _GLVERTEX3F boxVX - boxW * .58, boxY0 + 3.9, boxVZ
                    _GLEND
                    _GLCOLOR3F .76, .76, .78
                END IF
            END IF
        END IF
    NEXT
END SUB





' Sub InitParking: najde a vytvori parkoviste na vhodnych travnatych plochach.

SUB InitParking
    DIM lotIndex AS LONG
    DIM slotIndex AS LONG
    DIM pointIndex AS LONG
    DIM sideTry AS LONG
    DIM sideMul AS SINGLE
    DIM cxVal AS SINGLE
    DIM czVal AS SINGLE
    DIM okVal AS _BYTE
    DIM lotY AS SINGLE
    DIM reliefVal AS SINGLE
    DIM bestRelief AS SINGLE
    DIM bestFound AS _BYTE
    DIM searchStep AS LONG
    DIM dirX AS SINGLE
    DIM dirZ AS SINGLE
    DIM centerOff AS SINGLE
    DIM candFaceX AS SINGLE
    DIM candFaceZ AS SINGLE
    DIM candTrackX AS SINGLE
    DIM candTrackZ AS SINGLE
    DIM candRef AS LONG
    DIM spanOK AS _BYTE
    DIM prevLot AS LONG
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM distVal AS SINGLE
    DIM trackGap AS LONG

    FOR lotIndex = 0 TO MAX_PARK_AREAS - 1
        parkArea(lotIndex).active = 0
        parkArea(lotIndex).halfLen = PARKING_HALF_LEN
        parkArea(lotIndex).halfWid = PARKING_HALF_WID
        parkArea(lotIndex).rows = PARKING_ROWS
        parkArea(lotIndex).cols = PARKING_COLS
        parkArea(lotIndex).refIndex = 0
        parkArea(lotIndex).sideSign = 1
    NEXT

    FOR slotIndex = 0 TO MAX_PARK_VEH - 1
        parkVeh(slotIndex).active = 0
        parkVeh(slotIndex).areaIndex = -1
    NEXT

    IF trackCount < 8 THEN EXIT SUB

    searchStep = trackCount \ 44
    IF searchStep < 17 THEN searchStep = 17

    FOR lotIndex = 0 TO MAX_PARK_AREAS - 1
        bestRelief = 1E+30
        bestFound = 0

        FOR pointIndex = lotIndex * (searchStep \ 2) TO trackCount - 1 STEP searchStep
            dirX = trackPath(pointIndex).tx
            dirZ = trackPath(pointIndex).tz
            centerOff = trackPath(pointIndex).halfWidth + parkArea(lotIndex).halfWid + PARKING_CENTER_EXTRA

            FOR sideTry = 0 TO 1
                IF sideTry = 0 THEN
                    sideMul = -1
                ELSE
                    sideMul = 1
                END IF

                cxVal = trackPath(pointIndex).x + trackPath(pointIndex).nx * centerOff * sideMul + dirX * 8.0
                czVal = trackPath(pointIndex).z + trackPath(pointIndex).nz * centerOff * sideMul + dirZ * 8.0
                CheckParkingArea cxVal, czVal, dirX, dirZ, parkArea(lotIndex).halfLen, parkArea(lotIndex).halfWid, okVal, lotY, reliefVal

                IF okVal THEN
                    spanOK = -1
                    FOR prevLot = 0 TO lotIndex - 1
                        IF parkArea(prevLot).active THEN
                            dxVal = cxVal - parkArea(prevLot).centerX
                            dzVal = czVal - parkArea(prevLot).centerZ
                            distVal = SQR(dxVal * dxVal + dzVal * dzVal)
                            IF distVal < PARKING_MIN_SPAN THEN spanOK = 0
                            trackGap = ABS(pointIndex - parkArea(prevLot).refIndex)
                            IF trackGap > trackCount - trackGap THEN trackGap = trackCount - trackGap
                            IF trackGap < PARKING_MIN_TRACK_GAP THEN spanOK = 0
                        END IF
                    NEXT

                    IF spanOK THEN
                        IF reliefVal < bestRelief THEN
                            bestRelief = reliefVal
                            bestFound = -1
                            candFaceX = -trackPath(pointIndex).nx * sideMul
                            candFaceZ = -trackPath(pointIndex).nz * sideMul
                            candTrackX = trackPath(pointIndex).x
                            candTrackZ = trackPath(pointIndex).z
                            candRef = pointIndex
                            parkArea(lotIndex).centerX = cxVal
                            parkArea(lotIndex).centerZ = czVal
                            parkArea(lotIndex).centerY = lotY
                            parkArea(lotIndex).dirX = dirX
                            parkArea(lotIndex).dirZ = dirZ
                            parkArea(lotIndex).latX = -dirZ
                            parkArea(lotIndex).latZ = dirX
                            parkArea(lotIndex).faceX = candFaceX
                            parkArea(lotIndex).faceZ = candFaceZ
                            parkArea(lotIndex).trackX = candTrackX
                            parkArea(lotIndex).trackZ = candTrackZ
                            parkArea(lotIndex).refIndex = candRef
                            parkArea(lotIndex).sideSign = sideMul
                        END IF
                    END IF
                END IF
            NEXT
        NEXT

        IF bestFound THEN
            parkArea(lotIndex).active = -1
            SetupParkingVehicles lotIndex
        END IF
    NEXT
END SUB



' Sub CheckParkingArea: otestuje, zda je misto pro parkoviste dost rovne a daleko od trate.

SUB CheckParkingArea (cxVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, halfLen AS SINGLE, halfWid AS SINGLE, okVal AS _BYTE, lotY AS SINGLE, reliefVal AS SINGLE)
    DIM rowIndex AS LONG
    DIM colIndex AS LONG
    DIM pxVal AS SINGLE
    DIM pzVal AS SINGLE
    DIM latX AS SINGLE
    DIM latZ AS SINGLE
    DIM alongVal AS SINGLE
    DIM acrossVal AS SINGLE
    DIM sideDist AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM nearIndex AS LONG
    DIM groundYVal AS SINGLE
    DIM minGround AS SINGLE
    DIM maxGround AS SINGLE
    DIM blockVal AS _BYTE

    okVal = -1
    RockObjBlocked cxVal, czVal, dirX, dirZ, halfLen * 2, halfWid * 2, TUNNEL_ROCK_OBJECT_PAD, blockVal
    IF blockVal THEN okVal = 0: EXIT SUB

    latX = -dirZ
    latZ = dirX
    minGround = 1E+30
    maxGround = -1E+30

    FOR rowIndex = -2 TO 2
        acrossVal = halfWid * rowIndex / 2
        FOR colIndex = -3 TO 3
            alongVal = halfLen * colIndex / 3
            pxVal = cxVal + dirX * alongVal + latX * acrossVal
            pzVal = czVal + dirZ * alongVal + latZ * acrossVal
            FindNearestTrackXZ pxVal, pzVal, sideDist, halfVal, roadYVal, nearIndex
            IF ABS(sideDist) <= halfVal + PARKING_TRACK_CLEAR THEN okVal = 0
            GetGroundHeightAtWorld pxVal, pzVal, groundYVal
            IF groundYVal < minGround THEN minGround = groundYVal
            IF groundYVal > maxGround THEN maxGround = groundYVal
        NEXT
    NEXT

    reliefVal = maxGround - minGround
    lotY = minGround
    IF reliefVal > PARKING_MAX_RELIEF THEN okVal = 0
END SUB



' Sub SetupParkingVehicles: rozmisti auta a nakladaky na danem parkovisti.

SUB SetupParkingVehicles (lotIndex AS LONG)
    DIM lotPos AS LONG
    DIM rowSign AS SINGLE
    DIM alongVal AS SINGLE
    DIM acrossVal AS SINGLE
    DIM cxVal AS SINGLE
    DIM cyVal AS SINGLE
    DIM czVal AS SINGLE

    IF lotIndex < 0 OR lotIndex >= MAX_PARK_AREAS THEN EXIT SUB
    IF parkArea(lotIndex).active = 0 THEN EXIT SUB

    cyVal = parkArea(lotIndex).centerY + PARKING_SKIN_BIAS

    FOR rowSign = -1 TO 1 STEP 2
        FOR lotPos = 0 TO 3
            alongVal = -17.0 + lotPos * 10.6
            acrossVal = rowSign * 6.3
            cxVal = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * alongVal + parkArea(lotIndex).latX * acrossVal
            czVal = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * alongVal + parkArea(lotIndex).latZ * acrossVal
            AddParkVehicle lotIndex, cxVal, cyVal, czVal, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 4.7 + RND * .8, 2.0 + RND * .25, 1.08 + RND * .10, .54 + RND * .08, 2.4, 0, .22 + RND * .60, .22 + RND * .60, .22 + RND * .60
        NEXT
    NEXT

    FOR lotPos = 0 TO 1
        alongVal = -11.0 + lotPos * 22.0
        acrossVal = 0
        cxVal = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * alongVal + parkArea(lotIndex).latX * acrossVal
        czVal = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * alongVal + parkArea(lotIndex).latZ * acrossVal
        AddParkVehicle lotIndex, cxVal, cyVal, czVal, parkArea(lotIndex).faceX, parkArea(lotIndex).faceZ, 9.8, 3.2, 2.3, .92, 2.8, -1, .82, .62, .28
        AddParkVehicle lotIndex, cxVal - parkArea(lotIndex).dirX * 7.5, cyVal, czVal - parkArea(lotIndex).dirZ * 7.5, parkArea(lotIndex).faceX, parkArea(lotIndex).faceZ, 8.9, 3.0, 2.1, .85, 2.6, -1, .76, .78, .82
    NEXT
END SUB



' Sub AddParkVehicle: prida jedno vozidlo na parkoviste.

SUB AddParkVehicle (lotIndex AS LONG, cxVal AS SINGLE, cyVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, bodyH AS SINGLE, roofH AS SINGLE, cabLen AS SINGLE, truckVal AS _BYTE, bodyR AS SINGLE, bodyG AS SINGLE, bodyB AS SINGLE)
    DIM slotIndex AS LONG

    FOR slotIndex = 0 TO MAX_PARK_VEH - 1
        IF parkVeh(slotIndex).active = 0 THEN
            parkVeh(slotIndex).active = -1
            parkVeh(slotIndex).areaIndex = lotIndex
            parkVeh(slotIndex).x = cxVal
            parkVeh(slotIndex).y = cyVal
            parkVeh(slotIndex).z = czVal
            parkVeh(slotIndex).dirX = dirX
            parkVeh(slotIndex).dirZ = dirZ
            parkVeh(slotIndex).latX = -dirZ
            parkVeh(slotIndex).latZ = dirX
            parkVeh(slotIndex).lenVal = lenVal
            parkVeh(slotIndex).widVal = widVal
            parkVeh(slotIndex).bodyH = bodyH
            parkVeh(slotIndex).roofH = roofH
            parkVeh(slotIndex).cabLen = cabLen
            parkVeh(slotIndex).bodyR = bodyR
            parkVeh(slotIndex).bodyG = bodyG
            parkVeh(slotIndex).bodyB = bodyB
            parkVeh(slotIndex).truckVal = truckVal
            EXIT SUB
        END IF
    NEXT
END SUB



' Sub DrawParkingLot: kresli parkoviste, betonove okraje, auta a doplnky.

SUB DrawParkingLot
    DIM lotIndex AS LONG
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM rowIndex AS LONG
    DIM colIndex AS LONG
    DIM cellLen AS SINGLE
    DIM cellWid AS SINGLE
    DIM along0 AS SINGLE
    DIM along1 AS SINGLE
    DIM across0 AS SINGLE
    DIM across1 AS SINGLE
    DIM px0 AS SINGLE
    DIM pz0 AS SINGLE
    DIM px1 AS SINGLE
    DIM pz1 AS SINGLE
    DIM px2 AS SINGLE
    DIM pz2 AS SINGLE
    DIM px3 AS SINGLE
    DIM pz3 AS SINGLE
    DIM vx0 AS SINGLE
    DIM vz0 AS SINGLE
    DIM vx1 AS SINGLE
    DIM vz1 AS SINGLE
    DIM vx2 AS SINGLE
    DIM vz2 AS SINGLE
    DIM vx3 AS SINGLE
    DIM vz3 AS SINGLE
    DIM lotY AS SINGLE
    DIM edgeIndex AS LONG
    DIM segIndex AS LONG
    DIM segCount AS LONG
    DIM a0 AS SINGLE
    DIM a1 AS SINGLE
    DIM c0 AS SINGLE
    DIM c1 AS SINGLE
    DIM ex0 AS SINGLE
    DIM ez0 AS SINGLE
    DIM ex1 AS SINGLE
    DIM ez1 AS SINGLE
    DIM gv0 AS SINGLE
    DIM gv1 AS SINGLE
    DIM bottomY0 AS SINGLE
    DIM bottomY1 AS SINGLE
    DIM topY AS SINGLE
    DIM slotIndex AS LONG
    DIM stripeX AS SINGLE
    DIM drawArea AS _BYTE

    _GLDISABLE _GL_TEXTURE_2D

    FOR lotIndex = 0 TO MAX_PARK_AREAS - 1
        IF parkArea(lotIndex).active THEN
            WorldToLocal parkArea(lotIndex).centerX, parkArea(lotIndex).centerZ, localX, forwardVal
            drawArea = -1
            IF forwardVal < -120.0 THEN drawArea = 0
            IF forwardVal > 900.0 THEN drawArea = 0
            IF ABS(localX) > 470.0 THEN drawArea = 0

            IF drawArea THEN
                cellLen = (parkArea(lotIndex).halfLen * 2) / parkArea(lotIndex).cols
                cellWid = (parkArea(lotIndex).halfWid * 2) / parkArea(lotIndex).rows
                lotY = parkArea(lotIndex).centerY - gCarWorldY + PARKING_SKIN_BIAS

                FOR rowIndex = 0 TO parkArea(lotIndex).rows - 1
                    across0 = -parkArea(lotIndex).halfWid + rowIndex * cellWid
                    across1 = across0 + cellWid
                    FOR colIndex = 0 TO parkArea(lotIndex).cols - 1
                        along0 = -parkArea(lotIndex).halfLen + colIndex * cellLen
                        along1 = along0 + cellLen

                        px0 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * along0 + parkArea(lotIndex).latX * across0
                        pz0 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * along0 + parkArea(lotIndex).latZ * across0
                        px1 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * along1 + parkArea(lotIndex).latX * across0
                        pz1 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * along1 + parkArea(lotIndex).latZ * across0
                        px2 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * along1 + parkArea(lotIndex).latX * across1
                        pz2 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * along1 + parkArea(lotIndex).latZ * across1
                        px3 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * along0 + parkArea(lotIndex).latX * across1
                        pz3 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * along0 + parkArea(lotIndex).latZ * across1

                        WorldToView px0, pz0, vx0, vz0
                        WorldToView px1, pz1, vx1, vz1
                        WorldToView px2, pz2, vx2, vz2
                        WorldToView px3, pz3, vx3, vz3

                        IF ((rowIndex + colIndex) AND 1) = 0 THEN
                            _GLCOLOR3F .17, .17, .18
                        ELSE
                            _GLCOLOR3F .20, .20, .21
                        END IF
                        _GLBEGIN _GL_TRIANGLES
                        _GLVERTEX3F vx0, lotY, vz0
                        _GLVERTEX3F vx1, lotY, vz1
                        _GLVERTEX3F vx2, lotY, vz2
                        _GLVERTEX3F vx0, lotY, vz0
                        _GLVERTEX3F vx2, lotY, vz2
                        _GLVERTEX3F vx3, lotY, vz3
                        _GLEND
                    NEXT
                NEXT

                _GLCOLOR3F .84, .84, .82
                stripeX = 3.8
                DO WHILE stripeX < parkArea(lotIndex).halfLen - 2.2
                    px0 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * stripeX + parkArea(lotIndex).latX * 2.0
                    pz0 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * stripeX + parkArea(lotIndex).latZ * 2.0
                    px1 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * stripeX + parkArea(lotIndex).latX * (parkArea(lotIndex).halfWid - 1.3)
                    pz1 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * stripeX + parkArea(lotIndex).latZ * (parkArea(lotIndex).halfWid - 1.3)
                    px2 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * stripeX + parkArea(lotIndex).latX * (-2.0)
                    pz2 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * stripeX + parkArea(lotIndex).latZ * (-2.0)
                    px3 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * stripeX + parkArea(lotIndex).latX * (-parkArea(lotIndex).halfWid + 1.3)
                    pz3 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * stripeX + parkArea(lotIndex).latZ * (-parkArea(lotIndex).halfWid + 1.3)
                    WorldToView px0, pz0, vx0, vz0
                    WorldToView px1, pz1, vx1, vz1
                    WorldToView px2, pz2, vx2, vz2
                    WorldToView px3, pz3, vx3, vz3
                    _GLBEGIN _GL_LINES
                    _GLVERTEX3F vx0, lotY + .01, vz0
                    _GLVERTEX3F vx1, lotY + .01, vz1
                    _GLVERTEX3F vx2, lotY + .01, vz2
                    _GLVERTEX3F vx3, lotY + .01, vz3
                    _GLEND
                    stripeX = stripeX + 10.6
                LOOP

                _GLCOLOR3F .58, .58, .60
                segCount = 12
                FOR edgeIndex = 0 TO 3
                    SELECT CASE edgeIndex
                        CASE 0
                            c0 = -parkArea(lotIndex).halfWid
                            c1 = c0
                            a0 = -parkArea(lotIndex).halfLen
                            a1 = parkArea(lotIndex).halfLen
                        CASE 1
                            c0 = parkArea(lotIndex).halfWid
                            c1 = c0
                            a0 = -parkArea(lotIndex).halfLen
                            a1 = parkArea(lotIndex).halfLen
                        CASE 2
                            a0 = -parkArea(lotIndex).halfLen
                            a1 = a0
                            c0 = -parkArea(lotIndex).halfWid
                            c1 = parkArea(lotIndex).halfWid
                        CASE ELSE
                            a0 = parkArea(lotIndex).halfLen
                            a1 = a0
                            c0 = -parkArea(lotIndex).halfWid
                            c1 = parkArea(lotIndex).halfWid
                    END SELECT

                    FOR segIndex = 0 TO segCount - 1
                        IF edgeIndex <= 1 THEN
                            ex0 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * (a0 + (a1 - a0) * segIndex / segCount) + parkArea(lotIndex).latX * c0
                            ez0 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * (a0 + (a1 - a0) * segIndex / segCount) + parkArea(lotIndex).latZ * c0
                            ex1 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * (a0 + (a1 - a0) * (segIndex + 1) / segCount) + parkArea(lotIndex).latX * c1
                            ez1 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * (a0 + (a1 - a0) * (segIndex + 1) / segCount) + parkArea(lotIndex).latZ * c1
                        ELSE
                            ex0 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * a0 + parkArea(lotIndex).latX * (c0 + (c1 - c0) * segIndex / segCount)
                            ez0 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * a0 + parkArea(lotIndex).latZ * (c0 + (c1 - c0) * segIndex / segCount)
                            ex1 = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * a1 + parkArea(lotIndex).latX * (c0 + (c1 - c0) * (segIndex + 1) / segCount)
                            ez1 = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * a1 + parkArea(lotIndex).latZ * (c0 + (c1 - c0) * (segIndex + 1) / segCount)
                        END IF

                        GetGroundHeightAtWorld ex0, ez0, gv0
                        GetGroundHeightAtWorld ex1, ez1, gv1
                        bottomY0 = gv0 - gCarWorldY
                        bottomY1 = gv1 - gCarWorldY
                        topY = parkArea(lotIndex).centerY - gCarWorldY + .01
                        IF bottomY0 > topY + .02 OR bottomY1 > topY + .02 THEN
                            WorldToView ex0, ez0, vx0, vz0
                            WorldToView ex1, ez1, vx1, vz1
                            _GLBEGIN _GL_QUADS
                            _GLVERTEX3F vx0, topY, vz0
                            _GLVERTEX3F vx1, topY, vz1
                            _GLVERTEX3F vx1, bottomY1, vz1
                            _GLVERTEX3F vx0, bottomY0, vz0
                            _GLEND
                        END IF
                    NEXT
                NEXT

                DrawLotExtras lotIndex

                FOR slotIndex = 0 TO MAX_PARK_VEH - 1
                    IF parkVeh(slotIndex).active THEN
                        IF parkVeh(slotIndex).areaIndex = lotIndex THEN DrawParkVehicle slotIndex
                    END IF
                NEXT
            END IF
        END IF
    NEXT
END SUB



' Sub DrawLotExtras: kresli restauraci, WC, lavicky, svetla a mensi tribuny u parkoviste.

SUB DrawLotExtras (lotIndex AS LONG)
    DIM baseX AS SINGLE
    DIM baseY AS SINGLE
    DIM baseZ AS SINGLE
    DIM benchShift AS SINGLE
    DIM rowShift AS SINGLE
    DIM stepIndex AS LONG
    DIM driveShift AS SINGLE
    DIM poleShift AS SINGLE
    DIM lampX AS SINGLE
    DIM lampZ AS SINGLE
    DIM grandX AS SINGLE
    DIM grandZ AS SINGLE

    IF lotIndex < 0 OR lotIndex >= MAX_PARK_AREAS THEN EXIT SUB
    IF parkArea(lotIndex).active = 0 THEN EXIT SUB

    baseY = parkArea(lotIndex).centerY + PARKING_SKIN_BIAS

    ' Restaurant.
    baseX = parkArea(lotIndex).centerX - parkArea(lotIndex).faceX * (parkArea(lotIndex).halfWid - 4.8) + parkArea(lotIndex).dirX * (parkArea(lotIndex).halfLen - 9.0)
    baseZ = parkArea(lotIndex).centerZ - parkArea(lotIndex).faceZ * (parkArea(lotIndex).halfWid - 4.8) + parkArea(lotIndex).dirZ * (parkArea(lotIndex).halfLen - 9.0)
    DrawBlock3D baseX, baseY, baseZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 11.5, 7.8, 4.3, .84, .74, .60
    DrawBlock3D baseX, baseY + 4.3, baseZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 12.2, 8.5, .42, .28, .26, .24

    ' Toilets.
    baseX = parkArea(lotIndex).centerX - parkArea(lotIndex).faceX * (parkArea(lotIndex).halfWid - 5.1) - parkArea(lotIndex).dirX * (parkArea(lotIndex).halfLen - 8.2)
    baseZ = parkArea(lotIndex).centerZ - parkArea(lotIndex).faceZ * (parkArea(lotIndex).halfWid - 5.1) - parkArea(lotIndex).dirZ * (parkArea(lotIndex).halfLen - 8.2)
    DrawBlock3D baseX, baseY, baseZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 5.6, 4.1, 2.8, .82, .86, .92
    DrawBlock3D baseX, baseY + 2.8, baseZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 5.9, 4.4, .24, .28, .30, .32

    ' Benches with tables.
    FOR rowShift = -1 TO 1 STEP 2
        FOR benchShift = -1 TO 1 STEP 2
            baseX = parkArea(lotIndex).centerX - parkArea(lotIndex).faceX * 6.8 + parkArea(lotIndex).dirX * (rowShift * 8.0) + parkArea(lotIndex).latX * (benchShift * 3.8)
            baseZ = parkArea(lotIndex).centerZ - parkArea(lotIndex).faceZ * 6.8 + parkArea(lotIndex).dirZ * (rowShift * 8.0) + parkArea(lotIndex).latZ * (benchShift * 3.8)
            DrawBlock3D baseX, baseY + .75, baseZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 2.2, 1.2, .18, .54, .40, .24
            DrawBlock3D baseX + parkArea(lotIndex).latX * 1.35, baseY + .45, baseZ + parkArea(lotIndex).latZ * 1.35, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 2.0, .42, .36, .58, .42, .24
            DrawBlock3D baseX - parkArea(lotIndex).latX * 1.35, baseY + .45, baseZ - parkArea(lotIndex).latZ * 1.35, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 2.0, .42, .36, .58, .42, .24
        NEXT
    NEXT

    ' 3D grandstand facing the track.
    FOR stepIndex = 0 TO 3
        grandX = parkArea(lotIndex).centerX + parkArea(lotIndex).faceX * (parkArea(lotIndex).halfWid - 5.2 - stepIndex * 1.6) - parkArea(lotIndex).dirX * 11.0
        grandZ = parkArea(lotIndex).centerZ + parkArea(lotIndex).faceZ * (parkArea(lotIndex).halfWid - 5.2 - stepIndex * 1.6) - parkArea(lotIndex).dirZ * 11.0
        DrawBlock3D grandX, baseY, grandZ, -parkArea(lotIndex).faceX, -parkArea(lotIndex).faceZ, 2.6 + stepIndex * .2, 10.5, .55 + stepIndex * .42, .62, .62, .66
    NEXT
    DrawBlock3D parkArea(lotIndex).centerX + parkArea(lotIndex).faceX * (parkArea(lotIndex).halfWid - 8.8) - parkArea(lotIndex).dirX * 11.0, baseY + 2.3, parkArea(lotIndex).centerZ + parkArea(lotIndex).faceZ * (parkArea(lotIndex).halfWid - 8.8) - parkArea(lotIndex).dirZ * 11.0, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 12.0, .35, 1.2, .20, .20, .22

    ' Light poles.
    FOR poleShift = -1 TO 1 STEP 2
        lampX = parkArea(lotIndex).centerX + parkArea(lotIndex).dirX * (parkArea(lotIndex).halfLen - 3.0) + parkArea(lotIndex).latX * (poleShift * (parkArea(lotIndex).halfWid - 2.0))
        lampZ = parkArea(lotIndex).centerZ + parkArea(lotIndex).dirZ * (parkArea(lotIndex).halfLen - 3.0) + parkArea(lotIndex).latZ * (poleShift * (parkArea(lotIndex).halfWid - 2.0))
        DrawBlock3D lampX, baseY, lampZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, .34, .34, 7.6, .42, .42, .44
        DrawBlock3D lampX, baseY + 7.2, lampZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 1.8, .60, .24, .92, .92, .74
        lampX = parkArea(lotIndex).centerX - parkArea(lotIndex).dirX * (parkArea(lotIndex).halfLen - 3.0) + parkArea(lotIndex).latX * (poleShift * (parkArea(lotIndex).halfWid - 2.0))
        lampZ = parkArea(lotIndex).centerZ - parkArea(lotIndex).dirZ * (parkArea(lotIndex).halfLen - 3.0) + parkArea(lotIndex).latZ * (poleShift * (parkArea(lotIndex).halfWid - 2.0))
        DrawBlock3D lampX, baseY, lampZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, .34, .34, 7.6, .42, .42, .44
        DrawBlock3D lampX, baseY + 7.2, lampZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 1.8, .60, .24, .92, .92, .74
    NEXT

    ' Concrete driveways toward the track.
    FOR driveShift = -1 TO 1 STEP 2
        baseX = parkArea(lotIndex).centerX + parkArea(lotIndex).faceX * (parkArea(lotIndex).halfWid + 7.0) + parkArea(lotIndex).dirX * (driveShift * 7.5)
        baseZ = parkArea(lotIndex).centerZ + parkArea(lotIndex).faceZ * (parkArea(lotIndex).halfWid + 7.0) + parkArea(lotIndex).dirZ * (driveShift * 7.5)
        DrawBlock3D baseX, baseY - .04, baseZ, parkArea(lotIndex).faceX, parkArea(lotIndex).faceZ, 14.0, 4.0, .14, .66, .66, .68
    NEXT
END SUB



' Sub DrawParkVehicle: kresli jedno parkovaci auto nebo nakladak.

SUB DrawParkVehicle (slotIndex AS LONG)
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM roofLen AS SINGLE
    DIM roofWid AS SINGLE
    DIM roofShift AS SINGLE
    DIM cabShift AS SINGLE

    IF slotIndex < 0 OR slotIndex >= MAX_PARK_VEH THEN EXIT SUB
    IF parkVeh(slotIndex).active = 0 THEN EXIT SUB

    WorldToLocal parkVeh(slotIndex).x, parkVeh(slotIndex).z, localX, forwardVal
    IF forwardVal < -40.0 OR forwardVal > 520.0 THEN EXIT SUB
    IF ABS(localX) > 260.0 THEN EXIT SUB

    DrawBlock3D parkVeh(slotIndex).x, parkVeh(slotIndex).y, parkVeh(slotIndex).z, parkVeh(slotIndex).dirX, parkVeh(slotIndex).dirZ, parkVeh(slotIndex).lenVal, parkVeh(slotIndex).widVal, parkVeh(slotIndex).bodyH, parkVeh(slotIndex).bodyR, parkVeh(slotIndex).bodyG, parkVeh(slotIndex).bodyB

    IF parkVeh(slotIndex).truckVal THEN
        cabShift = parkVeh(slotIndex).lenVal * .5 - parkVeh(slotIndex).cabLen * .5
        DrawBlock3D parkVeh(slotIndex).x + parkVeh(slotIndex).dirX * cabShift, parkVeh(slotIndex).y + parkVeh(slotIndex).bodyH, parkVeh(slotIndex).z + parkVeh(slotIndex).dirZ * cabShift, parkVeh(slotIndex).dirX, parkVeh(slotIndex).dirZ, parkVeh(slotIndex).cabLen, parkVeh(slotIndex).widVal, parkVeh(slotIndex).roofH, parkVeh(slotIndex).bodyR * .86, parkVeh(slotIndex).bodyG * .86, parkVeh(slotIndex).bodyB * .86
    ELSE
        roofLen = parkVeh(slotIndex).lenVal * .56
        roofWid = parkVeh(slotIndex).widVal * .70
        roofShift = parkVeh(slotIndex).lenVal * .06
        DrawBlock3D parkVeh(slotIndex).x + parkVeh(slotIndex).dirX * roofShift, parkVeh(slotIndex).y + parkVeh(slotIndex).bodyH, parkVeh(slotIndex).z + parkVeh(slotIndex).dirZ * roofShift, parkVeh(slotIndex).dirX, parkVeh(slotIndex).dirZ, roofLen, roofWid, parkVeh(slotIndex).roofH, parkVeh(slotIndex).bodyR * .88, parkVeh(slotIndex).bodyG * .88, parkVeh(slotIndex).bodyB * .88
    END IF
END SUB



' Sub DrawBlock3D: univerzalni kresleni orientovaneho 3D kvadru.

SUB DrawBlock3D (cxVal AS SINGLE, cyVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, hVal AS SINGLE, colR AS SINGLE, colG AS SINGLE, colB AS SINGLE)
    DIM vx AS SINGLE
    DIM vz AS SINGLE
    DIM y0 AS SINGLE
    DIM ca AS SINGLE
    DIM sa AS SINGLE
    DIM viewDX AS SINGLE
    DIM viewForward AS SINGLE
    DIM angleVal AS SINGLE

    IF lenVal <= 0 OR widVal <= 0 OR hVal <= 0 THEN EXIT SUB
    IF gDrawCache.ready = 0 THEN EnsureRenderCache

    WorldToView cxVal, czVal, vx, vz
    y0 = cyVal - gCarWorldY

    ca = COS(gCarYaw)
    sa = SIN(gCarYaw)
    viewDX = dirX * ca - dirZ * sa
    viewForward = dirX * sa + dirZ * ca

    IF ABS(viewDX) < .0001 THEN
        IF viewForward >= 0 THEN
            angleVal = PI_VAL * .5
        ELSE
            angleVal = -PI_VAL * .5
        END IF
    ELSE
        angleVal = ATN(viewForward / viewDX)
        IF viewDX < 0 THEN
            IF viewForward >= 0 THEN
                angleVal = angleVal + PI_VAL
            ELSE
                angleVal = angleVal - PI_VAL
            END IF
        END IF
    END IF

    _GLPUSHMATRIX
    _GLTRANSLATEF vx, y0, vz
    _GLROTATEF angleVal * DEG_PER_RAD, 0, 1, 0
    _GLSCALEF lenVal, hVal, widVal

    _GLCOLOR3F colR * .70, colG * .70, colB * .70
    _GLCALLLIST gDrawCache.listId(STATIC_LIST_BLOCK_SIDES)

    _GLCOLOR3F colR, colG, colB
    _GLCALLLIST gDrawCache.listId(STATIC_LIST_BLOCK_TOP)

    _GLPOPMATRIX
END SUB



' Sub DrawTexWall: kresli jednu texturovanou svislou stenu.

SUB DrawTexWall (x0 AS SINGLE, z0 AS SINGLE, x1 AS SINGLE, z1 AS SINGLE, y0 AS SINGLE, y1 AS SINGLE, texSlot AS LONG)
    DIM vx0 AS SINGLE
    DIM vz0 AS SINGLE
    DIM vx1 AS SINGLE
    DIM vz1 AS SINGLE
    DIM py0 AS SINGLE
    DIM py1 AS SINGLE

    IF texSlot < 0 OR texSlot > TEX_COUNT - 1 THEN EXIT SUB

    WorldToView x0, z0, vx0, vz0
    WorldToView x1, z1, vx1, vz1
    py0 = y0 - gCarWorldY
    py1 = y1 - gCarWorldY

    _GLENABLE _GL_TEXTURE_2D
    _GLBINDTEXTURE _GL_TEXTURE_2D, tex(texSlot).glId
    _GLCOLOR3F 1, 1, 1
    _GLBEGIN _GL_QUADS
    _GLTEXCOORD2F 0, 1
    _GLVERTEX3F vx0, py0, vz0
    _GLTEXCOORD2F 1, 1
    _GLVERTEX3F vx1, py0, vz1
    _GLTEXCOORD2F 1, 0
    _GLVERTEX3F vx1, py1, vz1
    _GLTEXCOORD2F 0, 0
    _GLVERTEX3F vx0, py1, vz0
    _GLEND
    _GLDISABLE _GL_TEXTURE_2D
END SUB



' Sub DrawTexBox: obali kvadr texturovanymi stenami fasady.

SUB DrawTexBox (cxVal AS SINGLE, cyVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, hVal AS SINGLE, texSlot AS LONG)
    DIM latX AS SINGLE
    DIM latZ AS SINGLE
    DIM lenHalf AS SINGLE
    DIM widHalf AS SINGLE
    DIM padVal AS SINGLE
    DIM x0 AS SINGLE
    DIM z0 AS SINGLE
    DIM x1 AS SINGLE
    DIM z1 AS SINGLE
    DIM x2 AS SINGLE
    DIM z2 AS SINGLE
    DIM x3 AS SINGLE
    DIM z3 AS SINGLE

    latX = -dirZ
    latZ = dirX
    lenHalf = lenVal * .5
    widHalf = widVal * .5
    padVal = .18

    x0 = cxVal - dirX * lenHalf - latX * (widHalf + padVal)
    z0 = czVal - dirZ * lenHalf - latZ * (widHalf + padVal)
    x1 = cxVal + dirX * lenHalf - latX * (widHalf + padVal)
    z1 = czVal + dirZ * lenHalf - latZ * (widHalf + padVal)
    x2 = cxVal + dirX * lenHalf + latX * (widHalf + padVal)
    z2 = czVal + dirZ * lenHalf + latZ * (widHalf + padVal)
    x3 = cxVal - dirX * lenHalf + latX * (widHalf + padVal)
    z3 = czVal - dirZ * lenHalf + latZ * (widHalf + padVal)

    DrawTexWall x0, z0, x1, z1, cyVal, cyVal + hVal, texSlot
    DrawTexWall x3, z3, x2, z2, cyVal, cyVal + hVal, texSlot

    x0 = cxVal - dirX * (lenHalf + padVal) - latX * widHalf
    z0 = czVal - dirZ * (lenHalf + padVal) - latZ * widHalf
    x1 = cxVal - dirX * (lenHalf + padVal) + latX * widHalf
    z1 = czVal - dirZ * (lenHalf + padVal) + latZ * widHalf
    x2 = cxVal + dirX * (lenHalf + padVal) + latX * widHalf
    z2 = czVal + dirZ * (lenHalf + padVal) + latZ * widHalf
    x3 = cxVal + dirX * (lenHalf + padVal) - latX * widHalf
    z3 = czVal + dirZ * (lenHalf + padVal) - latZ * widHalf

    DrawTexWall x0, z0, x1, z1, cyVal, cyVal + hVal, texSlot
    DrawTexWall x3, z3, x2, z2, cyVal, cyVal + hVal, texSlot
END SUB



' Sub AddParkingLotColliders: prida kolizni boxy pro parkoviste a jeho budovy.

SUB AddParkingLotColliders (lotIndex AS LONG)
    DIM baseX AS SINGLE
    DIM baseY AS SINGLE
    DIM baseZ AS SINGLE

    IF lotIndex < 0 OR lotIndex >= MAX_PARK_AREAS THEN EXIT SUB
    IF parkArea(lotIndex).active = 0 THEN EXIT SUB

    baseY = parkArea(lotIndex).centerY + PARKING_SKIN_BIAS
    AddWorldCollider parkArea(lotIndex).centerX, parkArea(lotIndex).centerZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, parkArea(lotIndex).halfLen * 2 + 2.5, parkArea(lotIndex).halfWid * 2 + 2.5, baseY - .3, baseY + 2.0

    baseX = parkArea(lotIndex).centerX - parkArea(lotIndex).faceX * (parkArea(lotIndex).halfWid - 4.8) + parkArea(lotIndex).dirX * (parkArea(lotIndex).halfLen - 9.0)
    baseZ = parkArea(lotIndex).centerZ - parkArea(lotIndex).faceZ * (parkArea(lotIndex).halfWid - 4.8) + parkArea(lotIndex).dirZ * (parkArea(lotIndex).halfLen - 9.0)
    AddWorldCollider baseX, baseZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 11.8, 8.0, baseY - .2, baseY + 4.5

    baseX = parkArea(lotIndex).centerX - parkArea(lotIndex).faceX * (parkArea(lotIndex).halfWid - 5.1) - parkArea(lotIndex).dirX * (parkArea(lotIndex).halfLen - 8.2)
    baseZ = parkArea(lotIndex).centerZ - parkArea(lotIndex).faceZ * (parkArea(lotIndex).halfWid - 5.1) - parkArea(lotIndex).dirZ * (parkArea(lotIndex).halfLen - 8.2)
    AddWorldCollider baseX, baseZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 5.8, 4.3, baseY - .2, baseY + 3.2

    baseX = parkArea(lotIndex).centerX + parkArea(lotIndex).faceX * (parkArea(lotIndex).halfWid - 8.8) - parkArea(lotIndex).dirX * 11.0
    baseZ = parkArea(lotIndex).centerZ + parkArea(lotIndex).faceZ * (parkArea(lotIndex).halfWid - 8.8) - parkArea(lotIndex).dirZ * 11.0
    AddWorldCollider baseX, baseZ, parkArea(lotIndex).dirX, parkArea(lotIndex).dirZ, 12.4, 6.8, baseY - .2, baseY + 4.2
END SUB



' Sub InitTrackGrandstands: najde vhodna mista pro velke tribuny u trate.

SUB InitTrackGrandstands
    DIM standIndex AS LONG
    DIM pointIndex AS LONG
    DIM sideTry AS LONG
    DIM sideMul AS SINGLE
    DIM searchStep AS LONG
    DIM centerOff AS SINGLE
    DIM cxVal AS SINGLE
    DIM czVal AS SINGLE
    DIM faceX AS SINGLE
    DIM faceZ AS SINGLE
    DIM okVal AS _BYTE
    DIM standY AS SINGLE
    DIM reliefVal AS SINGLE
    DIM bestRelief AS SINGLE
    DIM bestFound AS _BYTE
    DIM prevIndex AS LONG
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM distVal AS SINGLE
    DIM trackGap AS LONG
    DIM areaIndex AS LONG

    FOR standIndex = 0 TO MAX_TRACK_STANDS - 1
        trackStand(standIndex).active = 0
        trackStand(standIndex).halfLen = STAND_HALF_LEN
        trackStand(standIndex).baseDepth = STAND_BASE_DEPTH
        trackStand(standIndex).seatRows = STAND_SEAT_ROWS
        trackStand(standIndex).refIndex = 0
        trackStand(standIndex).sideSign = 1
    NEXT

    FOR pointIndex = 0 TO MAX_COLLIDERS - 1
        worldCollider(pointIndex).active = 0
    NEXT

    searchStep = trackCount \ (MAX_TRACK_STANDS * 3)
    IF searchStep < 19 THEN searchStep = 19

    ' Parking colliders first.
    FOR areaIndex = 0 TO MAX_PARK_AREAS - 1
        IF parkArea(areaIndex).active THEN AddParkingLotColliders areaIndex
    NEXT

    FOR standIndex = 0 TO MAX_TRACK_STANDS - 1
        bestRelief = 1E+30
        bestFound = 0

        FOR pointIndex = standIndex * (searchStep \ 2) TO trackCount - 1 STEP searchStep
            IF trackPath(pointIndex).bridgeMode = ROAD_NORMAL THEN
                centerOff = trackPath(pointIndex).halfWidth + STAND_FRONT_GAP + trackStand(standIndex).baseDepth * .5
                FOR sideTry = 0 TO 1
                    IF sideTry = 0 THEN
                        sideMul = -1
                    ELSE
                        sideMul = 1
                    END IF

                    faceX = -trackPath(pointIndex).nx * sideMul
                    faceZ = -trackPath(pointIndex).nz * sideMul
                    cxVal = trackPath(pointIndex).x + trackPath(pointIndex).nx * centerOff * sideMul
                    czVal = trackPath(pointIndex).z + trackPath(pointIndex).nz * centerOff * sideMul
                    CheckStandArea cxVal, czVal, trackPath(pointIndex).tx, trackPath(pointIndex).tz, faceX, faceZ, trackStand(standIndex).halfLen, trackStand(standIndex).baseDepth * .5, okVal, standY, reliefVal
                    IF okVal THEN
                        FOR prevIndex = 0 TO standIndex - 1
                            IF trackStand(prevIndex).active THEN
                                dxVal = cxVal - trackStand(prevIndex).centerX
                                dzVal = czVal - trackStand(prevIndex).centerZ
                                distVal = SQR(dxVal * dxVal + dzVal * dzVal)
                                IF distVal < STAND_MIN_SPAN THEN okVal = 0
                                trackGap = ABS(pointIndex - trackStand(prevIndex).refIndex)
                                IF trackGap > trackCount - trackGap THEN trackGap = trackCount - trackGap
                                IF trackGap < STAND_MIN_TRACK_GAP THEN okVal = 0
                            END IF
                        NEXT

                        FOR areaIndex = 0 TO MAX_PARK_AREAS - 1
                            IF parkArea(areaIndex).active THEN
                                dxVal = cxVal - parkArea(areaIndex).centerX
                                dzVal = czVal - parkArea(areaIndex).centerZ
                                distVal = SQR(dxVal * dxVal + dzVal * dzVal)
                                IF distVal < STAND_MIN_SPAN THEN okVal = 0
                            END IF
                        NEXT
                    END IF

                    IF okVal THEN
                        IF reliefVal < bestRelief THEN
                            bestRelief = reliefVal
                            bestFound = -1
                            trackStand(standIndex).centerX = cxVal
                            IF trackPath(pointIndex).y > standY + 2.4 THEN
                                trackStand(standIndex).centerY = trackPath(pointIndex).y + 1.2
                            ELSE
                                trackStand(standIndex).centerY = standY
                            END IF
                            trackStand(standIndex).centerZ = czVal
                            trackStand(standIndex).dirX = trackPath(pointIndex).tx
                            trackStand(standIndex).dirZ = trackPath(pointIndex).tz
                            trackStand(standIndex).faceX = faceX
                            trackStand(standIndex).faceZ = faceZ
                            trackStand(standIndex).refIndex = pointIndex
                            trackStand(standIndex).sideSign = sideMul
                        END IF
                    END IF
                NEXT
            END IF
        NEXT

        IF bestFound THEN
            trackStand(standIndex).active = -1
            AddTrackStandColliders standIndex
        END IF
    NEXT
END SUB



' Sub CheckStandArea: otestuje, zda je misto pro tribunu dost rovne a mimo trat.

SUB CheckStandArea (cxVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, faceX AS SINGLE, faceZ AS SINGLE, halfLen AS SINGLE, halfDepth AS SINGLE, okVal AS _BYTE, standY AS SINGLE, reliefVal AS SINGLE)
    DIM rowIndex AS LONG
    DIM colIndex AS LONG
    DIM alongVal AS SINGLE
    DIM depthVal AS SINGLE
    DIM pxVal AS SINGLE
    DIM pzVal AS SINGLE
    DIM sideDist AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM nearIndex AS LONG
    DIM groundYVal AS SINGLE
    DIM minGround AS SINGLE
    DIM maxGround AS SINGLE
    DIM blockVal AS _BYTE

    okVal = -1
    RockObjBlocked cxVal, czVal, dirX, dirZ, halfLen * 2, halfDepth * 2, TUNNEL_ROCK_OBJECT_PAD, blockVal
    IF blockVal THEN okVal = 0: EXIT SUB

    minGround = 1E+30
    maxGround = -1E+30

    FOR rowIndex = -2 TO 2
        depthVal = halfDepth * rowIndex / 2
        FOR colIndex = -3 TO 3
            alongVal = halfLen * colIndex / 3
            pxVal = cxVal + dirX * alongVal + faceX * depthVal
            pzVal = czVal + dirZ * alongVal + faceZ * depthVal
            FindNearestTrackXZ pxVal, pzVal, sideDist, halfVal, roadYVal, nearIndex
            IF ABS(sideDist) <= halfVal + 2.6 THEN okVal = 0
            GetGroundHeightAtWorld pxVal, pzVal, groundYVal
            IF groundYVal < minGround THEN minGround = groundYVal
            IF groundYVal > maxGround THEN maxGround = groundYVal
        NEXT
    NEXT

    reliefVal = maxGround - minGround
    standY = minGround
    IF reliefVal > STAND_MAX_RELIEF THEN okVal = 0
END SUB



' Sub AddTrackStandColliders: prida kolizni box velke tribuny.

SUB AddTrackStandColliders (standIndex AS LONG)
    DIM baseY AS SINGLE

    IF standIndex < 0 OR standIndex >= MAX_TRACK_STANDS THEN EXIT SUB
    IF trackStand(standIndex).active = 0 THEN EXIT SUB

    baseY = trackStand(standIndex).centerY + .02

    ' Keep the collision box inside the concrete footprint.
    ' The previous baseDepth + 4.5 variant could reach back into the road,
    ' which could pin the formula between this invisible box and the opposite barrier.
    AddWorldCollider trackStand(standIndex).centerX, trackStand(standIndex).centerZ, trackStand(standIndex).dirX, trackStand(standIndex).dirZ, trackStand(standIndex).halfLen * 2 + 1.0, trackStand(standIndex).baseDepth, baseY - 1.4, baseY + 28.0

    AddWorldCollider trackStand(standIndex).centerX + trackStand(standIndex).faceX * (trackStand(standIndex).baseDepth * .5 + STAND_FENCE_GAP * .45), trackStand(standIndex).centerZ + trackStand(standIndex).faceZ * (trackStand(standIndex).baseDepth * .5 + STAND_FENCE_GAP * .45), trackStand(standIndex).dirX, trackStand(standIndex).dirZ, trackStand(standIndex).halfLen * 2 + 2.0, .42, baseY - .1, baseY + STAND_FENCE_HEIGHT + .8
END SUB



' Sub AddWorldCollider: vlozi obecny orientovany kolizni box do seznamu.

SUB AddWorldCollider (cxVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, minY AS SINGLE, maxY AS SINGLE)
    DIM colIndex AS LONG
    DIM blockVal AS _BYTE

    RockObjBlocked cxVal, czVal, dirX, dirZ, lenVal, widVal, TUNNEL_ROCK_OBJECT_PAD, blockVal
    IF blockVal THEN EXIT SUB

    FOR colIndex = 0 TO MAX_COLLIDERS - 1
        IF worldCollider(colIndex).active = 0 THEN
            worldCollider(colIndex).active = -1
            worldCollider(colIndex).centerX = cxVal
            worldCollider(colIndex).centerZ = czVal
            worldCollider(colIndex).dirX = dirX
            worldCollider(colIndex).dirZ = dirZ
            worldCollider(colIndex).lenVal = lenVal
            worldCollider(colIndex).widVal = widVal
            worldCollider(colIndex).minY = minY
            worldCollider(colIndex).maxY = maxY
            EXIT SUB
        END IF
    NEXT
END SUB



' Sub ResolveFacilityCollision: resi kolize auta s budovami, parkovisti, tribunamy a arealy.

SUB ResolveFacilityCollision (oldX AS SINGLE, oldY AS SINGLE, oldZ AS SINGLE, oldSpeed AS SINGLE, oldVertSpeed AS SINGLE)
    DIM colIndex AS LONG
    DIM dxVal AS SINGLE
    DIM dzVal AS SINGLE
    DIM alongVal AS SINGLE
    DIM acrossVal AS SINGLE
    DIM latX AS SINGLE
    DIM latZ AS SINGLE
    DIM lenHalf AS SINGLE
    DIM widHalf AS SINGLE
    DIM padVal AS SINGLE
    DIM pushAlong AS SINGLE
    DIM pushAcross AS SINGLE
    DIM outAlong AS SINGLE
    DIM outAcross AS SINGLE
    DIM bestPush AS SINGLE
    DIM trackSide AS SINGLE
    DIM trackHalf AS SINGLE
    DIM trackY AS SINGLE
    DIM trackIdx AS LONG

    padVal = 1.15

    ' Facility collision boxes belong to off-road objects.  The height-aware
    ' nearest-road test is deliberate: on bridges, slopes or stacked-looking
    ' scenery the valid asphalt layer must win over any decorative collider.
    FindNearestTrack gCarWorldX, gCarWorldZ, trackSide, trackHalf, trackY, trackIdx
    IF ABS(trackSide) <= trackHalf + 2.4 THEN
        IF ABS(gCarWorldY - trackY) <= 4.0 THEN EXIT SUB
    END IF

    FOR colIndex = 0 TO MAX_COLLIDERS - 1
        IF worldCollider(colIndex).active THEN
            IF gCarWorldY >= worldCollider(colIndex).minY - 1.0 AND gCarWorldY <= worldCollider(colIndex).maxY + 1.2 THEN
                dxVal = gCarWorldX - worldCollider(colIndex).centerX
                dzVal = gCarWorldZ - worldCollider(colIndex).centerZ
                latX = -worldCollider(colIndex).dirZ
                latZ = worldCollider(colIndex).dirX
                alongVal = dxVal * worldCollider(colIndex).dirX + dzVal * worldCollider(colIndex).dirZ
                acrossVal = dxVal * latX + dzVal * latZ
                lenHalf = worldCollider(colIndex).lenVal * .5 + padVal
                widHalf = worldCollider(colIndex).widVal * .5 + padVal

                IF ABS(alongVal) < lenHalf AND ABS(acrossVal) < widHalf THEN
                    pushAlong = lenHalf - ABS(alongVal)
                    pushAcross = widHalf - ABS(acrossVal)

                    IF pushAlong < pushAcross THEN
                        IF alongVal < 0 THEN
                            outAlong = -lenHalf - .08
                        ELSE
                            outAlong = lenHalf + .08
                        END IF
                        outAcross = acrossVal
                    ELSE
                        IF acrossVal < 0 THEN
                            outAcross = -widHalf - .08
                        ELSE
                            outAcross = widHalf + .08
                        END IF
                        outAlong = alongVal
                    END IF

                    gCarWorldX = worldCollider(colIndex).centerX + worldCollider(colIndex).dirX * outAlong + latX * outAcross
                    gCarWorldZ = worldCollider(colIndex).centerZ + worldCollider(colIndex).dirZ * outAlong + latZ * outAcross
                    gCarSpeed = gCarSpeed * .18
                    IF ABS(gCarSpeed) < 2.0 THEN gCarSpeed = 0
                    gCarVertSpeed = 0
                END IF
            END IF
        END IF
    NEXT
END SUB




' Sub ResolveRockCollision: nepusti formuli do skalniho elipsoidu mimo tunel.

SUB ResolveRockCollision (oldX AS SINGLE, oldY AS SINGLE, oldZ AS SINGLE, oldSpeed AS SINGLE, oldVertSpeed AS SINGLE)
    DIM longVal AS SINGLE
    DIM sideVal AS SINGLE
    DIM uVal AS SINGLE
    DIM vVal AS SINGLE
    DIM shapeVal AS SINGLE
    DIM topY AS SINGLE
    DIM nearSide AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM nearIndex AS LONG
    DIM tunnelLimit AS SINGLE
    DIM tunnelFree AS _BYTE
    DIM pushScale AS SINGLE
    DIM pushLong AS SINGLE
    DIM pushSide AS SINGLE
    DIM oldLong AS SINGLE
    DIM oldSide AS SINGLE
    DIM oldU AS SINGLE
    DIM oldV AS SINGLE
    DIM oldShape AS SINGLE

    IF gTunnelRock.active = 0 THEN EXIT SUB
    IF gCarDriveMode = DRIVE_BRIDGE THEN EXIT SUB

    RockLocalPos gCarWorldX, gCarWorldZ, longVal, sideVal
    IF gTunnelRock.radLen <= .001 OR gTunnelRock.radSide <= .001 THEN EXIT SUB

    uVal = longVal / gTunnelRock.radLen
    vVal = sideVal / gTunnelRock.radSide
    shapeVal = uVal * uVal + vVal * vVal
    IF shapeVal >= 1.0 THEN EXIT SUB

    topY = gTunnelRock.centerY + gTunnelRock.radY * SQR(1.0 - shapeVal) * 1.08
    IF gCarWorldY < gTunnelRock.centerY - 2.0 OR gCarWorldY > topY + 1.25 THEN EXIT SUB

    tunnelFree = 0

    ' Pruraz je jedina povolena dira v elipsoidu.  Nesmime ho vazat jen na
    ' stare indexy betonove roury, protoze skalni teleso je delsi nez portal.
    tunnelLimit = gTunnelRock.roadHalf + TUNNEL_SIDE_PAD - TUNNEL_COLLISION_PAD + TUNNEL_ROCK_COLLISION_PAD
    IF tunnelLimit < gTunnelRock.roadHalf + .15 THEN tunnelLimit = gTunnelRock.roadHalf + .15
    IF ABS(longVal) <= gTunnelRock.radLen + 1.0 THEN
        IF ABS(sideVal) <= tunnelLimit THEN
            IF gCarWorldY >= gTunnelRock.roadY - .85 AND gCarWorldY <= gTunnelRock.roadY + TUNNEL_WALL_H + 1.2 THEN tunnelFree = -1
        END IF
    END IF

    IF tunnelFree = 0 THEN
        FindNearestTrackSpan gCarWorldX, gCarWorldZ, TUNNEL_A_START, TUNNEL_A_END, nearSide, halfVal, roadYVal, nearIndex
        IF nearIndex >= TUNNEL_A_START AND nearIndex < TUNNEL_A_END THEN
            tunnelLimit = halfVal + TUNNEL_SIDE_PAD - TUNNEL_COLLISION_PAD + TUNNEL_ROCK_COLLISION_PAD
            IF tunnelLimit < halfVal + .15 THEN tunnelLimit = halfVal + .15
            IF ABS(nearSide) <= tunnelLimit THEN
                IF gCarWorldY >= roadYVal - .85 AND gCarWorldY <= roadYVal + TUNNEL_WALL_H + 1.2 THEN tunnelFree = -1
            END IF
        END IF
    END IF
    IF tunnelFree THEN EXIT SUB

    gCarWorldX = oldX
    gCarWorldY = oldY
    gCarWorldZ = oldZ
    gCarSpeed = oldSpeed * TUNNEL_SPEED_LOSS
    IF ABS(gCarSpeed) < TUNNEL_STUCK_CUT THEN gCarSpeed = 0
    gCarVertSpeed = oldVertSpeed

    RockLocalPos gCarWorldX, gCarWorldZ, oldLong, oldSide
    oldU = oldLong / gTunnelRock.radLen
    oldV = oldSide / gTunnelRock.radSide
    oldShape = oldU * oldU + oldV * oldV

    IF oldShape < .0001 THEN
        oldU = 0
        oldV = 1
        oldShape = 1
    END IF

    IF oldShape < 1.0 THEN
        pushScale = 1.0 / SQR(oldShape)
        pushLong = oldU * gTunnelRock.radLen * (pushScale + TUNNEL_ROCK_PUSH_PAD / gTunnelRock.radLen)
        pushSide = oldV * gTunnelRock.radSide * (pushScale + TUNNEL_ROCK_PUSH_PAD / gTunnelRock.radSide)
        gCarWorldX = gTunnelRock.centerX + gTunnelRock.dirX * pushLong + gTunnelRock.faceX * pushSide
        gCarWorldZ = gTunnelRock.centerZ + gTunnelRock.dirZ * pushLong + gTunnelRock.faceZ * pushSide
    END IF

    FindNearestTrack gCarWorldX, gCarWorldZ, gCarRoadX, gRoadHalf, roadYVal, gNearestIndex
    gCarX = gCarRoadX
END SUB



' Sub ResolveTunnelCollision: drzi formuli uvnitr tuneloveho profilu.
' Kolize zatim resi jen bocni steny; strop neni fyzicka prekazka.

SUB ResolveTunnelCollision (oldX AS SINGLE, oldY AS SINGLE, oldZ AS SINGLE, oldSpeed AS SINGLE, oldVertSpeed AS SINGLE)
    DIM sideVal AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM nearIndex AS LONG
    DIM nextIndex AS LONG
    DIM axVal AS SINGLE
    DIM azVal AS SINGLE
    DIM bxVal AS SINGLE
    DIM bzVal AS SINGLE
    DIM segDx AS SINGLE
    DIM segDz AS SINGLE
    DIM segLenSq AS SINGLE
    DIM tVal AS SINGLE
    DIM closeX AS SINGLE
    DIM closeZ AS SINGLE
    DIM wallLimit AS SINGLE
    DIM sideSign AS SINGLE
    DIM groundYVal AS SINGLE
    DIM tunnelTop AS SINGLE
    DIM rockLong AS SINGLE
    DIM rockSide AS SINGLE

    IF TUNNEL_TEST_ON = 0 THEN EXIT SUB
    IF trackCount < 2 THEN EXIT SUB
    IF gCarDriveMode = DRIVE_BRIDGE THEN EXIT SUB

    ResolveRockCollision oldX, oldY, oldZ, oldSpeed, oldVertSpeed

    IF gCarDriveMode = DRIVE_TUNNEL AND gCarDriveZoneId <> 0 THEN
        FindNearestTrackSpan gCarWorldX, gCarWorldZ, TUNNEL_A_START, TUNNEL_A_END, sideVal, halfVal, roadYVal, nearIndex
        roadYVal = gCarDriveYLock
    ELSE
        FindNearestTrack gCarWorldX, gCarWorldZ, sideVal, halfVal, roadYVal, nearIndex
    END IF
    IF nearIndex < TUNNEL_A_START OR nearIndex >= TUNNEL_A_END THEN EXIT SUB

    ' Mimo vlastni skalni teleso nesmi tunel delat neviditelnou zed.
    ' U portalu se tedy da sjet z vozovky na travu; tvrda bocni kolize
    ' zacina az tam, kde silnice skutecne prochazi elipsoidem.
    IF gTunnelRock.active = 0 THEN InitTunnelRock
    IF gTunnelRock.active THEN
        RockLocalPos gCarWorldX, gCarWorldZ, rockLong, rockSide
        IF ABS(rockLong) > gTunnelRock.radLen + 3.0 THEN EXIT SUB
    END IF

    tunnelTop = roadYVal + TUNNEL_WALL_H + 1.0
    IF gCarWorldY < roadYVal - .75 OR gCarWorldY > tunnelTop THEN EXIT SUB

    wallLimit = halfVal + TUNNEL_SIDE_PAD - TUNNEL_COLLISION_PAD
    IF wallLimit < halfVal + .15 THEN wallLimit = halfVal + .15
    IF ABS(sideVal) <= wallLimit THEN EXIT SUB

    nextIndex = nearIndex + 1
    IF nextIndex >= trackCount THEN nextIndex = 0

    axVal = trackPath(nearIndex).x
    azVal = trackPath(nearIndex).z
    bxVal = trackPath(nextIndex).x
    bzVal = trackPath(nextIndex).z

    segDx = bxVal - axVal
    segDz = bzVal - azVal
    segLenSq = segDx * segDx + segDz * segDz

    IF segLenSq > .0001 THEN
        tVal = ((gCarWorldX - axVal) * segDx + (gCarWorldZ - azVal) * segDz) / segLenSq
        IF tVal < 0 THEN tVal = 0
        IF tVal > 1 THEN tVal = 1
    ELSE
        tVal = 0
    END IF

    closeX = axVal + segDx * tVal
    closeZ = azVal + segDz * tVal
    halfVal = trackPath(nearIndex).halfWidth + (trackPath(nextIndex).halfWidth - trackPath(nearIndex).halfWidth) * tVal
    wallLimit = halfVal + TUNNEL_SIDE_PAD - TUNNEL_COLLISION_PAD
    IF wallLimit < halfVal + .15 THEN wallLimit = halfVal + .15

    IF sideVal < 0 THEN
        sideSign = -1
    ELSE
        sideSign = 1
    END IF

    gCarWorldX = closeX + trackPath(nearIndex).nx * wallLimit * sideSign
    gCarWorldZ = closeZ + trackPath(nearIndex).nz * wallLimit * sideSign
    gCarSpeed = oldSpeed * TUNNEL_SPEED_LOSS
    IF ABS(gCarSpeed) < TUNNEL_STUCK_CUT THEN gCarSpeed = 0
    IF gCarVertSpeed < 0 THEN gCarVertSpeed = oldVertSpeed

    IF gCarDriveMode = DRIVE_TUNNEL AND gCarDriveZoneId <> 0 THEN
        FindNearestTrackSpan gCarWorldX, gCarWorldZ, TUNNEL_A_START, TUNNEL_A_END, gCarRoadX, gRoadHalf, roadYVal, gNearestIndex
        roadYVal = gCarDriveYLock
        gCarWorldY = roadYVal
        gCarVertSpeed = 0
        gCarOnRoad = -1
    ELSE
        FindNearestTrack gCarWorldX, gCarWorldZ, gCarRoadX, gRoadHalf, roadYVal, gNearestIndex
        GetGroundHeightAtWorld gCarWorldX, gCarWorldZ, groundYVal
        IF gCarWorldY < roadYVal + .25 THEN
            gCarWorldY = roadYVal
            gCarVertSpeed = 0
            gCarOnRoad = -1
        ELSEIF gCarWorldY < groundYVal + CAR_GROUND_BIAS THEN
            gCarWorldY = groundYVal + CAR_GROUND_BIAS
        END IF
    END IF
    gCarX = gCarRoadX
END SUB



' Sub DrawTrackGrandstands: kresli vsechny viditelne velke tribuny.

SUB DrawTrackGrandstands
    DIM standIndex AS LONG
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE

    FOR standIndex = 0 TO MAX_TRACK_STANDS - 1
        IF trackStand(standIndex).active THEN
            WorldToLocal trackStand(standIndex).centerX, trackStand(standIndex).centerZ, localX, forwardVal
            IF forwardVal > -120.0 AND forwardVal < 980.0 AND ABS(localX) < 460.0 THEN
                DrawTrackGrandstand standIndex
            END IF
        END IF
    NEXT
END SUB



' Sub InitLakes: vygeneruje jezera a lode na volnych travnatych plochach.

SUB InitLakes
    DIM lakeIndex AS LONG
    DIM pointIndex AS LONG
    DIM triesVal AS LONG
    DIM sideVal AS SINGLE
    DIM offVal AS SINGLE
    DIM cxVal AS SINGLE
    DIM czVal AS SINGLE
    DIM groundYVal AS SINGLE
    DIM sideDist AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM nearIndex AS LONG
    DIM boatIndex AS LONG
    DIM boatCount AS LONG
    DIM shiftA AS SINGLE
    DIM shiftB AS SINGLE
    DIM startLakeIndex AS LONG
    DIM okVal AS _BYTE

    FOR lakeIndex = 0 TO MAX_LAKES - 1
        lakeObj(lakeIndex).active = 0
    NEXT
    FOR boatIndex = 0 TO MAX_LAKE_BOATS - 1
        lakeBoat(boatIndex).active = 0
    NEXT

    boatIndex = 0
    startLakeIndex = 0

    IF gRiverBridgeOn THEN
        lakeObj(0).active = -1
        lakeObj(0).centerX = gRiverCenterX
        lakeObj(0).centerY = gRiverCenterY
        lakeObj(0).centerZ = gRiverCenterZ
        lakeObj(0).dirX = gRiverDirX
        lakeObj(0).dirZ = gRiverDirZ
        lakeObj(0).faceX = gRiverFaceX
        lakeObj(0).faceZ = gRiverFaceZ
        lakeObj(0).halfLen = gRiverHalfLen
        lakeObj(0).halfWid = gRiverHalfWid
        startLakeIndex = 1

        IF boatIndex <= MAX_LAKE_BOATS - 1 THEN
            lakeBoat(boatIndex).active = -1
            lakeBoat(boatIndex).lakeIndex = 0
            lakeBoat(boatIndex).dirX = gRiverDirX
            lakeBoat(boatIndex).dirZ = gRiverDirZ
            lakeBoat(boatIndex).x = gRiverCenterX - gRiverDirX * (gRiverHalfLen * .42)
            lakeBoat(boatIndex).z = gRiverCenterZ - gRiverDirZ * (gRiverHalfLen * .42)
            lakeBoat(boatIndex).y = gRiverCenterY + .10
            lakeBoat(boatIndex).lenVal = 7.8
            lakeBoat(boatIndex).widVal = 2.1
            lakeBoat(boatIndex).bodyH = .55
            lakeBoat(boatIndex).colR = .82
            lakeBoat(boatIndex).colG = .28
            lakeBoat(boatIndex).colB = .18
            boatIndex = boatIndex + 1
        END IF
    END IF

    FOR lakeIndex = startLakeIndex TO MAX_LAKES - 1
        FOR triesVal = 0 TO 20
            pointIndex = (lakeIndex * 83 + triesVal * 37 + 19) MOD trackCount
            IF (triesVal AND 1) = 0 THEN
                sideVal = -1
            ELSE
                sideVal = 1
            END IF
            offVal = trackPath(pointIndex).halfWidth + 52.0 + (lakeIndex MOD 3) * 10.0 + triesVal * 1.4
            cxVal = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sideVal
            czVal = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sideVal
            FindNearestTrackXZ cxVal, czVal, sideDist, halfVal, roadYVal, nearIndex
            IF ABS(sideDist) > halfVal + 50.0 THEN
                RockObjBlocked cxVal, czVal, trackPath(pointIndex).tx, trackPath(pointIndex).tz, 46.0, 30.0, TUNNEL_ROCK_OBJECT_PAD, okVal
                IF okVal = 0 THEN
                    GetGroundHeightAtWorld cxVal, czVal, groundYVal
                    lakeObj(lakeIndex).active = -1
                    lakeObj(lakeIndex).centerX = cxVal
                    lakeObj(lakeIndex).centerY = groundYVal + .04
                    lakeObj(lakeIndex).centerZ = czVal
                    lakeObj(lakeIndex).dirX = trackPath(pointIndex).tx
                    lakeObj(lakeIndex).dirZ = trackPath(pointIndex).tz
                    lakeObj(lakeIndex).faceX = -trackPath(pointIndex).nz
                    lakeObj(lakeIndex).faceZ = trackPath(pointIndex).nx
                    lakeObj(lakeIndex).halfLen = 20.0 + RND * 15.0
                    lakeObj(lakeIndex).halfWid = 12.0 + RND * 9.0
                    EXIT FOR
                END IF
            END IF
        NEXT

        IF lakeObj(lakeIndex).active THEN
            boatCount = 2 + (lakeIndex MOD 2)
            FOR triesVal = 0 TO boatCount - 1
                IF boatIndex <= MAX_LAKE_BOATS - 1 THEN
                    shiftA = (-.55 + triesVal * .55) * lakeObj(lakeIndex).halfLen
                    shiftB = (-.30 + ((triesVal + lakeIndex) MOD 3) * .30) * lakeObj(lakeIndex).halfWid
                    lakeBoat(boatIndex).active = -1
                    lakeBoat(boatIndex).lakeIndex = lakeIndex
                    lakeBoat(boatIndex).dirX = lakeObj(lakeIndex).dirX
                    lakeBoat(boatIndex).dirZ = lakeObj(lakeIndex).dirZ
                    lakeBoat(boatIndex).x = lakeObj(lakeIndex).centerX + lakeObj(lakeIndex).dirX * shiftA + lakeObj(lakeIndex).faceX * shiftB
                    lakeBoat(boatIndex).z = lakeObj(lakeIndex).centerZ + lakeObj(lakeIndex).dirZ * shiftA + lakeObj(lakeIndex).faceZ * shiftB
                    lakeBoat(boatIndex).y = lakeObj(lakeIndex).centerY + .08
                    lakeBoat(boatIndex).lenVal = 3.6 + RND * 2.0
                    lakeBoat(boatIndex).widVal = 1.4 + RND * .6
                    lakeBoat(boatIndex).bodyH = .45 + RND * .18
                    lakeBoat(boatIndex).colR = .72 + RND * .24
                    lakeBoat(boatIndex).colG = .18 + RND * .54
                    lakeBoat(boatIndex).colB = .16 + RND * .64
                    boatIndex = boatIndex + 1
                END IF
            NEXT
        END IF
    NEXT
END SUB



' Sub DrawLakes: kresli viditelna jezera a lode.

SUB DrawLakes
    DIM lakeIndex AS LONG
    DIM boatIndex AS LONG
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE

    FOR lakeIndex = 0 TO MAX_LAKES - 1
        IF lakeObj(lakeIndex).active THEN
            WorldToLocal lakeObj(lakeIndex).centerX, lakeObj(lakeIndex).centerZ, localX, forwardVal
            IF forwardVal > -80.0 AND forwardVal < 1100.0 AND ABS(localX) < 520.0 THEN
                DrawLake lakeIndex
            END IF
        END IF
    NEXT

    FOR boatIndex = 0 TO MAX_LAKE_BOATS - 1
        IF lakeBoat(boatIndex).active THEN
            WorldToLocal lakeBoat(boatIndex).x, lakeBoat(boatIndex).z, localX, forwardVal
            IF forwardVal > -80.0 AND forwardVal < 1100.0 AND ABS(localX) < 520.0 THEN
                DrawLakeBoat boatIndex
            END IF
        END IF
    NEXT
END SUB



' Sub DrawLake: kresli hladinu jednoho jezera a jeho breh.

SUB DrawLake (lakeIndex AS LONG)
    DIM cx AS SINGLE
    DIM cz AS SINGLE
    DIM dx AS SINGLE
    DIM dz AS SINGLE
    DIM fx AS SINGLE
    DIM fz AS SINGLE
    DIM halfLen AS SINGLE
    DIM halfWid AS SINGLE
    DIM yVal AS SINGLE
    DIM wx0 AS SINGLE
    DIM wz0 AS SINGLE
    DIM wx1 AS SINGLE
    DIM wz1 AS SINGLE
    DIM wx2 AS SINGLE
    DIM wz2 AS SINGLE
    DIM wx3 AS SINGLE
    DIM wz3 AS SINGLE
    DIM vx0 AS SINGLE
    DIM vz0 AS SINGLE
    DIM vx1 AS SINGLE
    DIM vz1 AS SINGLE
    DIM vx2 AS SINGLE
    DIM vz2 AS SINGLE
    DIM vx3 AS SINGLE
    DIM vz3 AS SINGLE

    cx = lakeObj(lakeIndex).centerX
    cz = lakeObj(lakeIndex).centerZ
    dx = lakeObj(lakeIndex).dirX
    dz = lakeObj(lakeIndex).dirZ
    fx = lakeObj(lakeIndex).faceX
    fz = lakeObj(lakeIndex).faceZ
    halfLen = lakeObj(lakeIndex).halfLen
    halfWid = lakeObj(lakeIndex).halfWid
    yVal = lakeObj(lakeIndex).centerY - gCarWorldY

    wx0 = cx - dx * halfLen - fx * halfWid
    wz0 = cz - dz * halfLen - fz * halfWid
    wx1 = cx + dx * halfLen - fx * halfWid
    wz1 = cz + dz * halfLen - fz * halfWid
    wx2 = cx + dx * halfLen + fx * halfWid
    wz2 = cz + dz * halfLen + fz * halfWid
    wx3 = cx - dx * halfLen + fx * halfWid
    wz3 = cz - dz * halfLen + fz * halfWid

    WorldToView wx0, wz0, vx0, vz0
    WorldToView wx1, wz1, vx1, vz1
    WorldToView wx2, wz2, vx2, vz2
    WorldToView wx3, wz3, vx3, vz3

    _GLDISABLE _GL_TEXTURE_2D
    DrawBlock3D cx, lakeObj(lakeIndex).centerY - .08, cz, dx, dz, halfLen * 2 + 3.2, halfWid * 2 + 3.2, .06, .52, .44, .22
    _GLCOLOR4F .12, .38, .72, .88
    _GLBEGIN _GL_QUADS
    _GLVERTEX3F vx0, yVal, vz0
    _GLVERTEX3F vx1, yVal, vz1
    _GLVERTEX3F vx2, yVal, vz2
    _GLVERTEX3F vx3, yVal, vz3
    _GLEND

    _GLCOLOR3F .18, .46, .82
    _GLBEGIN _GL_LINE_LOOP
    _GLVERTEX3F vx0, yVal + .02, vz0
    _GLVERTEX3F vx1, yVal + .02, vz1
    _GLVERTEX3F vx2, yVal + .02, vz2
    _GLVERTEX3F vx3, yVal + .02, vz3
    _GLEND
END SUB



' Sub DrawLakeBoat: kresli jednu hranatou lod na hladine.

SUB DrawLakeBoat (boatIndex AS LONG)
    DrawBlock3D lakeBoat(boatIndex).x, lakeBoat(boatIndex).y, lakeBoat(boatIndex).z, lakeBoat(boatIndex).dirX, lakeBoat(boatIndex).dirZ, lakeBoat(boatIndex).lenVal, lakeBoat(boatIndex).widVal, lakeBoat(boatIndex).bodyH, lakeBoat(boatIndex).colR, lakeBoat(boatIndex).colG, lakeBoat(boatIndex).colB
    DrawBlock3D lakeBoat(boatIndex).x, lakeBoat(boatIndex).y + lakeBoat(boatIndex).bodyH, lakeBoat(boatIndex).z, lakeBoat(boatIndex).dirX, lakeBoat(boatIndex).dirZ, lakeBoat(boatIndex).lenVal * .48, lakeBoat(boatIndex).widVal * .44, .34, .90, .90, .92
END SUB



' Sub DrawTrackGrandstand: kresli jednu velkou tribunu se sedadly, divaky a bocnimi stenami.

SUB DrawTrackGrandstand (standIndex AS LONG)
    DIM baseY AS SINGLE
    DIM rowIndex AS LONG
    DIM segIndex AS LONG
    DIM rowDepth AS SINGLE
    DIM rowRise AS SINGLE
    DIM rowCenterX AS SINGLE
    DIM rowCenterZ AS SINGLE
    DIM seatSegLen AS SINGLE
    DIM segShift AS SINGLE
    DIM aisleGap AS SINGLE
    DIM viewerIndex AS LONG
    DIM viewerShift AS SINGLE
    DIM viewerX AS SINGLE
    DIM viewerZ AS SINGLE
    DIM colR AS SINGLE
    DIM colG AS SINGLE
    DIM colB AS SINGLE
    DIM baseTop AS SINGLE
    DIM roofX AS SINGLE
    DIM roofZ AS SINGLE

    IF standIndex < 0 OR standIndex >= MAX_TRACK_STANDS THEN EXIT SUB
    IF trackStand(standIndex).active = 0 THEN EXIT SUB

    baseY = trackStand(standIndex).centerY + PARKING_SKIN_BIAS
    baseTop = STAND_BASE_HEIGHT - 1.2

    ' Triple-height sunken concrete base.  Big and brutal, but still off the road.
    DrawBlock3D trackStand(standIndex).centerX, baseY - 1.20, trackStand(standIndex).centerZ, trackStand(standIndex).dirX, trackStand(standIndex).dirZ, trackStand(standIndex).halfLen * 2, trackStand(standIndex).baseDepth, STAND_BASE_HEIGHT, .66, .66, .68

    ' Worn spectator grass zone in front of the stand and low fence line.
    DrawBlock3D trackStand(standIndex).centerX + trackStand(standIndex).faceX * (trackStand(standIndex).baseDepth * .66), baseY - .04, trackStand(standIndex).centerZ + trackStand(standIndex).faceZ * (trackStand(standIndex).baseDepth * .66), trackStand(standIndex).dirX, trackStand(standIndex).dirZ, trackStand(standIndex).halfLen * 2 + 5.0, 3.8, .05, .46, .42, .24
    DrawBlock3D trackStand(standIndex).centerX + trackStand(standIndex).faceX * (trackStand(standIndex).baseDepth * .95), baseY + .05, trackStand(standIndex).centerZ + trackStand(standIndex).faceZ * (trackStand(standIndex).baseDepth * .95), trackStand(standIndex).dirX, trackStand(standIndex).dirZ, trackStand(standIndex).halfLen * 2 + 2.0, .24, 1.15, .72, .72, .74

    ' Side walls.
    DrawBlock3D trackStand(standIndex).centerX + trackStand(standIndex).dirX * (trackStand(standIndex).halfLen - .45), baseY + 3.2, trackStand(standIndex).centerZ + trackStand(standIndex).dirZ * (trackStand(standIndex).halfLen - .45), trackStand(standIndex).faceX, trackStand(standIndex).faceZ, trackStand(standIndex).baseDepth * .88, .34, 10.0, .58, .58, .62
    DrawBlock3D trackStand(standIndex).centerX - trackStand(standIndex).dirX * (trackStand(standIndex).halfLen - .45), baseY + 3.2, trackStand(standIndex).centerZ - trackStand(standIndex).dirZ * (trackStand(standIndex).halfLen - .45), trackStand(standIndex).faceX, trackStand(standIndex).faceZ, trackStand(standIndex).baseDepth * .88, .34, 10.0, .58, .58, .62

    seatSegLen = trackStand(standIndex).halfLen * .58
    aisleGap = 2.2

    FOR rowIndex = 0 TO trackStand(standIndex).seatRows - 1
        rowDepth = trackStand(standIndex).baseDepth * .34 - rowIndex * 1.22
        rowRise = baseTop + 1.05 + rowIndex * (.78 * STAND_HEIGHT_SCALE)
        rowCenterX = trackStand(standIndex).centerX + trackStand(standIndex).faceX * rowDepth
        rowCenterZ = trackStand(standIndex).centerZ + trackStand(standIndex).faceZ * rowDepth

        FOR segIndex = -1 TO 1
            segShift = segIndex * (seatSegLen + aisleGap) * .5
            SELECT CASE (rowIndex + segIndex + 6) MOD 6
                CASE 0
                    colR = .92: colG = .20: colB = .20
                CASE 1
                    colR = .20: colG = .36: colB = .94
                CASE 2
                    colR = .94: colG = .82: colB = .22
                CASE 3
                    colR = .18: colG = .74: colB = .34
                CASE 4
                    colR = .92: colG = .50: colB = .16
                CASE ELSE
                    colR = .74: colG = .26: colB = .88
            END SELECT

            ' Long seat beam and thinner backrest, interrupted by aisles.
            DrawBlock3D rowCenterX + trackStand(standIndex).dirX * segShift, baseY + rowRise, rowCenterZ + trackStand(standIndex).dirZ * segShift, trackStand(standIndex).dirX, trackStand(standIndex).dirZ, seatSegLen, .72, .26, colR, colG, colB
            DrawBlock3D rowCenterX + trackStand(standIndex).dirX * segShift + trackStand(standIndex).faceX * .42, baseY + rowRise + .28, rowCenterZ + trackStand(standIndex).dirZ * segShift + trackStand(standIndex).faceZ * .42, trackStand(standIndex).dirX, trackStand(standIndex).dirZ, seatSegLen, .18, .82, colR * .82, colG * .82, colB * .82
        NEXT

        ' Colorful spectator blocks.
        FOR viewerIndex = -5 TO 5
            IF viewerIndex <> -1 AND viewerIndex <> 0 AND viewerIndex <> 1 THEN
                viewerShift = viewerIndex * 2.55
                viewerX = rowCenterX + trackStand(standIndex).dirX * viewerShift - trackStand(standIndex).faceX * .10
                viewerZ = rowCenterZ + trackStand(standIndex).dirZ * viewerShift - trackStand(standIndex).faceZ * .10
                colR = .25 + ((rowIndex + viewerIndex + 11) MOD 5) * .14
                colG = .20 + ((rowIndex + viewerIndex + 9) MOD 4) * .18
                colB = .26 + ((rowIndex + viewerIndex + 7) MOD 6) * .10
                DrawBlock3D viewerX, baseY + rowRise + .38, viewerZ, trackStand(standIndex).dirX, trackStand(standIndex).dirZ, .42, .42, 1.28, colR, colG, colB
            END IF
        NEXT
    NEXT

    ' High rear wall / spine and a shallow roof strip: this sells the scale.
    DrawBlock3D trackStand(standIndex).centerX - trackStand(standIndex).faceX * (trackStand(standIndex).baseDepth * .5 - .55), baseY + 13.6, trackStand(standIndex).centerZ - trackStand(standIndex).faceZ * (trackStand(standIndex).baseDepth * .5 - .55), trackStand(standIndex).dirX, trackStand(standIndex).dirZ, trackStand(standIndex).halfLen * 2 + 1.6, .48, 11.2, .46, .46, .50

    roofX = trackStand(standIndex).centerX - trackStand(standIndex).faceX * (trackStand(standIndex).baseDepth * .18)
    roofZ = trackStand(standIndex).centerZ - trackStand(standIndex).faceZ * (trackStand(standIndex).baseDepth * .18)
    DrawBlock3D roofX, baseY + 23.9, roofZ, trackStand(standIndex).dirX, trackStand(standIndex).dirZ, trackStand(standIndex).halfLen * 2 + 4.0, trackStand(standIndex).baseDepth * .72, .55, .30, .31, .34

    DrawTrackFence trackStand(standIndex).centerX + trackStand(standIndex).faceX * (trackStand(standIndex).baseDepth * .5 + STAND_FENCE_GAP * .45), baseY - .02, trackStand(standIndex).centerZ + trackStand(standIndex).faceZ * (trackStand(standIndex).baseDepth * .5 + STAND_FENCE_GAP * .45), trackStand(standIndex).dirX, trackStand(standIndex).dirZ, trackStand(standIndex).faceX, trackStand(standIndex).faceZ, trackStand(standIndex).halfLen * 2 + 2.0
END SUB



' Sub DrawTrackFence: jednoduchy drateny plot pred tribunou.

SUB DrawTrackFence (cxVal AS SINGLE, cyVal AS SINGLE, czVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, faceX AS SINGLE, faceZ AS SINGLE, lenVal AS SINGLE)
    DIM postIndex AS LONG
    DIM postCount AS LONG
    DIM lineIndex AS LONG
    DIM lineCount AS LONG
    DIM shiftVal AS SINGLE

    IF lenVal < 2.0 THEN EXIT SUB

    postCount = INT(lenVal / STAND_FENCE_POST_STEP + .5)
    IF postCount < 2 THEN postCount = 2
    lineCount = postCount * 2
    IF lineCount < 4 THEN lineCount = 4

    DrawBlock3D cxVal, cyVal + 1.00, czVal, dirX, dirZ, lenVal, .08, .10, .56, .56, .58
    DrawBlock3D cxVal, cyVal + STAND_FENCE_HEIGHT - .12, czVal, dirX, dirZ, lenVal, .08, .10, .60, .60, .62

    FOR postIndex = 0 TO postCount
        shiftVal = -lenVal * .5 + postIndex * (lenVal / postCount)
        DrawBlock3D cxVal + dirX * shiftVal, cyVal, czVal + dirZ * shiftVal, faceX, faceZ, .12, .12, STAND_FENCE_HEIGHT, .46, .46, .48
    NEXT

    FOR lineIndex = 0 TO lineCount
        shiftVal = -lenVal * .5 + lineIndex * (lenVal / lineCount)
        DrawBlock3D cxVal + dirX * shiftVal, cyVal + .16, czVal + dirZ * shiftVal, faceX, faceZ, .025, .025, STAND_FENCE_HEIGHT - .32, .35, .35, .37
    NEXT
END SUB




' Sub CityFootprintGround: vzorkuje teren pod celou plochou domu.
' Pouziva se pro masivni zaklad, aby budovy nelevitovaly nad nerovnym terenem.

SUB CityFootprintGround (cxVal AS SINGLE, czVal AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, minGround AS SINGLE, maxGround AS SINGLE)
    DIM sampleIndex AS LONG
    DIM pxVal AS SINGLE
    DIM pzVal AS SINGLE
    DIM groundVal AS SINGLE
    DIM offX AS SINGLE
    DIM offZ AS SINGLE
    DIM halfLen AS SINGLE
    DIM halfWid AS SINGLE

    halfLen = lenVal * .5
    halfWid = widVal * .5
    minGround = 1000000.0
    maxGround = -1000000.0

    FOR sampleIndex = 0 TO 8
        SELECT CASE sampleIndex
            CASE 0
                offX = 0: offZ = 0
            CASE 1
                offX = -halfLen: offZ = -halfWid
            CASE 2
                offX = halfLen: offZ = -halfWid
            CASE 3
                offX = halfLen: offZ = halfWid
            CASE 4
                offX = -halfLen: offZ = halfWid
            CASE 5
                offX = -halfLen: offZ = 0
            CASE 6
                offX = halfLen: offZ = 0
            CASE 7
                offX = 0: offZ = -halfWid
            CASE ELSE
                offX = 0: offZ = halfWid
        END SELECT

        pxVal = cxVal + offX
        pzVal = czVal + offZ
        GetGroundHeightAtWorld pxVal, pzVal, groundVal
        IF groundVal < minGround THEN minGround = groundVal
        IF groundVal > maxGround THEN maxGround = groundVal
    NEXT

    IF minGround > maxGround THEN
        GetGroundHeightAtWorld cxVal, czVal, groundVal
        minGround = groundVal
        maxGround = groundVal
    END IF
END SUB


' Sub InitCitySkyline: vygeneruje vzdalenou mestskou kulisu.

SUB InitCitySkyline
    DIM towerIndex AS LONG
    DIM thetaVal AS SINGLE
    DIM radX AS SINGLE
    DIM radZ AS SINGLE
    DIM sideDist AS SINGLE
    DIM halfVal AS SINGLE
    DIM roadYVal AS SINGLE
    DIM nearIndex AS LONG
    DIM triesVal AS LONG
    DIM towerGroundY AS SINGLE
    DIM towerMaxY AS SINGLE
    DIM okVal AS _BYTE

    FOR towerIndex = 0 TO MAX_CITY_TOWERS - 1
        cityTower(towerIndex).active = 0
    NEXT

    FOR towerIndex = 0 TO MAX_CITY_TOWERS - 1
        FOR triesVal = 0 TO 12
            thetaVal = (towerIndex / MAX_CITY_TOWERS) * PI_VAL * 2.0 + RND * .24
            radX = 1680.0 + RND * 420.0
            radZ = 1280.0 + RND * 360.0
            cityTower(towerIndex).x = COS(thetaVal) * radX
            cityTower(towerIndex).z = SIN(thetaVal) * radZ
            FindNearestTrackXZ cityTower(towerIndex).x, cityTower(towerIndex).z, sideDist, halfVal, roadYVal, nearIndex
            IF ABS(sideDist) > halfVal + 150.0 THEN EXIT FOR
        NEXT

        cityTower(towerIndex).lenVal = 18.0 + RND * 28.0
        cityTower(towerIndex).widVal = 16.0 + RND * 24.0
        cityTower(towerIndex).hVal = 62.0 + RND * 92.0
        RockObjBlocked cityTower(towerIndex).x, cityTower(towerIndex).z, 1, 0, cityTower(towerIndex).lenVal + 12.0, cityTower(towerIndex).widVal + 12.0, TUNNEL_ROCK_OBJECT_PAD, okVal
        IF okVal = 0 THEN
            cityTower(towerIndex).colR = .24 + RND * .22
            cityTower(towerIndex).colG = .26 + RND * .24
            cityTower(towerIndex).colB = .30 + RND * .28
            cityTower(towerIndex).active = -1
            CityFootprintGround cityTower(towerIndex).x, cityTower(towerIndex).z, cityTower(towerIndex).lenVal + 12.0, cityTower(towerIndex).widVal + 12.0, towerGroundY, towerMaxY
            AddWorldCollider cityTower(towerIndex).x, cityTower(towerIndex).z, 1, 0, cityTower(towerIndex).lenVal + 2.0, cityTower(towerIndex).widVal + 2.0, towerGroundY - .5, towerMaxY + cityTower(towerIndex).hVal + 1.0
        END IF
    NEXT
END SUB



' Sub DrawCitySkyline: kresli vzdalenou mestskou kulisu s LOD optimalizaci.

SUB DrawCitySkyline
    DIM towerIndex AS LONG
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM groundYVal AS SINGLE
    DIM maxGroundY AS SINGLE
    DIM foundH AS SINGLE

    _GLDISABLE _GL_TEXTURE_2D

    FOR towerIndex = 0 TO MAX_CITY_TOWERS - 1
        IF cityTower(towerIndex).active THEN
            WorldToLocal cityTower(towerIndex).x, cityTower(towerIndex).z, localX, forwardVal
            IF forwardVal > 80.0 AND forwardVal < 1350.0 AND ABS(localX) < 720.0 THEN
                CityFootprintGround cityTower(towerIndex).x, cityTower(towerIndex).z, cityTower(towerIndex).lenVal + 12.0, cityTower(towerIndex).widVal + 12.0, groundYVal, maxGroundY

                IF forwardVal < 820.0 AND ABS(localX) < 500.0 THEN
                    DrawCityTower towerIndex, groundYVal
                ELSE
                    ' Far skyline LOD: keep tall buildings visible, but do not draw the full district,
                    ' textured overlays, every car, every window and every bench at long distance.
                    foundH = maxGroundY - groundYVal + .45
                    IF foundH < .30 THEN foundH = .30
                    DrawBlock3D cityTower(towerIndex).x, groundYVal - .22, cityTower(towerIndex).z, 1, 0, cityTower(towerIndex).lenVal + 9.0, cityTower(towerIndex).widVal + 9.0, foundH, .34, .34, .34
                    DrawBlock3D cityTower(towerIndex).x, maxGroundY, cityTower(towerIndex).z, 1, 0, cityTower(towerIndex).lenVal, cityTower(towerIndex).widVal, cityTower(towerIndex).hVal, cityTower(towerIndex).colR, cityTower(towerIndex).colG, cityTower(towerIndex).colB
                    DrawBlock3D cityTower(towerIndex).x, maxGroundY + cityTower(towerIndex).hVal, cityTower(towerIndex).z, 1, 0, cityTower(towerIndex).lenVal * .75, cityTower(towerIndex).widVal * .75, 1.4, .72, .74, .78
                END IF
            END IF
        END IF
    NEXT
END SUB



' Sub DrawCityTower: kresli jeden dum, jeho fasadu, okoli, auta, chodniky a lavicky.

SUB DrawCityTower (towerIndex AS LONG, groundYVal AS SINGLE)
    DIM cxVal AS SINGLE
    DIM czVal AS SINGLE
    DIM lenVal AS SINGLE
    DIM widVal AS SINGLE
    DIM hVal AS SINGLE
    DIM parkSign AS SINGLE
    DIM lotCX AS SINGLE
    DIM lotCZ AS SINGLE
    DIM lotLen AS SINGLE
    DIM lotWid AS SINGLE
    DIM rowIndex AS LONG
    DIM colIndex AS LONG
    DIM carIndex AS LONG
    DIM slotX AS SINGLE
    DIM slotZ AS SINGLE
    DIM winY AS SINGLE
    DIM winX AS SINGLE
    DIM sideZ AS SINGLE
    DIM sideX AS SINGLE
    DIM carR AS SINGLE
    DIM carG AS SINGLE
    DIM carB AS SINGLE
    DIM balcY AS SINGLE
    DIM pathCZ AS SINGLE
    DIM typeVal AS LONG
    DIM roadCZ AS SINGLE
    DIM sideRoadX AS SINGLE
    DIM secIndex AS LONG
    DIM secCX AS SINGLE
    DIM secLen AS SINGLE
    DIM secH AS SINGLE
    DIM facadeOff AS SINGLE
    DIM sideOff AS SINGLE
    DIM houseIndex AS LONG
    DIM houseCX AS SINGLE
    DIM houseCZ AS SINGLE
    DIM houseLen AS SINGLE
    DIM houseWid AS SINGLE
    DIM houseH AS SINGLE
    DIM decoR AS SINGLE
    DIM decoG AS SINGLE
    DIM decoB AS SINGLE
    DIM stripeX AS SINGLE
    DIM minGroundY AS SINGLE
    DIM maxGroundY AS SINGLE
    DIM foundH AS SINGLE

    cxVal = cityTower(towerIndex).x
    czVal = cityTower(towerIndex).z
    lenVal = cityTower(towerIndex).lenVal
    widVal = cityTower(towerIndex).widVal
    hVal = cityTower(towerIndex).hVal
    typeVal = towerIndex MOD 4
    facadeOff = .30
    sideOff = .30

    IF (towerIndex AND 1) = 0 THEN
        parkSign = 1
    ELSE
        parkSign = -1
    END IF

    lotLen = lenVal + 10.0
    lotWid = 9.0
    lotCX = cxVal
    lotCZ = czVal + parkSign * (widVal * .5 + 9.8)
    pathCZ = czVal + parkSign * (widVal * .5 + 3.6)
    roadCZ = czVal + parkSign * (widVal * .5 + 16.5)
    sideRoadX = cxVal - lenVal * .5 - 8.8

    CityFootprintGround cxVal, czVal, lenVal + 40.0, widVal + 46.0, minGroundY, maxGroundY
    foundH = maxGroundY - minGroundY + .55
    IF foundH < .35 THEN foundH = .35
    DrawBlock3D cxVal, minGroundY - .30, czVal, 1, 0, lenVal + 42.0, widVal + 48.0, foundH, .31, .31, .32
    groundYVal = maxGroundY

    ' Streets and plots around the buildings.
    DrawBlock3D cxVal, groundYVal - .05, roadCZ, 1, 0, lenVal + 30.0, 6.8, .07, .17, .17, .19
    DrawBlock3D sideRoadX, groundYVal - .05, czVal, 0, 1, 7.0, widVal + 26.0, .07, .17, .17, .19
    DrawBlock3D cxVal, groundYVal - .03, czVal, 1, 0, lenVal + 7.0, widVal + 7.0, .09, .70, .70, .70
    DrawBlock3D cxVal, groundYVal - .02, pathCZ, 0, 1, 5.6, 2.0, .05, .60, .60, .60
    DrawBlock3D lotCX, groundYVal - .03, lotCZ, 1, 0, lotLen, lotWid, .06, .24, .24, .25

    FOR colIndex = -3 TO 3
        stripeX = lotCX + colIndex * ((lotLen - 6.0) / 7.0)
        DrawBlock3D stripeX, groundYVal + .05, lotCZ - 2.55, 0, 1, 1.8, .10, .03, .92, .92, .90
        DrawBlock3D stripeX, groundYVal + .05, lotCZ + 2.55, 0, 1, 1.8, .10, .03, .92, .92, .90
    NEXT

    ' Cheap static street furniture between houses: sidewalks, lamps and trash bins.
    FOR colIndex = -2 TO 2
        stripeX = cxVal + colIndex * ((lenVal + 22.0) / 4.0)
        DrawBlock3D stripeX, groundYVal + .03, roadCZ - parkSign * 4.55, 1, 0, 4.4, .95, .07, .66, .66, .64
        DrawBlock3D stripeX, groundYVal + .03, roadCZ + parkSign * 4.55, 1, 0, 4.4, .95, .07, .66, .66, .64
        DrawBlock3D stripeX - 1.55, groundYVal, pathCZ, 1, 0, .18, .18, 4.2, .30, .30, .32
        DrawBlock3D stripeX - 1.15, groundYVal + 4.2, pathCZ + parkSign * .28, 1, 0, 1.15, .22, .22, .95, .86, .52
        IF (colIndex AND 1) = 0 THEN
            DrawBlock3D stripeX + 1.25, groundYVal, pathCZ - parkSign * 1.05, 1, 0, .78, .58, 1.05, .12, .32, .14
            DrawBlock3D stripeX + 1.25, groundYVal + 1.05, pathCZ - parkSign * 1.05, 1, 0, .84, .64, .08, .08, .08, .08
        ELSE
            DrawBlock3D stripeX + 1.10, groundYVal, pathCZ - parkSign * 1.05, 1, 0, .70, .54, .95, .30, .30, .32
            DrawBlock3D stripeX + 1.10, groundYVal + .95, pathCZ - parkSign * 1.05, 1, 0, .78, .62, .08, .12, .12, .12
        END IF
    NEXT

    SELECT CASE typeVal
        CASE 0
            ' Office tower with curtain-wall style windows.
            DrawBlock3D cxVal, groundYVal, czVal, 1, 0, lenVal, widVal, hVal, cityTower(towerIndex).colR * .85, cityTower(towerIndex).colG * .88, cityTower(towerIndex).colB * 1.04
            DrawTexBox cxVal, groundYVal, czVal, 1, 0, lenVal, widVal, hVal, TEX_HOUSE0
            DrawBlock3D cxVal, groundYVal + 6.0, czVal, 1, 0, lenVal * .90, widVal * .90, hVal * .14, .36, .38, .42
            DrawBlock3D cxVal, groundYVal + hVal, czVal, 1, 0, lenVal * .72, widVal * .72, 1.6, .72, .74, .78
            FOR rowIndex = 0 TO 6
                winY = groundYVal + 4.2 + rowIndex * ((hVal - 10.0) / 7.0)
                FOR colIndex = -2 TO 2
                    winX = cxVal + colIndex * (lenVal * .13)
                    DrawBlock3D winX, winY, czVal + parkSign * (widVal * .5 + facadeOff), 1, 0, 1.35, .14, 1.35, .18, .34, .62
                    DrawBlock3D winX, winY, czVal - parkSign * (widVal * .5 + facadeOff), 1, 0, 1.35, .14, 1.35, .16, .28, .50
                NEXT
            NEXT
            FOR rowIndex = 0 TO 5
                winY = groundYVal + 5.0 + rowIndex * ((hVal - 12.0) / 6.0)
                FOR colIndex = -2 TO 2
                    sideZ = czVal + colIndex * (widVal * .16)
                    DrawBlock3D cxVal + lenVal * .5 + sideOff, winY, sideZ, 0, 1, 1.2, .14, 1.2, .18, .30, .54
                    DrawBlock3D cxVal - lenVal * .5 - sideOff, winY, sideZ, 0, 1, 1.2, .14, 1.2, .18, .30, .54
                NEXT
            NEXT
            DrawBlock3D cxVal, groundYVal, czVal + parkSign * (widVal * .5 + .28), 1, 0, 2.5, .18, 3.4, .26, .16, .08
            DrawBlock3D cxVal, groundYVal + 3.1, czVal + parkSign * (widVal * .5 + .90), 1, 0, 4.2, 1.0, .20, .34, .34, .36

        CASE 1
            ' Residential balcony tower.
            DrawBlock3D cxVal, groundYVal, czVal, 1, 0, lenVal * .92, widVal * .94, hVal * .96, cityTower(towerIndex).colR * 1.02, cityTower(towerIndex).colG * .98, cityTower(towerIndex).colB * .96
            DrawTexBox cxVal, groundYVal, czVal, 1, 0, lenVal * .92, widVal * .94, hVal * .96, TEX_HOUSE1
            DrawBlock3D cxVal, groundYVal + hVal * .96, czVal, 1, 0, lenVal * .68, widVal * .68, 1.4, .74, .74, .76
            FOR rowIndex = 0 TO 5
                winY = groundYVal + 4.3 + rowIndex * ((hVal * .96 - 10.0) / 6.0)
                FOR colIndex = -2 TO 2
                    winX = cxVal + colIndex * (lenVal * .18)
                    DrawBlock3D winX, winY, czVal - parkSign * (widVal * .5 + facadeOff), 1, 0, 1.75, .14, 1.35, .18, .28, .48
                NEXT
            NEXT
            FOR rowIndex = 0 TO 4
                balcY = groundYVal + 8.4 + rowIndex * ((hVal * .96 - 16.0) / 5.0)
                DrawBlock3D cxVal, balcY, czVal + parkSign * (widVal * .5 + 1.05), 1, 0, lenVal * .64, 1.3, .18, .68, .68, .70
                DrawBlock3D cxVal, balcY + .22, czVal + parkSign * (widVal * .5 + 1.52), 1, 0, lenVal * .62, .10, .86, .42, .42, .44
                FOR colIndex = -2 TO 2
                    winX = cxVal + colIndex * (lenVal * .18)
                    DrawBlock3D winX, balcY - 2.4, czVal + parkSign * (widVal * .5 + facadeOff), 1, 0, 1.55, .14, 1.25, .20, .34, .58
                NEXT
            NEXT
            FOR rowIndex = 0 TO 4
                winY = groundYVal + 5.0 + rowIndex * ((hVal * .96 - 12.0) / 5.0)
                FOR colIndex = -2 TO 2
                    sideZ = czVal + colIndex * (widVal * .16)
                    DrawBlock3D cxVal + lenVal * .5 + sideOff, winY, sideZ, 0, 1, 1.3, .14, 1.2, .18, .30, .52
                    DrawBlock3D cxVal - lenVal * .5 - sideOff, winY, sideZ, 0, 1, 1.3, .14, 1.2, .18, .30, .52
                NEXT
            NEXT
            DrawBlock3D cxVal, groundYVal, czVal + parkSign * (widVal * .5 + .28), 1, 0, 2.2, .18, 3.2, .28, .16, .08

        CASE 2
            ' Hotel / mixed-use stepped tower.
            DrawBlock3D cxVal, groundYVal, czVal, 1, 0, lenVal * 1.12, widVal * 1.08, 9.0, cityTower(towerIndex).colR * 1.06, cityTower(towerIndex).colG * 1.04, cityTower(towerIndex).colB * .98
            DrawTexBox cxVal, groundYVal, czVal, 1, 0, lenVal * 1.12, widVal * 1.08, 9.0, TEX_HOUSE2
            DrawBlock3D cxVal, groundYVal + 9.0, czVal, 1, 0, lenVal * .72, widVal * .72, hVal * .76, cityTower(towerIndex).colR * .92, cityTower(towerIndex).colG * .94, cityTower(towerIndex).colB * 1.08
            DrawTexBox cxVal, groundYVal + 9.0, czVal, 1, 0, lenVal * .72, widVal * .72, hVal * .76, TEX_HOUSE2
            DrawBlock3D cxVal, groundYVal + 9.0 + hVal * .76, czVal, 1, 0, lenVal * .54, widVal * .54, 1.5, .78, .78, .82
            FOR rowIndex = 0 TO 6
                winY = groundYVal + 4.0 + rowIndex * ((hVal * .76 + 3.0) / 7.0)
                FOR colIndex = -2 TO 2
                    winX = cxVal + colIndex * (lenVal * .15)
                    DrawBlock3D winX, winY, czVal + parkSign * (widVal * .36 + facadeOff), 1, 0, 1.4, .14, 1.35, .22, .38, .66
                    DrawBlock3D winX, winY, czVal - parkSign * (widVal * .36 + facadeOff), 1, 0, 1.4, .14, 1.35, .20, .30, .52
                NEXT
            NEXT
            DrawBlock3D cxVal, groundYVal + 3.0, czVal + parkSign * (widVal * .5 + .95), 1, 0, lenVal * .84, 1.35, .20, .76, .76, .78
            DrawBlock3D cxVal, groundYVal + 3.3, czVal + parkSign * (widVal * .5 + 1.46), 1, 0, lenVal * .80, .10, .94, .48, .48, .50
            DrawBlock3D cxVal, groundYVal, czVal + parkSign * (widVal * .5 + .28), 1, 0, 2.6, .18, 3.4, .30, .18, .08
            FOR houseIndex = -1 TO 1 STEP 2
                houseCX = cxVal + houseIndex * (lenVal * .82)
                houseCZ = czVal - parkSign * (widVal * .22)
                houseLen = 8.2
                houseWid = 6.0
                houseH = 6.4
                DrawBlock3D houseCX, groundYVal, houseCZ, 1, 0, houseLen, houseWid, houseH, .74, .68, .60
                DrawTexBox houseCX, groundYVal, houseCZ, 1, 0, houseLen, houseWid, houseH, TEX_HOUSE3
                DrawBlock3D houseCX, groundYVal + houseH, houseCZ, 1, 0, houseLen * .92, houseWid * .92, .9, .40, .18, .12
                DrawBlock3D houseCX, groundYVal, houseCZ + parkSign * (houseWid * .5 + .26), 1, 0, 1.6, .16, 2.5, .30, .18, .10
            NEXT

        CASE ELSE
            ' Mid-rise block / row houses strip.
            FOR secIndex = -1 TO 1
                secCX = cxVal + secIndex * (lenVal * .34)
                secLen = lenVal * .28
                secH = hVal * (.40 + (secIndex + 1) * .08)
                decoR = cityTower(towerIndex).colR * (.92 + secIndex * .04)
                decoG = cityTower(towerIndex).colG * (.94 + secIndex * .03)
                decoB = cityTower(towerIndex).colB * (1.02 - secIndex * .03)
                DrawBlock3D secCX, groundYVal, czVal, 1, 0, secLen, widVal * .78, secH, decoR, decoG, decoB
                DrawTexBox secCX, groundYVal, czVal, 1, 0, secLen, widVal * .78, secH, TEX_HOUSE3
                DrawBlock3D secCX, groundYVal + secH, czVal, 1, 0, secLen * .92, widVal * .70, .9, .44, .22, .14
                DrawBlock3D secCX, groundYVal, czVal + parkSign * (widVal * .39 + .28), 1, 0, 1.5, .16, 2.8, .28, .16, .08
                FOR rowIndex = 0 TO 4
                    winY = groundYVal + 3.6 + rowIndex * ((secH - 8.0) / 5.0)
                    FOR colIndex = -1 TO 1
                        winX = secCX + colIndex * (secLen * .20)
                        DrawBlock3D winX, winY, czVal + parkSign * (widVal * .39 + facadeOff), 1, 0, 1.15, .14, 1.1, .18, .30, .52
                        DrawBlock3D winX, winY, czVal - parkSign * (widVal * .39 + facadeOff), 1, 0, 1.15, .14, 1.1, .16, .28, .48
                    NEXT
                NEXT
            NEXT
    END SELECT

    ' Additional low houses so the skyline becomes a district.
    FOR houseIndex = -1 TO 1
        IF houseIndex <> 0 THEN
            houseCX = cxVal + houseIndex * (lenVal + 16.0)
            houseCZ = czVal - parkSign * 7.5
            houseLen = 7.0 + (houseIndex + 2) * 1.1
            houseWid = 5.0 + (houseIndex + 2) * .6
            houseH = 5.2 + (houseIndex + 2) * 1.1
            DrawBlock3D houseCX, groundYVal, houseCZ, 1, 0, houseLen, houseWid, houseH, .76, .70, .60
            DrawTexBox houseCX, groundYVal, houseCZ, 1, 0, houseLen, houseWid, houseH, TEX_HOUSE3
            DrawBlock3D houseCX, groundYVal + houseH, houseCZ, 1, 0, houseLen * .92, houseWid * .92, .9, .44, .20, .14
            DrawBlock3D houseCX, groundYVal, houseCZ + parkSign * (houseWid * .5 + .28), 1, 0, 1.4, .16, 2.3, .28, .16, .10
            DrawBlock3D houseCX, groundYVal + 2.8, houseCZ + parkSign * (houseWid * .5 + facadeOff), 1, 0, 1.2, .14, 1.1, .18, .32, .56
            DrawBlock3D houseCX - 1.8, groundYVal + 2.8, houseCZ + parkSign * (houseWid * .5 + facadeOff), 1, 0, 1.2, .14, 1.1, .18, .32, .56
            DrawBlock3D houseCX + 1.8, groundYVal + 2.8, houseCZ + parkSign * (houseWid * .5 + facadeOff), 1, 0, 1.2, .14, 1.1, .18, .32, .56
        END IF
    NEXT

    FOR houseIndex = -2 TO 2
        houseCX = cxVal + houseIndex * 12.0
        houseCZ = roadCZ + parkSign * 9.0
        houseLen = 8.4
        houseWid = 5.8
        houseH = 6.4 + (houseIndex AND 1) * 1.2
        DrawBlock3D houseCX, groundYVal, houseCZ, 1, 0, houseLen, houseWid, houseH, .70, .66, .60
        DrawTexBox houseCX, groundYVal, houseCZ, 1, 0, houseLen, houseWid, houseH, TEX_HOUSE3
        DrawBlock3D houseCX, groundYVal + houseH, houseCZ, 1, 0, houseLen * .92, houseWid * .92, .9, .42, .20, .14
    NEXT

    FOR carIndex = 0 TO 4
        slotX = lotCX - lotLen * .30 + carIndex * (lotLen * .15)
        IF (carIndex AND 1) = 0 THEN
            slotZ = lotCZ - 2.0
        ELSE
            slotZ = lotCZ + 2.0
        END IF
        SELECT CASE carIndex MOD 5
            CASE 0
                carR = .88: carG = .18: carB = .16
            CASE 1
                carR = .20: carG = .36: carB = .90
            CASE 2
                carR = .90: carG = .86: carB = .20
            CASE 3
                carR = .18: carG = .70: carB = .34
            CASE ELSE
                carR = .82: carG = .82: carB = .84
        END SELECT
        DrawBlock3D slotX, groundYVal, slotZ, 1, 0, 3.8, 1.9, .85, carR, carG, carB
        DrawBlock3D slotX + .15, groundYVal + .85, slotZ, 1, 0, 2.0, 1.4, .52, .88, .90, .94
    NEXT

    DrawBlock3D cxVal - 2.6, groundYVal, pathCZ - parkSign * .9, 1, 0, .72, .72, 1.1, .20, .48, .20
    DrawBlock3D cxVal - 1.6, groundYVal, pathCZ - parkSign * .9, 1, 0, .72, .72, 1.1, .26, .26, .28

    DrawBlock3D cxVal + 3.2, groundYVal + .42, pathCZ + parkSign * .8, 1, 0, 2.2, .46, .16, .58, .40, .18
    DrawBlock3D cxVal + 3.2, groundYVal + .78, pathCZ + parkSign * 1.0, 1, 0, 2.2, .12, .58, .54, .36, .16
    DrawBlock3D cxVal + 2.4, groundYVal, pathCZ + parkSign * .8, 1, 0, .10, .10, .44, .28, .28, .30
    DrawBlock3D cxVal + 4.0, groundYVal, pathCZ + parkSign * .8, 1, 0, .10, .10, .44, .28, .28, .30

    DrawBlock3D cxVal, groundYVal - .01, czVal - parkSign * (widVal * .5 + 2.4), 0, 1, 4.8, 1.4, .04, .58, .58, .58
END SUB



' Sub InitTrackLife: vytvori doplnkove objekty u trate: veze, jeraby, oblouky, paddock atd.

SUB InitTrackLife
    DIM slotIndex AS LONG
    DIM pointIndex AS LONG
    DIM curveVal AS SINGLE
    DIM turnDir AS LONG
    DIM sideVal AS SINGLE
    DIM offVal AS SINGLE
    DIM xVal AS SINGLE
    DIM yVal AS SINGLE
    DIM zVal AS SINGLE
    DIM countCurve AS LONG
    DIM countArch AS LONG
    DIM countPaddock AS LONG
    DIM countAir AS LONG

    FOR slotIndex = 0 TO MAX_TRACK_LIFE - 1
        trackLife(slotIndex).active = 0
    NEXT

    countCurve = 0
    countArch = 0
    countPaddock = 0
    countAir = 0

    FOR pointIndex = 24 TO trackCount - 1 STEP 22
        GetCurveInfo pointIndex, curveVal, turnDir

        IF ABS(curveVal) > .16 THEN
            IF countCurve < 8 AND (pointIndex MOD 88) < 22 THEN
                sideVal = turnDir
                IF sideVal = 0 THEN sideVal = 1
                offVal = trackPath(pointIndex).halfWidth + 24.0 + (countCurve MOD 2) * 5.0
                xVal = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sideVal
                zVal = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sideVal
                yVal = trackPath(pointIndex).y
                AddTrackLifeObj TRACK_LIFE_CAMTOWER, xVal, yVal, zVal, trackPath(pointIndex).tx, trackPath(pointIndex).tz, -trackPath(pointIndex).nx * sideVal, -trackPath(pointIndex).nz * sideVal, 4.2, 4.2, 13.0, .55, .55, .58, 0, 0
                AddTrackLifeObj TRACK_LIFE_CRANE, xVal + trackPath(pointIndex).tx * 10.0, yVal, zVal + trackPath(pointIndex).tz * 10.0, trackPath(pointIndex).tx, trackPath(pointIndex).tz, -trackPath(pointIndex).nx * sideVal, -trackPath(pointIndex).nz * sideVal, 8.0, 4.8, 10.0, .82, .74, .26, 0, 0
                AddTrackLifeObj TRACK_LIFE_SAFETYCAR, xVal + trackPath(pointIndex).tx * 4.5, yVal, zVal + trackPath(pointIndex).tz * 4.5, trackPath(pointIndex).tx, trackPath(pointIndex).tz, 0, 0, 4.8, 2.2, 1.3, .96, .96, .20, 0, 0
                countCurve = countCurve + 1
            END IF
        ELSEIF ABS(curveVal) < .05 THEN
            IF countArch < 5 AND (pointIndex MOD 140) < 22 THEN
                AddTrackLifeObj TRACK_LIFE_ARCH, trackPath(pointIndex).x, trackPath(pointIndex).y, trackPath(pointIndex).z, trackPath(pointIndex).tx, trackPath(pointIndex).tz, 0, 0, trackPath(pointIndex).halfWidth * 2 + 8.0, 0, 7.4, .86, .18, .18, 0, 0
                countArch = countArch + 1
            END IF

            IF countPaddock < 4 AND (pointIndex MOD 172) < 22 THEN
                sideVal = 1
                IF (countPaddock MOD 2) = 0 THEN sideVal = -1
                offVal = trackPath(pointIndex).halfWidth + 42.0
                xVal = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sideVal
                zVal = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sideVal
                yVal = trackPath(pointIndex).y
                AddTrackLifeObj TRACK_LIFE_PADDOCK, xVal, yVal, zVal, trackPath(pointIndex).tx, trackPath(pointIndex).tz, -trackPath(pointIndex).nx * sideVal, -trackPath(pointIndex).nz * sideVal, 22.0, 12.0, 5.0, .78, .80, .84, 0, 0
                AddTrackLifeObj TRACK_LIFE_AMBULANCE, xVal + trackPath(pointIndex).tx * 8.0, yVal, zVal + trackPath(pointIndex).tz * 4.5, trackPath(pointIndex).tx, trackPath(pointIndex).tz, 0, 0, 5.2, 2.5, 1.6, .96, .96, .96, 0, 0
                countPaddock = countPaddock + 1
            END IF

            IF (pointIndex MOD 74) < 22 THEN
                sideVal = -1
                AddTrackLifeObj TRACK_LIFE_LIGHT, trackPath(pointIndex).x + trackPath(pointIndex).nx * (trackPath(pointIndex).halfWidth + 16.0) * sideVal, trackPath(pointIndex).y, trackPath(pointIndex).z + trackPath(pointIndex).nz * (trackPath(pointIndex).halfWidth + 16.0) * sideVal, trackPath(pointIndex).tx, trackPath(pointIndex).tz, 0, 0, 0.6, 0.6, 12.5, .50, .50, .54, 0, 0
                sideVal = 1
                AddTrackLifeObj TRACK_LIFE_LIGHT, trackPath(pointIndex).x + trackPath(pointIndex).nx * (trackPath(pointIndex).halfWidth + 16.0) * sideVal, trackPath(pointIndex).y, trackPath(pointIndex).z + trackPath(pointIndex).nz * (trackPath(pointIndex).halfWidth + 16.0) * sideVal, trackPath(pointIndex).tx, trackPath(pointIndex).tz, 0, 0, 0.6, 0.6, 12.5, .50, .50, .54, 0, 0
            END IF
        END IF

        IF countAir < 5 AND (pointIndex MOD 196) < 22 THEN
            IF (countAir AND 1) = 0 THEN
                AddTrackLifeObj TRACK_LIFE_HELI, trackPath(pointIndex).x, trackPath(pointIndex).y + 18.0 + countAir * 1.8, trackPath(pointIndex).z, trackPath(pointIndex).tx, trackPath(pointIndex).tz, 0, 0, 5.5, 2.8, 1.8, .82, .12, .12, 0, 0
            ELSE
                sideVal = 1
                IF (countAir MOD 4) < 2 THEN sideVal = -1
                AddTrackLifeObj TRACK_LIFE_BALLOON, trackPath(pointIndex).x + trackPath(pointIndex).nx * (36.0 * sideVal), trackPath(pointIndex).y + 24.0 + countAir * 2.4, trackPath(pointIndex).z + trackPath(pointIndex).nz * (36.0 * sideVal), trackPath(pointIndex).tx, trackPath(pointIndex).tz, 0, 0, 6.2, 6.2, 8.8, .94, .68, .18, 0, 0
            END IF
            countAir = countAir + 1
        END IF
    NEXT
END SUB




' Sub InitMarshals: predpocita marsaly a uzly velkych vlajek.

SUB InitMarshals
    DIM marshalIndex AS LONG
    DIM waveIndex AS LONG
    DIM pointIndex AS LONG
    DIM stepVal AS LONG
    DIM sideVal AS SINGLE
    DIM offVal AS SINGLE
    DIM okVal AS _BYTE

    FOR marshalIndex = 0 TO MAX_MARSHALS - 1
        trackMarshal(marshalIndex).active = 0
        trackMarshal(marshalIndex).pathIndex = 0
        trackMarshal(marshalIndex).sideSign = 1
        FOR waveIndex = 0 TO MARSHAL_WAVE_POINTS - 1
            trackMarshal(marshalIndex).flagPhase(waveIndex) = 0
            trackMarshal(marshalIndex).flagAmp(waveIndex) = 0
            trackMarshal(marshalIndex).flagDrop(waveIndex) = 0
        NEXT
    NEXT

    IF trackCount < 8 THEN EXIT SUB

    stepVal = trackCount \ MAX_MARSHALS
    IF stepVal < 12 THEN stepVal = 12

    FOR marshalIndex = 0 TO MAX_MARSHALS - 1
        pointIndex = 8 + marshalIndex * stepVal + (marshalIndex MOD 5) * 3
        DO WHILE pointIndex >= trackCount
            pointIndex = pointIndex - trackCount
        LOOP

        sideVal = trackPath(pointIndex).turnDir
        IF sideVal = 0 THEN
            IF (marshalIndex AND 1) = 0 THEN
                sideVal = 1
            ELSE
                sideVal = -1
            END IF
        END IF
        IF (marshalIndex MOD 4) = 0 THEN sideVal = -sideVal

        offVal = trackPath(pointIndex).halfWidth + MARSHAL_TRACK_CLEAR + (marshalIndex MOD 2) * 2.0
        trackMarshal(marshalIndex).pathIndex = pointIndex
        trackMarshal(marshalIndex).sideSign = sideVal
        trackMarshal(marshalIndex).x = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sideVal
        trackMarshal(marshalIndex).z = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sideVal
        RockObjBlocked trackMarshal(marshalIndex).x, trackMarshal(marshalIndex).z, trackPath(pointIndex).tx, trackPath(pointIndex).tz, 3.0, 3.0, TUNNEL_ROCK_OBJECT_PAD, okVal
        IF okVal THEN trackMarshal(marshalIndex).active = 0: GOTO NextMarRock
        trackMarshal(marshalIndex).active = -1
        GetGroundHeightAtWorld trackMarshal(marshalIndex).x, trackMarshal(marshalIndex).z, trackMarshal(marshalIndex).y
        trackMarshal(marshalIndex).dirX = trackPath(pointIndex).tx
        trackMarshal(marshalIndex).dirZ = trackPath(pointIndex).tz
        trackMarshal(marshalIndex).faceX = -trackPath(pointIndex).nx * sideVal
        trackMarshal(marshalIndex).faceZ = -trackPath(pointIndex).nz * sideVal
        trackMarshal(marshalIndex).flagKind = marshalIndex MOD 4

        SELECT CASE trackMarshal(marshalIndex).flagKind
            CASE 0
                trackMarshal(marshalIndex).flagColor(0) = .96: trackMarshal(marshalIndex).flagColor(1) = .82: trackMarshal(marshalIndex).flagColor(2) = .06
            CASE 1
                trackMarshal(marshalIndex).flagColor(0) = .12: trackMarshal(marshalIndex).flagColor(1) = .82: trackMarshal(marshalIndex).flagColor(2) = .16
            CASE 2
                trackMarshal(marshalIndex).flagColor(0) = .12: trackMarshal(marshalIndex).flagColor(1) = .30: trackMarshal(marshalIndex).flagColor(2) = .96
            CASE ELSE
                trackMarshal(marshalIndex).flagColor(0) = .94: trackMarshal(marshalIndex).flagColor(1) = .12: trackMarshal(marshalIndex).flagColor(2) = .10
        END SELECT

        FOR waveIndex = 0 TO MARSHAL_WAVE_POINTS - 1
            trackMarshal(marshalIndex).flagPhase(waveIndex) = marshalIndex * .61 + waveIndex * .88
            trackMarshal(marshalIndex).flagAmp(waveIndex) = .22 + waveIndex * .10
            trackMarshal(marshalIndex).flagDrop(waveIndex) = waveIndex * .10
        NEXT
        NextMarRock:
    NEXT
END SUB



' Sub DrawMarshals: kresli viditelne marsaly a velke vlajky.

SUB DrawMarshals
    DIM marshalIndex AS LONG

    _GLDISABLE _GL_TEXTURE_2D
    _GLDISABLE _GL_BLEND

    FOR marshalIndex = 0 TO MAX_MARSHALS - 1
        IF trackMarshal(marshalIndex).active THEN DrawMarshalPost marshalIndex
    NEXT

    _GLCOLOR4F 1, 1, 1, 1
END SUB



' Sub DrawMarshalPost: jeden marsal, tyc a vlajka bez alfa vrstev.

SUB DrawMarshalPost (marshalIndex AS LONG)
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM baseX AS SINGLE
    DIM baseY AS SINGLE
    DIM baseZ AS SINGLE
    DIM poleTop AS SINGLE
    DIM waveIndex AS LONG
    DIM u0 AS SINGLE
    DIM u1 AS SINGLE
    DIM flap0 AS SINGLE
    DIM flap1 AS SINGLE
    DIM drop0 AS SINGLE
    DIM drop1 AS SINGLE
    DIM x0 AS SINGLE
    DIM z0 AS SINGLE
    DIM x1 AS SINGLE
    DIM z1 AS SINGLE
    DIM x2 AS SINGLE
    DIM z2 AS SINGLE
    DIM x3 AS SINGLE
    DIM z3 AS SINGLE
    DIM vx0 AS SINGLE
    DIM vz0 AS SINGLE
    DIM vx1 AS SINGLE
    DIM vz1 AS SINGLE
    DIM vx2 AS SINGLE
    DIM vz2 AS SINGLE
    DIM vx3 AS SINGLE
    DIM vz3 AS SINGLE
    DIM yTop0 AS SINGLE
    DIM yTop1 AS SINGLE
    DIM yBot0 AS SINGLE
    DIM yBot1 AS SINGLE
    DIM colR AS SINGLE
    DIM colG AS SINGLE
    DIM colB AS SINGLE

    IF marshalIndex < 0 OR marshalIndex >= MAX_MARSHALS THEN EXIT SUB
    IF trackMarshal(marshalIndex).active = 0 THEN EXIT SUB

    WorldToLocal trackMarshal(marshalIndex).x, trackMarshal(marshalIndex).z, localX, forwardVal
    IF forwardVal < -55.0 OR forwardVal > MARSHAL_DRAW_FORWARD THEN EXIT SUB
    IF ABS(localX) > ROAD_DRAW_SIDE_LIMIT + 120.0 THEN EXIT SUB

    baseX = trackMarshal(marshalIndex).x
    baseY = trackMarshal(marshalIndex).y
    baseZ = trackMarshal(marshalIndex).z
    poleTop = baseY + 4.8

    DrawBlock3D baseX, baseY, baseZ, trackMarshal(marshalIndex).dirX, trackMarshal(marshalIndex).dirZ, .72, .52, 1.65, .98, .42, .04
    DrawBlock3D baseX, baseY + 1.65, baseZ, trackMarshal(marshalIndex).dirX, trackMarshal(marshalIndex).dirZ, .48, .42, .38, .92, .72, .50
    DrawBlock3D baseX + trackMarshal(marshalIndex).dirX * .42, baseY, baseZ + trackMarshal(marshalIndex).dirZ * .42, trackMarshal(marshalIndex).dirX, trackMarshal(marshalIndex).dirZ, .18, .18, .86, .07, .07, .08
    DrawBlock3D baseX - trackMarshal(marshalIndex).dirX * .42, baseY, baseZ - trackMarshal(marshalIndex).dirZ * .42, trackMarshal(marshalIndex).dirX, trackMarshal(marshalIndex).dirZ, .18, .18, .86, .07, .07, .08
    DrawBlock3D baseX + trackMarshal(marshalIndex).faceX * .58, baseY, baseZ + trackMarshal(marshalIndex).faceZ * .58, trackMarshal(marshalIndex).dirX, trackMarshal(marshalIndex).dirZ, .18, .18, 5.05, .08, .08, .08

    colR = trackMarshal(marshalIndex).flagColor(0)
    colG = trackMarshal(marshalIndex).flagColor(1)
    colB = trackMarshal(marshalIndex).flagColor(2)

    FOR waveIndex = 0 TO MARSHAL_WAVE_POINTS - 2
        u0 = waveIndex / (MARSHAL_WAVE_POINTS - 1)
        u1 = (waveIndex + 1) / (MARSHAL_WAVE_POINTS - 1)
        flap0 = SIN(gTotalTime * 3.2 + trackMarshal(marshalIndex).flagPhase(waveIndex)) * trackMarshal(marshalIndex).flagAmp(waveIndex)
        flap1 = SIN(gTotalTime * 3.2 + trackMarshal(marshalIndex).flagPhase(waveIndex + 1)) * trackMarshal(marshalIndex).flagAmp(waveIndex + 1)
        drop0 = trackMarshal(marshalIndex).flagDrop(waveIndex)
        drop1 = trackMarshal(marshalIndex).flagDrop(waveIndex + 1)

        x0 = baseX + trackMarshal(marshalIndex).faceX * .76 + trackMarshal(marshalIndex).dirX * (u0 * MARSHAL_FLAG_W) + trackMarshal(marshalIndex).faceX * flap0
        z0 = baseZ + trackMarshal(marshalIndex).faceZ * .76 + trackMarshal(marshalIndex).dirZ * (u0 * MARSHAL_FLAG_W) + trackMarshal(marshalIndex).faceZ * flap0
        x1 = baseX + trackMarshal(marshalIndex).faceX * .76 + trackMarshal(marshalIndex).dirX * (u1 * MARSHAL_FLAG_W) + trackMarshal(marshalIndex).faceX * flap1
        z1 = baseZ + trackMarshal(marshalIndex).faceZ * .76 + trackMarshal(marshalIndex).dirZ * (u1 * MARSHAL_FLAG_W) + trackMarshal(marshalIndex).faceZ * flap1
        x2 = x1
        z2 = z1
        x3 = x0
        z3 = z0

        WorldToView x0, z0, vx0, vz0
        WorldToView x1, z1, vx1, vz1
        WorldToView x2, z2, vx2, vz2
        WorldToView x3, z3, vx3, vz3

        yTop0 = poleTop - drop0 - gCarWorldY
        yTop1 = poleTop - drop1 - gCarWorldY
        yBot0 = poleTop - MARSHAL_FLAG_H - drop0 - gCarWorldY
        yBot1 = poleTop - MARSHAL_FLAG_H - drop1 - gCarWorldY

        _GLCOLOR3F colR, colG, colB
        _GLBEGIN _GL_QUADS
        _GLVERTEX3F vx0, yTop0, vz0
        _GLVERTEX3F vx1, yTop1, vz1
        _GLVERTEX3F vx2, yBot1, vz2
        _GLVERTEX3F vx3, yBot0, vz3
        _GLEND

        IF (waveIndex AND 1) = 0 THEN
            _GLCOLOR3F .98, .98, .98
            _GLBEGIN _GL_LINES
            _GLVERTEX3F vx0, yTop0, vz0
            _GLVERTEX3F vx3, yBot0, vz3
            _GLEND
        END IF
    NEXT
END SUB



' Sub AddTrackLifeObj: vlozi jeden doplnkovy objekt u trate do pole trackLife().

SUB AddTrackLifeObj (kindVal AS LONG, xVal AS SINGLE, yVal AS SINGLE, zVal AS SINGLE, dirX AS SINGLE, dirZ AS SINGLE, faceX AS SINGLE, faceZ AS SINGLE, lenVal AS SINGLE, widVal AS SINGLE, hVal AS SINGLE, colR AS SINGLE, colG AS SINGLE, colB AS SINGLE, auxA AS SINGLE, auxB AS SINGLE)
    DIM slotIndex AS LONG
    DIM blockVal AS _BYTE

    RockObjBlocked xVal, zVal, dirX, dirZ, lenVal, widVal, TUNNEL_ROCK_OBJECT_PAD, blockVal
    IF blockVal THEN EXIT SUB

    FOR slotIndex = 0 TO MAX_TRACK_LIFE - 1
        IF trackLife(slotIndex).active = 0 THEN
            trackLife(slotIndex).active = -1
            trackLife(slotIndex).kindVal = kindVal
            trackLife(slotIndex).x = xVal
            trackLife(slotIndex).y = yVal
            trackLife(slotIndex).z = zVal
            trackLife(slotIndex).dirX = dirX
            trackLife(slotIndex).dirZ = dirZ
            trackLife(slotIndex).faceX = faceX
            trackLife(slotIndex).faceZ = faceZ
            trackLife(slotIndex).lenVal = lenVal
            trackLife(slotIndex).widVal = widVal
            trackLife(slotIndex).hVal = hVal
            trackLife(slotIndex).colR = colR
            trackLife(slotIndex).colG = colG
            trackLife(slotIndex).colB = colB
            trackLife(slotIndex).auxA = auxA
            trackLife(slotIndex).auxB = auxB
            EXIT SUB
        END IF
    NEXT
END SUB



' Sub DrawTrackLife: kresli viditelne doplnkove objekty u trate.

SUB DrawTrackLife
    DIM slotIndex AS LONG
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE

    FOR slotIndex = 0 TO MAX_TRACK_LIFE - 1
        IF trackLife(slotIndex).active THEN
            WorldToLocal trackLife(slotIndex).x, trackLife(slotIndex).z, localX, forwardVal
            IF forwardVal > -120.0 AND forwardVal < 1100.0 AND ABS(localX) < 520.0 THEN
                DrawTrackLifeObj slotIndex
            END IF
        END IF
    NEXT
END SUB



' Sub DrawTrackLifeObj: kresli jeden konkretni doplnkovy objekt podle jeho typu.

SUB DrawTrackLifeObj (slotIndex AS LONG)
    DIM xVal AS SINGLE
    DIM yVal AS SINGLE
    DIM zVal AS SINGLE
    DIM dirX AS SINGLE
    DIM dirZ AS SINGLE
    DIM faceX AS SINGLE
    DIM faceZ AS SINGLE
    DIM lenVal AS SINGLE
    DIM widVal AS SINGLE
    DIM hVal AS SINGLE
    DIM latX AS SINGLE
    DIM latZ AS SINGLE
    DIM archGroundY AS SINGLE
    DIM archRoadY AS SINGLE
    DIM archBaseY AS SINGLE
    DIM archBeamY0 AS SINGLE
    DIM archBeamY1 AS SINGLE
    DIM postWX0 AS SINGLE
    DIM postWZ0 AS SINGLE
    DIM postWX1 AS SINGLE
    DIM postWZ1 AS SINGLE
    DIM postVX0 AS SINGLE
    DIM postVZ0 AS SINGLE
    DIM postVX1 AS SINGLE
    DIM postVZ1 AS SINGLE

    xVal = trackLife(slotIndex).x
    yVal = trackLife(slotIndex).y
    zVal = trackLife(slotIndex).z
    dirX = trackLife(slotIndex).dirX
    dirZ = trackLife(slotIndex).dirZ
    faceX = trackLife(slotIndex).faceX
    faceZ = trackLife(slotIndex).faceZ
    lenVal = trackLife(slotIndex).lenVal
    widVal = trackLife(slotIndex).widVal
    hVal = trackLife(slotIndex).hVal
    latX = -dirZ
    latZ = dirX
    IF faceX = 0 AND faceZ = 0 THEN
        faceX = latX
        faceZ = latZ
    END IF

    SELECT CASE trackLife(slotIndex).kindVal
        CASE TRACK_LIFE_CAMTOWER
            DrawBlock3D xVal, yVal, zVal, dirX, dirZ, widVal, widVal, hVal, .46, .46, .48
            DrawBlock3D xVal, yVal + hVal, zVal, dirX, dirZ, 5.6, 4.2, .5, .18, .18, .20
            DrawBlock3D xVal + faceX * 3.0, yVal + hVal + .4, zVal + faceZ * 3.0, faceX, faceZ, 3.4, .4, .5, .12, .12, .12
        CASE TRACK_LIFE_CRANE
            DrawBlock3D xVal, yVal, zVal, dirX, dirZ, 4.8, 4.8, hVal, .82, .74, .26
            DrawBlock3D xVal + dirX * 3.0, yVal + hVal, zVal + dirZ * 3.0, dirX, dirZ, lenVal, .55, .45, .78, .78, .80
            DrawBlock3D xVal + dirX * 6.4 + faceX * .9, yVal + hVal - .2, zVal + dirZ * 6.4 + faceZ * .9, faceX, faceZ, 1.2, .6, .9, .14, .14, .14
        CASE TRACK_LIFE_ARCH
            GetGroundHeightAtWorld xVal, zVal, archGroundY
            GetRoadHeightAtWorld xVal, zVal, archRoadY
            archBaseY = archGroundY - gCarWorldY
            archBeamY0 = archRoadY - gCarWorldY + 5.2
            archBeamY1 = archBeamY0 + 1.35

            postWX0 = xVal + latX * (lenVal * .5)
            postWZ0 = zVal + latZ * (lenVal * .5)
            postWX1 = xVal - latX * (lenVal * .5)
            postWZ1 = zVal - latZ * (lenVal * .5)
            WorldToView postWX0, postWZ0, postVX0, postVZ0
            WorldToView postWX1, postWZ1, postVX1, postVZ1

            _GLCOLOR3F .84, .84, .86
            _GLBEGIN _GL_QUADS
            _GLVERTEX3F postVX0 - .40, archBaseY, postVZ0
            _GLVERTEX3F postVX0 + .40, archBaseY, postVZ0
            _GLVERTEX3F postVX0 + .40, archBeamY1, postVZ0
            _GLVERTEX3F postVX0 - .40, archBeamY1, postVZ0
            _GLVERTEX3F postVX1 - .40, archBaseY, postVZ1
            _GLVERTEX3F postVX1 + .40, archBaseY, postVZ1
            _GLVERTEX3F postVX1 + .40, archBeamY1, postVZ1
            _GLVERTEX3F postVX1 - .40, archBeamY1, postVZ1
            _GLEND

            _GLCOLOR3F .95, .88, .22
            _GLBEGIN _GL_QUADS
            _GLVERTEX3F postVX0 - .25, archBeamY0, postVZ0
            _GLVERTEX3F postVX1 + .25, archBeamY0, postVZ1
            _GLVERTEX3F postVX1 + .25, archBeamY1, postVZ1
            _GLVERTEX3F postVX0 - .25, archBeamY1, postVZ0
            _GLEND

            _GLCOLOR3F .88, .10, .10
            _GLBEGIN _GL_QUADS
            _GLVERTEX3F postVX0 + .85, archBeamY0 + .16, postVZ0
            _GLVERTEX3F postVX1 - .85, archBeamY0 + .16, postVZ1
            _GLVERTEX3F postVX1 - .85, archBeamY1 - .16, postVZ1
            _GLVERTEX3F postVX0 + .85, archBeamY1 - .16, postVZ0
            _GLEND
        CASE TRACK_LIFE_PADDOCK
            DrawBlock3D xVal, yVal, zVal, dirX, dirZ, lenVal, widVal, hVal, trackLife(slotIndex).colR, trackLife(slotIndex).colG, trackLife(slotIndex).colB
            DrawBlock3D xVal + dirX * 6.0, yVal + hVal, zVal + dirZ * 6.0, dirX, dirZ, 9.0, widVal * .65, .55, .30, .32, .34
            DrawBlock3D xVal - dirX * 7.0 + faceX * 7.0, yVal, zVal - dirZ * 7.0 + faceZ * 7.0, dirX, dirZ, 7.5, 5.0, 3.1, .72, .74, .78
        CASE TRACK_LIFE_HELI
            DrawBlock3D xVal, yVal, zVal, dirX, dirZ, lenVal, widVal, hVal, trackLife(slotIndex).colR, trackLife(slotIndex).colG, trackLife(slotIndex).colB
            DrawBlock3D xVal - dirX * 4.5, yVal + .4, zVal - dirZ * 4.5, dirX, dirZ, 4.8, .35, .3, .18, .18, .18
            DrawBlock3D xVal, yVal + hVal + .4, zVal, latX, latZ, 8.0, .18, .18, .10, .10, .10
        CASE TRACK_LIFE_BALLOON
            DrawBlock3D xVal, yVal, zVal, dirX, dirZ, 1.2, 1.2, 1.0, .42, .26, .12
            DrawBlock3D xVal, yVal + 2.4, zVal, dirX, dirZ, lenVal, widVal, hVal, trackLife(slotIndex).colR, trackLife(slotIndex).colG, trackLife(slotIndex).colB
            DrawBlock3D xVal, yVal + 11.6, zVal, dirX, dirZ, lenVal * .64, widVal * .64, 1.2, .94, .94, .96
        CASE TRACK_LIFE_LIGHT
            DrawBlock3D xVal, yVal, zVal, dirX, dirZ, lenVal, widVal, hVal, .44, .44, .46
            DrawBlock3D xVal + latX * 1.6, yVal + hVal, zVal + latZ * 1.6, latX, latZ, 3.6, .22, .22, .82, .82, .70
        CASE TRACK_LIFE_SAFETYCAR
            DrawBlock3D xVal, yVal, zVal, dirX, dirZ, lenVal, widVal, hVal, .92, .92, .18
            DrawBlock3D xVal + dirX * .2, yVal + hVal, zVal + dirZ * .2, dirX, dirZ, lenVal * .58, widVal * .72, .8, .96, .96, .20
            DrawBlock3D xVal, yVal + hVal + .72, zVal, dirX, dirZ, .9, .6, .22, .16, .36, .94
        CASE TRACK_LIFE_AMBULANCE
            DrawBlock3D xVal, yVal, zVal, dirX, dirZ, lenVal, widVal, hVal, .94, .94, .94
            DrawBlock3D xVal + dirX * .4, yVal + hVal, zVal + dirZ * .4, dirX, dirZ, lenVal * .46, widVal * .70, .95, .96, .96, .96
            DrawBlock3D xVal, yVal + hVal + .5, zVal, dirX, dirZ, 1.2, .18, .18, .86, .08, .08
            DrawBlock3D xVal, yVal + hVal + .5, zVal, latX, latZ, 1.2, .18, .18, .86, .08, .08
    END SELECT
END SUB



' Sub DrawSceneryObjects: kresli cedule, prapory a billboardove mantinely.

SUB DrawSceneryObjects
    DIM objIndex AS LONG
    DIM pointIndex AS LONG
    DIM offVal AS SINGLE
    DIM objWorldX AS SINGLE
    DIM objWorldZ AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM vx AS SINGLE
    DIM vz AS SINGLE
    DIM x0 AS SINGLE
    DIM x1 AS SINGLE
    DIM y0 AS SINGLE
    DIM y1 AS SINGLE
    DIM postH AS SINGLE
    DIM kindVal AS LONG
    DIM boardY0 AS SINGLE
    DIM boardY1 AS SINGLE
    DIM flagY0 AS SINGLE
    DIM flagY1 AS SINGLE
    DIM flapA AS SINGLE
    DIM flapB AS SINGLE
    DIM panelW AS SINGLE
    DIM sceneBaseY AS SINGLE
    DIM texSlot AS LONG
    DIM lengthHalf AS SINGLE
    DIM ex0x AS SINGLE
    DIM ex0z AS SINGLE
    DIM ex1x AS SINGLE
    DIM ex1z AS SINGLE
    DIM evx0 AS SINGLE
    DIM evz0 AS SINGLE
    DIM evx1 AS SINGLE
    DIM evz1 AS SINGLE
    DIM objectGroundY AS SINGLE
    DIM signRoadY AS SINGLE
    DIM boardH AS SINGLE

    _GLDISABLE _GL_TEXTURE_2D
    _GLENABLE _GL_BLEND
    _GLBLENDFUNC _GL_SRC_ALPHA, _GL_ONE_MINUS_SRC_ALPHA

    FOR objIndex = 0 TO MAX_SCENERY - 1
        IF sceneObj(objIndex).active THEN
            kindVal = sceneObj(objIndex).kindVal
            pointIndex = sceneObj(objIndex).pathIndex
            offVal = trackPath(pointIndex).halfWidth + sceneObj(objIndex).offsetVal
            objWorldX = trackPath(pointIndex).x + trackPath(pointIndex).nx * offVal * sceneObj(objIndex).sideSign
            objWorldZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * offVal * sceneObj(objIndex).sideSign

            WorldToLocal objWorldX, objWorldZ, localX, forwardVal

            IF forwardVal > 4.0 AND forwardVal < 660.0 AND ABS(localX) < 310.0 THEN
                WorldToView objWorldX, objWorldZ, vx, vz
                GetGroundHeightAtWorld objWorldX, objWorldZ, objectGroundY
                sceneBaseY = objectGroundY - gCarWorldY + SCENERY_GROUND_BIAS
                signRoadY = trackPath(pointIndex).y - gCarWorldY + ROAD_Y_BIAS

                ' Base/pole always starts on the real ground or concrete below the object.
                ' Only the banner panels themselves may directly follow the road deck height.
                IF kindVal >= OBJ_BARRIER0 AND kindVal <= OBJ_BARRIER5 THEN
                    IF trackPath(pointIndex).y - objectGroundY >= SUPPORT_MIN_HEIGHT THEN
                        sceneBaseY = signRoadY
                    END IF
                END IF

                y0 = sceneBaseY
                IF kindVal = OBJ_FLAG THEN y0 = objectGroundY - gCarWorldY + SCENERY_GROUND_BIAS
                y1 = y0 + sceneObj(objIndex).heightVal
                x0 = vx - sceneObj(objIndex).widthVal * .5
                x1 = vx + sceneObj(objIndex).widthVal * .5

                IF kindVal >= OBJ_BARRIER0 AND kindVal <= OBJ_BARRIER5 THEN
                    texSlot = TEX_BANNER0 + (kindVal - OBJ_BARRIER0)
                    lengthHalf = sceneObj(objIndex).widthVal * .5
                    ex0x = objWorldX - trackPath(pointIndex).tx * lengthHalf
                    ex0z = objWorldZ - trackPath(pointIndex).tz * lengthHalf
                    ex1x = objWorldX + trackPath(pointIndex).tx * lengthHalf
                    ex1z = objWorldZ + trackPath(pointIndex).tz * lengthHalf
                    WorldToView ex0x, ex0z, evx0, evz0
                    WorldToView ex1x, ex1z, evx1, evz1

                    _GLENABLE _GL_TEXTURE_2D
                    _GLBINDTEXTURE _GL_TEXTURE_2D, tex(texSlot).glId
                    _GLCOLOR4F 1, 1, 1, 1
                    _GLBEGIN _GL_QUADS
                    IF sceneObj(objIndex).sideSign < 0 THEN
                        _GLTEXCOORD2F 1, 1
                        _GLVERTEX3F evx0, y0, evz0
                        _GLTEXCOORD2F 0, 1
                        _GLVERTEX3F evx1, y0, evz1
                        _GLTEXCOORD2F 0, 0
                        _GLVERTEX3F evx1, y1, evz1
                        _GLTEXCOORD2F 1, 0
                        _GLVERTEX3F evx0, y1, evz0
                    ELSE
                        _GLTEXCOORD2F 0, 1
                        _GLVERTEX3F evx0, y0, evz0
                        _GLTEXCOORD2F 1, 1
                        _GLVERTEX3F evx1, y0, evz1
                        _GLTEXCOORD2F 1, 0
                        _GLVERTEX3F evx1, y1, evz1
                        _GLTEXCOORD2F 0, 0
                        _GLVERTEX3F evx0, y1, evz0
                    END IF
                    _GLEND
                    _GLDISABLE _GL_TEXTURE_2D

                    _GLCOLOR4F .18, .18, .18, 1
                    _GLBEGIN _GL_QUADS
                    _GLVERTEX3F evx0 - .08, y0 - .65, evz0
                    _GLVERTEX3F evx0 + .08, y0 - .65, evz0
                    _GLVERTEX3F evx0 + .08, y0, evz0
                    _GLVERTEX3F evx0 - .08, y0, evz0
                    _GLVERTEX3F evx1 - .08, y0 - .65, evz1
                    _GLVERTEX3F evx1 + .08, y0 - .65, evz1
                    _GLVERTEX3F evx1 + .08, y0, evz1
                    _GLVERTEX3F evx1 - .08, y0, evz1
                    _GLEND
                ELSEIF kindVal = OBJ_FLAG THEN
                    _GLCOLOR4F .12, .12, .12, 1
                    _GLBEGIN _GL_QUADS
                    _GLVERTEX3F vx - .07, y0, vz
                    _GLVERTEX3F vx + .07, y0, vz
                    _GLVERTEX3F vx + .07, y1, vz
                    _GLVERTEX3F vx - .07, y1, vz
                    _GLEND

                    flagY1 = y1 - .18
                    flagY0 = flagY1 - sceneObj(objIndex).heightVal * .42
                    panelW = sceneObj(objIndex).widthVal
                    flapA = SIN(gTotalTime * 4.5 + objIndex * .55) * .30
                    flapB = SIN(gTotalTime * 4.5 + objIndex * .55 + 1.2) * .26
                    _GLCOLOR4F .90, .12, .12, .96
                    _GLBEGIN _GL_TRIANGLES
                    _GLVERTEX3F vx + .08, flagY1, vz
                    _GLVERTEX3F vx + panelW * .55, flagY1 + flapA, vz
                    _GLVERTEX3F vx + .08, flagY0, vz
                    _GLVERTEX3F vx + .08, flagY0, vz
                    _GLVERTEX3F vx + panelW * .55, flagY1 + flapA, vz
                    _GLVERTEX3F vx + panelW, flagY0 + flapB, vz
                    _GLEND
                ELSE
                    SELECT CASE kindVal
                        CASE OBJ_SIGN_WARN
                            texSlot = TEX_SIGN_WARN
                        CASE OBJ_SIGN_400_L
                            texSlot = TEX_SIGN_400_L
                        CASE OBJ_SIGN_400_R
                            texSlot = TEX_SIGN_400_R
                        CASE OBJ_SIGN_300_L
                            texSlot = TEX_SIGN_300_L
                        CASE OBJ_SIGN_300_R
                            texSlot = TEX_SIGN_300_R
                        CASE OBJ_SIGN_200_L
                            texSlot = TEX_SIGN_200_L
                        CASE OBJ_SIGN_200_R
                            texSlot = TEX_SIGN_200_R
                        CASE OBJ_SIGN_100_L
                            texSlot = TEX_SIGN_100_L
                        CASE OBJ_SIGN_100_R
                            texSlot = TEX_SIGN_100_R
                        CASE ELSE
                            texSlot = 0
                    END SELECT

                    IF texSlot > 0 THEN
                        boardH = sceneObj(objIndex).heightVal * .70
                        postH = sceneObj(objIndex).heightVal - boardH
                        boardY0 = y0 + postH

                        ' Brake / warning signs must stay visible above the roadway.
                        ' If the road is elevated, the board is lifted to road height and the post
                        ' simply grows longer down to the real terrain.
                        IF trackPath(pointIndex).y - objectGroundY >= SUPPORT_MIN_HEIGHT THEN
                            IF boardY0 < signRoadY + 1.15 THEN boardY0 = signRoadY + 1.15
                        END IF

                        boardY1 = boardY0 + boardH

                        _GLCOLOR4F .10, .10, .10, 1
                        _GLBEGIN _GL_QUADS
                        _GLVERTEX3F vx - .12, y0, vz
                        _GLVERTEX3F vx + .12, y0, vz
                        _GLVERTEX3F vx + .12, boardY0, vz
                        _GLVERTEX3F vx - .12, boardY0, vz
                        _GLEND

                        _GLENABLE _GL_TEXTURE_2D
                        _GLBINDTEXTURE _GL_TEXTURE_2D, tex(texSlot).glId
                        _GLCOLOR4F 1, 1, 1, 1
                        _GLBEGIN _GL_QUADS
                        _GLTEXCOORD2F 0, 1
                        _GLVERTEX3F x0, boardY0, vz
                        _GLTEXCOORD2F 1, 1
                        _GLVERTEX3F x1, boardY0, vz
                        _GLTEXCOORD2F 1, 0
                        _GLVERTEX3F x1, boardY1, vz
                        _GLTEXCOORD2F 0, 0
                        _GLVERTEX3F x0, boardY1, vz
                        _GLEND
                        _GLDISABLE _GL_TEXTURE_2D
                    END IF
                END IF
            END IF
        END IF
    NEXT

    _GLDISABLE _GL_BLEND
    _GLDISABLE _GL_TEXTURE_2D
END SUB



' Sub DrawTrees: kresli stromy kolem trate.

SUB DrawTrees
    DIM slotIndex AS LONG
    DIM pointIndex AS LONG
    DIM sideSign AS SINGLE
    DIM offsetVal AS SINGLE
    DIM treeWorldX AS SINGLE
    DIM treeWorldZ AS SINGLE
    DIM vx AS SINGLE
    DIM vz AS SINGLE
    DIM y0 AS SINGLE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE

    IF gDrawCache.ready = 0 THEN EnsureRenderCache

    _GLENABLE _GL_TEXTURE_2D
    _GLBINDTEXTURE _GL_TEXTURE_2D, tex(TEX_TREE).glId
    _GLENABLE _GL_ALPHA_TEST
    _GLALPHAFUNC _GL_GREATER, .25
    _GLCOLOR3F 1, 1, 1

    FOR slotIndex = 0 TO MAX_TREES - 1
        IF treeObj(slotIndex).active THEN
            pointIndex = treePathIndex(slotIndex)
            sideSign = treeSideSign(slotIndex)
            offsetVal = trackPath(pointIndex).halfWidth + treeOffsetExtra(slotIndex)

            treeWorldX = trackPath(pointIndex).x + trackPath(pointIndex).nx * offsetVal * sideSign
            treeWorldZ = trackPath(pointIndex).z + trackPath(pointIndex).nz * offsetVal * sideSign

            WorldToLocal treeWorldX, treeWorldZ, localX, forwardVal

            IF forwardVal > 2.0 AND forwardVal < 460.0 AND ABS(localX) < 180.0 THEN
                WorldToView treeWorldX, treeWorldZ, vx, vz
                y0 = trackPath(pointIndex).groundY - gCarWorldY + SCENERY_GROUND_BIAS

                _GLPUSHMATRIX
                _GLTRANSLATEF vx, y0, vz
                _GLSCALEF treeObj(slotIndex).widthVal, treeObj(slotIndex).heightVal, 1
                _GLCALLLIST gDrawCache.listId(STATIC_LIST_VSPRITE)
                _GLPOPMATRIX
            END IF
        END IF
    NEXT

    _GLDISABLE _GL_ALPHA_TEST
    _GLDISABLE _GL_TEXTURE_2D
END SUB



' Sub DrawCockpit: kresli HUD kokpit, volant, rychlost a kontrolni texty.

SUB DrawCockpit
    DIM cockpitShift AS SINGLE
    DIM wheelCX AS SINGLE
    DIM wheelCY AS SINGLE
    DIM wheelW AS SINGLE
    DIM wheelH AS SINGLE
    DIM halfWheelW AS SINGLE
    DIM halfWheelH AS SINGLE
    DIM wheelAngle AS SINGLE
    DIM ca AS SINGLE
    DIM sa AS SINGLE
    DIM px0 AS SINGLE
    DIM py0 AS SINGLE
    DIM px1 AS SINGLE
    DIM py1 AS SINGLE
    DIM px2 AS SINGLE
    DIM py2 AS SINGLE
    DIM px3 AS SINGLE
    DIM py3 AS SINGLE
    DIM localX AS SINGLE
    DIM localY AS SINGLE

    _GLMATRIXMODE _GL_PROJECTION
    _GLLOADIDENTITY
    _GLORTHO 0, SCR_W, SCR_H, 0, -1, 1

    _GLMATRIXMODE _GL_MODELVIEW
    _GLLOADIDENTITY

    _GLDISABLE _GL_DEPTH_TEST

    _GLENABLE _GL_TEXTURE_2D
    _GLENABLE _GL_BLEND
    _GLBLENDFUNC _GL_SRC_ALPHA, _GL_ONE_MINUS_SRC_ALPHA
    _GLCOLOR3F 1, 1, 1

    cockpitShift = -gSteerVisual * 22.0

    _GLBINDTEXTURE _GL_TEXTURE_2D, tex(TEX_COCKPIT).glId

    _GLBEGIN _GL_QUADS
    _GLTEXCOORD2F 0, 0
    _GLVERTEX2F cockpitShift, 0
    _GLTEXCOORD2F 1, 0
    _GLVERTEX2F SCR_W + cockpitShift, 0
    _GLTEXCOORD2F 1, 1
    _GLVERTEX2F SCR_W + cockpitShift, SCR_H
    _GLTEXCOORD2F 0, 1
    _GLVERTEX2F cockpitShift, SCR_H
    _GLEND

    wheelCX = SCR_W * .5 + cockpitShift
    wheelCY = SCR_H - 106
    wheelW = 320
    wheelH = 320
    halfWheelW = wheelW * .5
    halfWheelH = wheelH * .5
    wheelAngle = gSteerVisual * .85

    ca = COS(wheelAngle)
    sa = SIN(wheelAngle)

    localX = -halfWheelW
    localY = -halfWheelH
    px0 = wheelCX + localX * ca - localY * sa
    py0 = wheelCY + localX * sa + localY * ca

    localX = halfWheelW
    localY = -halfWheelH
    px1 = wheelCX + localX * ca - localY * sa
    py1 = wheelCY + localX * sa + localY * ca

    localX = halfWheelW
    localY = halfWheelH
    px2 = wheelCX + localX * ca - localY * sa
    py2 = wheelCY + localX * sa + localY * ca

    localX = -halfWheelW
    localY = halfWheelH
    px3 = wheelCX + localX * ca - localY * sa
    py3 = wheelCY + localX * sa + localY * ca

    _GLBINDTEXTURE _GL_TEXTURE_2D, tex(TEX_WHEEL).glId

    _GLBEGIN _GL_QUADS
    _GLTEXCOORD2F 0, 0
    _GLVERTEX2F px0, py0
    _GLTEXCOORD2F 1, 0
    _GLVERTEX2F px1, py1
    _GLTEXCOORD2F 1, 1
    _GLVERTEX2F px2, py2
    _GLTEXCOORD2F 0, 1
    _GLVERTEX2F px3, py3
    _GLEND

    _GLDISABLE _GL_TEXTURE_2D
    DrawCockpitDash
    DrawRightTach

    _GLDISABLE _GL_BLEND
    _GLDISABLE _GL_TEXTURE_2D
    _GLENABLE _GL_DEPTH_TEST
END SUB



' Sub DrawCockpitDash: kresli displej rychlosti, barevnou skalu RPM a pocitadlo kol.

SUB DrawCockpitDash
    DIM speedVal AS LONG
    DIM dashX AS SINGLE
    DIM dashY AS SINGLE
    DIM dashW AS SINGLE
    DIM dashH AS SINGLE

    speedVal = INT(ABS(gCarSpeed) * SPEED_KMH_FACTOR)
    dashX = SCR_W * .5 - 110
    dashY = SCR_H - 226
    dashW = 220
    dashH = 76

    DrawQuad2D dashX, dashY, dashX + dashW, dashY + dashH, .01, .015, .02, .78
    DrawQuad2D dashX + 5, dashY + 5, dashX + dashW - 5, dashY + dashH - 5, .02, .05, .065, .72

    _GLCOLOR4F .84, .95, 1.0, 1.0
    DrawNumber7 dashX + 38, dashY + 12, 1.35, speedVal, 3

    DrawRPMScale2D dashX + 22, dashY + 54, dashW - 44, 11

    _GLCOLOR4F .80, .90, .92, .92
    DrawText2D dashX + 12, dashY - 18, .62, "LAP"
    DrawNumber7 dashX + 56, dashY - 20, .72, gLapCount, 1
END SUB



' Sub DrawRightTach: kresli analogovy otackomer vpravo a prevodovy stupen uvnitr.

SUB DrawRightTach
    DIM cxVal AS SINGLE
    DIM cyVal AS SINGLE
    DIM rVal AS SINGLE
    DIM normVal AS SINGLE
    DIM angVal AS SINGLE
    DIM tickIndex AS LONG
    DIM tickNorm AS SINGLE
    DIM tickAng AS SINGLE
    DIM x0 AS SINGLE
    DIM y0 AS SINGLE
    DIM x1 AS SINGLE
    DIM y1 AS SINGLE
    DIM arcIndex AS LONG
    DIM arcNorm AS SINGLE
    DIM arcAng AS SINGLE
    DIM nextNorm AS SINGLE
    DIM nextAng AS SINGLE
    DIM colR AS SINGLE
    DIM colG AS SINGLE
    DIM colB AS SINGLE

    cxVal = SCR_W - 120
    cyVal = 150
    rVal = 74

    normVal = (gEngineRPM - ENGINE_IDLE_RPM) / (ENGINE_MAX_RPM - ENGINE_IDLE_RPM)
    IF normVal < 0 THEN normVal = 0
    IF normVal > 1 THEN normVal = 1

    DrawQuad2D cxVal - 86, cyVal - 86, cxVal + 86, cyVal + 86, .015, .018, .022, .60
    _GLCOLOR4F .06, .07, .08, .94
    DrawFilledCircle2D cxVal, cyVal, rVal + 8

    _GLLINEWIDTH 4
    FOR arcIndex = 0 TO 31
        arcNorm = arcIndex / 32.0
        nextNorm = (arcIndex + 1) / 32.0

        IF arcNorm < .5 THEN
            colR = arcNorm * 2.0
            colG = .88
            colB = .08
        ELSE
            colR = .95
            colG = .88 - (arcNorm - .5) * 1.65
            IF colG < .06 THEN colG = .06
            colB = .04
        END IF

        IF arcNorm <= normVal THEN
            _GLCOLOR4F colR, colG, colB, 1.0
        ELSE
            _GLCOLOR4F colR * .22, colG * .22, colB * .22, .72
        END IF

        arcAng = (RPM_GAUGE_MIN_ANGLE + (RPM_GAUGE_MAX_ANGLE - RPM_GAUGE_MIN_ANGLE) * arcNorm) * PI_VAL / 180.0
        nextAng = (RPM_GAUGE_MIN_ANGLE + (RPM_GAUGE_MAX_ANGLE - RPM_GAUGE_MIN_ANGLE) * nextNorm) * PI_VAL / 180.0

        _GLBEGIN _GL_LINES
        _GLVERTEX2F cxVal + COS(arcAng) * rVal, cyVal + SIN(arcAng) * rVal
        _GLVERTEX2F cxVal + COS(nextAng) * rVal, cyVal + SIN(nextAng) * rVal
        _GLEND
    NEXT
    _GLLINEWIDTH 1

    FOR tickIndex = 0 TO 8
        tickNorm = tickIndex / 8.0
        tickAng = (RPM_GAUGE_MIN_ANGLE + (RPM_GAUGE_MAX_ANGLE - RPM_GAUGE_MIN_ANGLE) * tickNorm) * PI_VAL / 180.0
        x0 = cxVal + COS(tickAng) * (rVal - 12)
        y0 = cyVal + SIN(tickAng) * (rVal - 12)
        x1 = cxVal + COS(tickAng) * (rVal - 2)
        y1 = cyVal + SIN(tickAng) * (rVal - 2)
        _GLCOLOR4F .86, .90, .92, .85
        _GLBEGIN _GL_LINES
        _GLVERTEX2F x0, y0
        _GLVERTEX2F x1, y1
        _GLEND
    NEXT

    angVal = (RPM_GAUGE_MIN_ANGLE + (RPM_GAUGE_MAX_ANGLE - RPM_GAUGE_MIN_ANGLE) * normVal) * PI_VAL / 180.0
    DrawNeedle2D cxVal, cyVal, angVal, rVal - 18

    _GLCOLOR4F .16, .18, .20, 1.0
    DrawFilledCircle2D cxVal, cyVal, 4.0

    _GLCOLOR4F .96, .98, 1.0, 1.0
    DrawGear2D cxVal - 13, cyVal - 21, 1.55
END SUB



' Sub DrawRearMirrors: vykresli dve zrcatka jako kratky zadni perspektivni pohled.

SUB DrawRearMirrors
    DIM mirrorW AS LONG
    DIM mirrorH AS LONG
    DIM mirrorY AS LONG
    DIM leftX AS LONG
    DIM rightX AS LONG

    mirrorW = 210
    mirrorH = 94
    mirrorY = 246
    leftX = 34
    rightX = SCR_W - mirrorW - 34

    DrawOneMirror leftX, mirrorY, mirrorW, mirrorH, -1.0
    DrawOneMirror rightX, mirrorY, mirrorW, mirrorH, 1.0

    DrawMirrorFrame leftX, mirrorY, mirrorW, mirrorH, "L"
    DrawMirrorFrame rightX, mirrorY, mirrorW, mirrorH, "R"
END SUB



' Sub DrawOneMirror: lehky zadni pohled bez druheho renderu cele sceny.

SUB DrawOneMirror (mirrorX AS LONG, mirrorY AS LONG, mirrorW AS LONG, mirrorH AS LONG, sideSign AS SINGLE)
    DIM x0 AS SINGLE
    DIM y0 AS SINGLE
    DIM x1 AS SINGLE
    DIM y1 AS SINGLE

    x0 = mirrorX
    y0 = mirrorY
    x1 = mirrorX + mirrorW
    y1 = mirrorY + mirrorH

    _GLVIEWPORT 0, 0, SCR_W, SCR_H
    _GLMATRIXMODE _GL_PROJECTION
    _GLLOADIDENTITY
    _GLORTHO 0, SCR_W, SCR_H, 0, -1, 1

    _GLMATRIXMODE _GL_MODELVIEW
    _GLLOADIDENTITY

    _GLDISABLE _GL_DEPTH_TEST
    _GLDISABLE _GL_TEXTURE_2D
    _GLENABLE _GL_BLEND
    _GLBLENDFUNC _GL_SRC_ALPHA, _GL_ONE_MINUS_SRC_ALPHA

    _GLENABLE _GL_SCISSOR_TEST
    _GLSCISSOR mirrorX, SCR_H - mirrorY - mirrorH, mirrorW, mirrorH

    ' Tmavy podklad zrcatka. Silnice se kresli pres celou vysku zrcatka,
    ' aby to nepsobilo jako zlomena minimapa uprostred okna.
    DrawQuad2D x0, y0, x1, y1, .06, .14, .12, .98

    DrawMirrorRoad mirrorX, mirrorY, mirrorW, mirrorH, sideSign
    DrawMirrorTunnel mirrorX, mirrorY, mirrorW, mirrorH, sideSign

    ' Zrcatko zamerne nekresli tribuny/stromy/okolni dekorace.
    ' Presna dekorace by vyzadovala druhy 3D render sceny; levna 2D nahrada byla nepresna a brzdila hru.
    ' Sem se pozdeji pripoji oponenti: pro kazde auto za formuli volej DrawMirrorVehicle.
    ' Priklad napojeni budouciho soupee:
    ' DrawMirrorVehicle mirrorX, mirrorY, mirrorW, mirrorH, sideSign, oppX, oppZ, oppY, 1.8, 1.0, .10, .08

    _GLDISABLE _GL_SCISSOR_TEST
END SUB



' Sub DrawMirrorRoad: levny souvisly zadni pohled na usek realne trate.

SUB DrawMirrorRoad (mirrorX AS LONG, mirrorY AS LONG, mirrorW AS LONG, mirrorH AS LONG, sideSign AS SINGLE)
    DIM bandIndex AS LONG
    DIM bandCount AS LONG
    DIM pointIndex0 AS LONG
    DIM pointIndex1 AS LONG
    DIM behindStep AS LONG
    DIM curbW AS SINGLE
    DIM roadHalf0 AS SINGLE
    DIM roadHalf1 AS SINGLE
    DIM row0 AS SINGLE
    DIM row1 AS SINGLE
    DIM dotVal AS SINGLE
    DIM lx0 AS SINGLE
    DIM lz0 AS SINGLE
    DIM rx0 AS SINGLE
    DIM rz0 AS SINGLE
    DIM lx1 AS SINGLE
    DIM lz1 AS SINGLE
    DIM rx1 AS SINGLE
    DIM rz1 AS SINGLE
    DIM olx0 AS SINGLE
    DIM olz0 AS SINGLE
    DIM orx0 AS SINGLE
    DIM orz0 AS SINGLE
    DIM olx1 AS SINGLE
    DIM olz1 AS SINGLE
    DIM orx1 AS SINGLE
    DIM orz1 AS SINGLE
    DIM sx0 AS SINGLE
    DIM sy0 AS SINGLE
    DIM sx1 AS SINGLE
    DIM sy1 AS SINGLE
    DIM sx2 AS SINGLE
    DIM sy2 AS SINGLE
    DIM sx3 AS SINGLE
    DIM sy3 AS SINGLE
    DIM shadeVal AS SINGLE
    DIM lineW0 AS SINGLE
    DIM lineW1 AS SINGLE
    DIM cx0 AS SINGLE
    DIM cz0 AS SINGLE
    DIM cx1 AS SINGLE
    DIM cz1 AS SINGLE
    DIM cnx0 AS SINGLE
    DIM cnz0 AS SINGLE
    DIM cnx1 AS SINGLE
    DIM cnz1 AS SINGLE
    DIM stripeStep AS LONG

    ' Souvisla mirror-LOD silnice: misto samostatnych realnych segmentu s tvrdym
    ' cullingem kreslime pruh z pravidelnych vzorku trackPath() za autem.
    ' Tm nezustava v zrcatku jeden segment silnice, mezera, dalsi segment.
    bandCount = 34
    curbW = .56

    dotVal = SIN(gCarYaw) * trackPath(gNearestIndex).tx + COS(gCarYaw) * trackPath(gNearestIndex).tz
    IF dotVal >= 0 THEN
        behindStep = -1
    ELSE
        behindStep = 1
    END IF

    FOR bandIndex = 0 TO bandCount - 1
        pointIndex0 = gNearestIndex + behindStep * bandIndex
        DO WHILE pointIndex0 < 0
            pointIndex0 = pointIndex0 + trackCount
        LOOP
        DO WHILE pointIndex0 >= trackCount
            pointIndex0 = pointIndex0 - trackCount
        LOOP

        pointIndex1 = gNearestIndex + behindStep * (bandIndex + 1)
        DO WHILE pointIndex1 < 0
            pointIndex1 = pointIndex1 + trackCount
        LOOP
        DO WHILE pointIndex1 >= trackCount
            pointIndex1 = pointIndex1 - trackCount
        LOOP

        row0 = bandIndex / bandCount
        row1 = (bandIndex + 1) / bandCount

        roadHalf0 = trackPath(pointIndex0).halfWidth
        roadHalf1 = trackPath(pointIndex1).halfWidth

        lx0 = trackPath(pointIndex0).x + trackPath(pointIndex0).nx * roadHalf0
        lz0 = trackPath(pointIndex0).z + trackPath(pointIndex0).nz * roadHalf0
        rx0 = trackPath(pointIndex0).x - trackPath(pointIndex0).nx * roadHalf0
        rz0 = trackPath(pointIndex0).z - trackPath(pointIndex0).nz * roadHalf0
        lx1 = trackPath(pointIndex1).x + trackPath(pointIndex1).nx * roadHalf1
        lz1 = trackPath(pointIndex1).z + trackPath(pointIndex1).nz * roadHalf1
        rx1 = trackPath(pointIndex1).x - trackPath(pointIndex1).nx * roadHalf1
        rz1 = trackPath(pointIndex1).z - trackPath(pointIndex1).nz * roadHalf1

        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, lx0, lz0, row0, sx0, sy0
        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, rx0, rz0, row0, sx1, sy1
        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, rx1, rz1, row1, sx2, sy2
        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, lx1, lz1, row1, sx3, sy3

        shadeVal = .13 + row0 * .08
        IF shadeVal > .24 THEN shadeVal = .24

        _GLCOLOR4F shadeVal, shadeVal + .012, shadeVal + .016, .98
        _GLBEGIN _GL_QUADS
        _GLVERTEX2F sx0, sy0
        _GLVERTEX2F sx1, sy1
        _GLVERTEX2F sx2, sy2
        _GLVERTEX2F sx3, sy3
        _GLEND

        ' leva obruba jako souvisly strip podle skutecneho smeru trate
        olx0 = trackPath(pointIndex0).x + trackPath(pointIndex0).nx * (roadHalf0 + curbW)
        olz0 = trackPath(pointIndex0).z + trackPath(pointIndex0).nz * (roadHalf0 + curbW)
        olx1 = trackPath(pointIndex1).x + trackPath(pointIndex1).nx * (roadHalf1 + curbW)
        olz1 = trackPath(pointIndex1).z + trackPath(pointIndex1).nz * (roadHalf1 + curbW)

        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, olx0, olz0, row0, sx0, sy0
        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, lx0, lz0, row0, sx1, sy1
        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, lx1, lz1, row1, sx2, sy2
        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, olx1, olz1, row1, sx3, sy3

        stripeStep = bandIndex AND 1
        IF stripeStep = 0 THEN
            _GLCOLOR4F .90, .05, .04, .88
        ELSE
            _GLCOLOR4F .92, .92, .86, .88
        END IF
        _GLBEGIN _GL_QUADS
        _GLVERTEX2F sx0, sy0
        _GLVERTEX2F sx1, sy1
        _GLVERTEX2F sx2, sy2
        _GLVERTEX2F sx3, sy3
        _GLEND

        ' prava obruba jako souvisly strip podle skutecneho smeru trate
        orx0 = trackPath(pointIndex0).x - trackPath(pointIndex0).nx * (roadHalf0 + curbW)
        orz0 = trackPath(pointIndex0).z - trackPath(pointIndex0).nz * (roadHalf0 + curbW)
        orx1 = trackPath(pointIndex1).x - trackPath(pointIndex1).nx * (roadHalf1 + curbW)
        orz1 = trackPath(pointIndex1).z - trackPath(pointIndex1).nz * (roadHalf1 + curbW)

        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, rx0, rz0, row0, sx0, sy0
        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, orx0, orz0, row0, sx1, sy1
        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, orx1, orz1, row1, sx2, sy2
        MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, rx1, rz1, row1, sx3, sy3

        IF stripeStep = 0 THEN
            _GLCOLOR4F .92, .92, .86, .88
        ELSE
            _GLCOLOR4F .90, .05, .04, .88
        END IF
        _GLBEGIN _GL_QUADS
        _GLVERTEX2F sx0, sy0
        _GLVERTEX2F sx1, sy1
        _GLVERTEX2F sx2, sy2
        _GLVERTEX2F sx3, sy3
        _GLEND

        ' prerusovana stredova cara. Asfalt zustava souvisly; preruseni se tyka jen cary.
        IF (bandIndex MOD 4) < 2 THEN
            lineW0 = .18
            lineW1 = .18
            cx0 = trackPath(pointIndex0).x
            cz0 = trackPath(pointIndex0).z
            cx1 = trackPath(pointIndex1).x
            cz1 = trackPath(pointIndex1).z
            cnx0 = trackPath(pointIndex0).nx
            cnz0 = trackPath(pointIndex0).nz
            cnx1 = trackPath(pointIndex1).nx
            cnz1 = trackPath(pointIndex1).nz

            MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, cx0 + cnx0 * lineW0, cz0 + cnz0 * lineW0, row0, sx0, sy0
            MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, cx0 - cnx0 * lineW0, cz0 - cnz0 * lineW0, row0, sx1, sy1
            MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, cx1 - cnx1 * lineW1, cz1 - cnz1 * lineW1, row1, sx2, sy2
            MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, cx1 + cnx1 * lineW1, cz1 + cnz1 * lineW1, row1, sx3, sy3

            _GLCOLOR4F .94, .90, .60, .76
            _GLBEGIN _GL_QUADS
            _GLVERTEX2F sx0, sy0
            _GLVERTEX2F sx1, sy1
            _GLVERTEX2F sx2, sy2
            _GLVERTEX2F sx3, sy3
            _GLEND
        END IF
    NEXT
END SUB



' Sub DrawMirrorTunnel: levna 2D nahrada tunelu v zadnich zrcatkach.
' Zrcatka nepouzivaji druhy 3D render, proto se kresli stejnym mirror-LOD
' vzorkovanim jako silnice: bocni steny + strecha nad tunelovymi segmenty.

SUB DrawMirrorTunnel (mirrorX AS LONG, mirrorY AS LONG, mirrorW AS LONG, mirrorH AS LONG, sideSign AS SINGLE)
    DIM bandIndex AS LONG
    DIM bandCount AS LONG
    DIM pointIndex0 AS LONG
    DIM pointIndex1 AS LONG
    DIM behindStep AS LONG
    DIM dotVal AS SINGLE
    DIM row0 AS SINGLE
    DIM row1 AS SINGLE
    DIM roadHalf0 AS SINGLE
    DIM roadHalf1 AS SINGLE
    DIM edge0 AS SINGLE
    DIM edge1 AS SINGLE
    DIM lx0 AS SINGLE
    DIM lz0 AS SINGLE
    DIM rx0 AS SINGLE
    DIM rz0 AS SINGLE
    DIM lx1 AS SINGLE
    DIM lz1 AS SINGLE
    DIM rx1 AS SINGLE
    DIM rz1 AS SINGLE
    DIM sxL0 AS SINGLE
    DIM syL0 AS SINGLE
    DIM sxR0 AS SINGLE
    DIM syR0 AS SINGLE
    DIM sxL1 AS SINGLE
    DIM syL1 AS SINGLE
    DIM sxR1 AS SINGLE
    DIM syR1 AS SINGLE
    DIM wallRise0 AS SINGLE
    DIM wallRise1 AS SINGLE
    DIM sideSpread0 AS SINGLE
    DIM sideSpread1 AS SINGLE
    DIM leftScreen0 AS SINGLE
    DIM rightScreen0 AS SINGLE
    DIM leftScreen1 AS SINGLE
    DIM rightScreen1 AS SINGLE
    DIM topL0 AS SINGLE
    DIM topR0 AS SINGLE
    DIM topL1 AS SINGLE
    DIM topR1 AS SINGLE
    DIM yTopL0 AS SINGLE
    DIM yTopR0 AS SINGLE
    DIM yTopL1 AS SINGLE
    DIM yTopR1 AS SINGLE
    DIM portalBand AS _BYTE
    DIM slotVal AS LONG
    DIM lampX0 AS SINGLE
    DIM lampX1 AS SINGLE
    DIM lampY0 AS SINGLE
    DIM lampY1 AS SINGLE
    DIM sosX0 AS SINGLE
    DIM sosX1 AS SINGLE
    DIM sosY0 AS SINGLE
    DIM sosY1 AS SINGLE
    DIM signX0 AS SINGLE
    DIM signX1 AS SINGLE
    DIM signY0 AS SINGLE
    DIM signY1 AS SINGLE

    IF TUNNEL_TEST_ON = 0 THEN EXIT SUB
    IF trackCount < 2 THEN EXIT SUB

    bandCount = 34
    dotVal = SIN(gCarYaw) * trackPath(gNearestIndex).tx + COS(gCarYaw) * trackPath(gNearestIndex).tz
    IF dotVal >= 0 THEN
        behindStep = -1
    ELSE
        behindStep = 1
    END IF

    FOR bandIndex = 0 TO bandCount - 1
        pointIndex0 = gNearestIndex + behindStep * bandIndex
        DO WHILE pointIndex0 < 0
            pointIndex0 = pointIndex0 + trackCount
        LOOP
        DO WHILE pointIndex0 >= trackCount
            pointIndex0 = pointIndex0 - trackCount
        LOOP

        pointIndex1 = gNearestIndex + behindStep * (bandIndex + 1)
        DO WHILE pointIndex1 < 0
            pointIndex1 = pointIndex1 + trackCount
        LOOP
        DO WHILE pointIndex1 >= trackCount
            pointIndex1 = pointIndex1 - trackCount
        LOOP

        IF pointIndex0 >= TUNNEL_A_START AND pointIndex0 < TUNNEL_A_END THEN
            row0 = bandIndex / bandCount
            row1 = (bandIndex + 1) / bandCount

            roadHalf0 = trackPath(pointIndex0).halfWidth
            roadHalf1 = trackPath(pointIndex1).halfWidth
            edge0 = roadHalf0 + TUNNEL_SIDE_PAD
            edge1 = roadHalf1 + TUNNEL_SIDE_PAD

            lx0 = trackPath(pointIndex0).x + trackPath(pointIndex0).nx * edge0
            lz0 = trackPath(pointIndex0).z + trackPath(pointIndex0).nz * edge0
            rx0 = trackPath(pointIndex0).x - trackPath(pointIndex0).nx * edge0
            rz0 = trackPath(pointIndex0).z - trackPath(pointIndex0).nz * edge0
            lx1 = trackPath(pointIndex1).x + trackPath(pointIndex1).nx * edge1
            lz1 = trackPath(pointIndex1).z + trackPath(pointIndex1).nz * edge1
            rx1 = trackPath(pointIndex1).x - trackPath(pointIndex1).nx * edge1
            rz1 = trackPath(pointIndex1).z - trackPath(pointIndex1).nz * edge1

            MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, lx0, lz0, row0, sxL0, syL0
            MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, rx0, rz0, row0, sxR0, syR0
            MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, lx1, lz1, row1, sxL1, syL1
            MirrorRoadBandPoint mirrorX, mirrorY, mirrorW, mirrorH, sideSign, rx1, rz1, row1, sxR1, syR1

            IF sxL0 < sxR0 THEN
                leftScreen0 = sxL0
                rightScreen0 = sxR0
            ELSE
                leftScreen0 = sxR0
                rightScreen0 = sxL0
            END IF
            IF sxL1 < sxR1 THEN
                leftScreen1 = sxL1
                rightScreen1 = sxR1
            ELSE
                leftScreen1 = sxR1
                rightScreen1 = sxL1
            END IF

            wallRise0 = 40.0 - row0 * 24.0
            wallRise1 = 40.0 - row1 * 24.0
            IF wallRise0 < 12.0 THEN wallRise0 = 12.0
            IF wallRise1 < 12.0 THEN wallRise1 = 12.0

            sideSpread0 = 18.0 - row0 * 8.0
            sideSpread1 = 18.0 - row1 * 8.0
            IF sideSpread0 < 8.0 THEN sideSpread0 = 8.0
            IF sideSpread1 < 8.0 THEN sideSpread1 = 8.0

            topL0 = leftScreen0 - sideSpread0
            topL1 = leftScreen1 - sideSpread1
            topR0 = rightScreen0 + sideSpread0
            topR1 = rightScreen1 + sideSpread1
            yTopL0 = syL0 - wallRise0
            yTopL1 = syL1 - wallRise1
            yTopR0 = syR0 - wallRise0
            yTopR1 = syR1 - wallRise1

            _GLBEGIN _GL_QUADS

            ' Leva stena v zrcatku.
            _GLCOLOR4F .10, .10, .11, .70
            _GLVERTEX2F leftScreen0, syL0
            _GLVERTEX2F leftScreen1, syL1
            _GLVERTEX2F topL1, yTopL1
            _GLVERTEX2F topL0, yTopL0

            ' Prava stena v zrcatku.
            _GLCOLOR4F .09, .09, .10, .70
            _GLVERTEX2F rightScreen1, syR1
            _GLVERTEX2F rightScreen0, syR0
            _GLVERTEX2F topR0, yTopR0
            _GLVERTEX2F topR1, yTopR1

            ' Strop v zrcatku.
            _GLCOLOR4F .07, .07, .08, .82
            _GLVERTEX2F topL0, yTopL0
            _GLVERTEX2F topL1, yTopL1
            _GLVERTEX2F topR1, yTopR1
            _GLVERTEX2F topR0, yTopR0

            _GLEND

            slotVal = pointIndex0 - TUNNEL_A_START
            IF (slotVal MOD TUNNEL_LAMP_STEP) = 0 THEN
                lampX0 = topL0 + (topR0 - topL0) * .38
                lampX1 = topL0 + (topR0 - topL0) * .62
                lampY0 = yTopL0 + 2.5
                lampY1 = lampY0 + 3.4
                _GLCOLOR4F .98, .90, .52, .90
                _GLBEGIN _GL_QUADS
                _GLVERTEX2F lampX0, lampY0
                _GLVERTEX2F lampX1, lampY0
                _GLVERTEX2F lampX1, lampY1
                _GLVERTEX2F lampX0, lampY1
                _GLEND
            END IF

            IF slotVal > 3 AND (slotVal MOD TUNNEL_SOS_STEP) = 0 THEN
                IF ((slotVal \ TUNNEL_SOS_STEP) MOD 2) = 0 THEN
                    sosX0 = leftScreen0 + 3.0
                    sosX1 = leftScreen0 + 16.0
                ELSE
                    sosX0 = rightScreen0 - 16.0
                    sosX1 = rightScreen0 - 3.0
                END IF
                sosY0 = syL0 - wallRise0 * .48
                sosY1 = sosY0 + 8.0
                _GLCOLOR4F .10, .48, .24, .88
                _GLBEGIN _GL_QUADS
                _GLVERTEX2F sosX0, sosY0
                _GLVERTEX2F sosX1, sosY0
                _GLVERTEX2F sosX1, sosY1
                _GLVERTEX2F sosX0, sosY1
                _GLEND
            END IF

            IF slotVal > 4 AND (slotVal MOD TUNNEL_SIGN_STEP) = 0 THEN
                signX0 = topL0 + (topR0 - topL0) * .32
                signX1 = topL0 + (topR0 - topL0) * .68
                signY0 = yTopL0 + wallRise0 * .18
                signY1 = signY0 + 7.0
                _GLCOLOR4F .06, .45, .32, .86
                _GLBEGIN _GL_QUADS
                _GLVERTEX2F signX0, signY0
                _GLVERTEX2F signX1, signY0
                _GLVERTEX2F signX1, signY1
                _GLVERTEX2F signX0, signY1
                _GLEND
            END IF

            portalBand = 0
            IF pointIndex0 = TUNNEL_A_START THEN portalBand = -1
            IF pointIndex0 = TUNNEL_A_END - 1 THEN portalBand = -1
            IF portalBand THEN
                _GLCOLOR4F .25, .25, .26, .88
                _GLBEGIN _GL_LINE_LOOP
                _GLVERTEX2F topL0, yTopL0
                _GLVERTEX2F topR0, yTopR0
                _GLVERTEX2F rightScreen0, syR0
                _GLVERTEX2F leftScreen0, syL0
                _GLEND
            END IF
        END IF
    NEXT
END SUB



' Sub MirrorRoadBandPoint: prevede bod trate do souradnic souvisleho pruhu zrcatka.

SUB MirrorRoadBandPoint (mirrorX AS LONG, mirrorY AS LONG, mirrorW AS LONG, mirrorH AS LONG, sideSign AS SINGLE, worldX AS SINGLE, worldZ AS SINGLE, rowNorm AS SINGLE, sxVal AS SINGLE, syVal AS SINGLE)
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM viewX AS SINGLE
    DIM scaleVal AS SINGLE
    DIM centerX AS SINGLE
    DIM topY AS SINGLE
    DIM bottomY AS SINGLE
    DIM depthVal AS SINGLE
    DIM rowVal AS SINGLE

    WorldToLocal worldX, worldZ, localX, forwardVal

    rowVal = rowNorm
    IF rowVal < 0.0 THEN rowVal = 0.0
    IF rowVal > 1.0 THEN rowVal = 1.0

    centerX = mirrorX + mirrorW * .5
    topY = mirrorY + 1.0
    bottomY = mirrorY + mirrorH - 1.0

    ' Y poloha se ridi poradim vzorku za autem, ne tvrdym cullingem projekce.
    ' Tim zrcatko nevynechava cele kusy silnice v zatackach.
    depthVal = .25 + rowVal * 12.0
    viewX = localX - sideSign * 2.15 - sideSign * depthVal * .045
    scaleVal = 86.0 / (depthVal + 3.4)

    sxVal = centerX + viewX * scaleVal
    syVal = bottomY - (rowVal ^ .72) * (bottomY - topY)
END SUB


' Sub MirrorProject: projekce svetoveho bodu do kratkeho zadniho zrcatka.

SUB MirrorProject (mirrorX AS LONG, mirrorY AS LONG, mirrorW AS LONG, mirrorH AS LONG, sideSign AS SINGLE, worldX AS SINGLE, worldZ AS SINGLE, worldY AS SINGLE, sxVal AS SINGLE, syVal AS SINGLE, visibleVal AS _BYTE)
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM backDist AS SINGLE
    DIM viewX AS SINGLE
    DIM scaleVal AS SINGLE
    DIM centerX AS SINGLE
    DIM bottomY AS SINGLE
    DIM topY AS SINGLE
    DIM depthNorm AS SINGLE
    DIM farDist AS SINGLE

    visibleVal = 0
    sxVal = mirrorX + mirrorW * .5
    syVal = mirrorY + mirrorH * .5

    WorldToLocal worldX, worldZ, localX, forwardVal
    backDist = -forwardVal

    farDist = 12.0

    IF backDist < -1.0 THEN EXIT SUB
    IF backDist < .25 THEN backDist = .25
    IF backDist > farDist THEN EXIT SUB

    centerX = mirrorX + mirrorW * .5
    topY = mirrorY + 3.0
    bottomY = mirrorY + mirrorH - 4.0

    ' Side mirror: kamera je kousek vlevo/vpravo a lehce hledi ven od osy auta.
    viewX = localX - sideSign * 2.2 - sideSign * backDist * .060
    scaleVal = 92.0 / (backDist + 3.0)
    depthNorm = (backDist - .25) / (farDist - .25)
    IF depthNorm < 0.0 THEN depthNorm = 0.0
    IF depthNorm > 1.0 THEN depthNorm = 1.0

    sxVal = centerX - viewX * scaleVal
    syVal = bottomY - depthNorm * (bottomY - topY)
    syVal = syVal - (worldY - gCarWorldY) * scaleVal * .10

    IF sxVal < mirrorX - 45 THEN EXIT SUB
    IF sxVal > mirrorX + mirrorW + 45 THEN EXIT SUB
    IF syVal < mirrorY - 18 THEN EXIT SUB
    IF syVal > mirrorY + mirrorH + 18 THEN EXIT SUB

    visibleVal = -1
END SUB



' Sub DrawMirrorVehicle: perspektivni znacka budouciho auta/oponenta za formuli.

SUB DrawMirrorVehicle (mirrorX AS LONG, mirrorY AS LONG, mirrorW AS LONG, mirrorH AS LONG, sideSign AS SINGLE, worldX AS SINGLE, worldZ AS SINGLE, worldY AS SINGLE, carW AS SINGLE, rVal AS SINGLE, gVal AS SINGLE, bVal AS SINGLE)
    DIM sxVal AS SINGLE
    DIM syVal AS SINGLE
    DIM visibleVal AS _BYTE
    DIM localX AS SINGLE
    DIM forwardVal AS SINGLE
    DIM backDist AS SINGLE
    DIM markW AS SINGLE
    DIM markH AS SINGLE

    MirrorProject mirrorX, mirrorY, mirrorW, mirrorH, sideSign, worldX, worldZ, worldY, sxVal, syVal, visibleVal
    IF NOT visibleVal THEN EXIT SUB

    WorldToLocal worldX, worldZ, localX, forwardVal
    backDist = -forwardVal
    markW = carW * (80.0 / (backDist + 4.0))
    markH = markW * .42
    IF markW < 5.0 THEN markW = 5.0
    IF markW > 34.0 THEN markW = 34.0

    DrawQuad2D sxVal - markW * .5, syVal - markH, sxVal + markW * .5, syVal, rVal, gVal, bVal, .95
    DrawQuad2D sxVal - markW * .30, syVal - markH * 1.35, sxVal + markW * .30, syVal - markH * .72, .05, .06, .07, .92
END SUB



' Sub DrawMirrorFrame: nakresli ramecek a jemne sklo pres zrcatkovy viewport.

SUB DrawMirrorFrame (mirrorX AS LONG, mirrorY AS LONG, mirrorW AS LONG, mirrorH AS LONG, labelVal AS STRING)
    DIM x0 AS SINGLE
    DIM y0 AS SINGLE
    DIM x1 AS SINGLE
    DIM y1 AS SINGLE

    x0 = mirrorX
    y0 = mirrorY
    x1 = mirrorX + mirrorW
    y1 = mirrorY + mirrorH

    _GLMATRIXMODE _GL_PROJECTION
    _GLLOADIDENTITY
    _GLORTHO 0, SCR_W, SCR_H, 0, -1, 1

    _GLMATRIXMODE _GL_MODELVIEW
    _GLLOADIDENTITY

    _GLDISABLE _GL_DEPTH_TEST
    _GLDISABLE _GL_TEXTURE_2D
    _GLDISABLE _GL_SCISSOR_TEST
    _GLENABLE _GL_BLEND
    _GLBLENDFUNC _GL_SRC_ALPHA, _GL_ONE_MINUS_SRC_ALPHA

    ' Vnejsi a vnitrni ramecek se kresli po pruzich, ne pres obsah zrcatka.
    DrawQuad2D x0 - 6, y0 - 6, x1 + 6, y0 - 3, .015, .016, .018, .92
    DrawQuad2D x0 - 6, y1 + 3, x1 + 6, y1 + 6, .015, .016, .018, .92
    DrawQuad2D x0 - 6, y0 - 3, x0 - 3, y1 + 3, .015, .016, .018, .92
    DrawQuad2D x1 + 3, y0 - 3, x1 + 6, y1 + 3, .015, .016, .018, .92

    DrawQuad2D x0 - 3, y0 - 3, x1 + 3, y0, .24, .27, .29, .90
    DrawQuad2D x0 - 3, y1, x1 + 3, y1 + 3, .24, .27, .29, .90
    DrawQuad2D x0 - 3, y0, x0, y1, .24, .27, .29, .90
    DrawQuad2D x1, y0, x1 + 3, y1, .24, .27, .29, .90

    ' Do not draw a full glass rectangle over the mirror view here.
    ' Even a translucent overlay can visually erase the cheap road animation on some GL states.

    _GLCOLOR4F .84, .90, .94, .88
    _GLBEGIN _GL_LINE_LOOP
    _GLVERTEX2F x0, y0
    _GLVERTEX2F x1, y0
    _GLVERTEX2F x1, y1
    _GLVERTEX2F x0, y1
    _GLEND

    _GLCOLOR4F .92, .96, 1.0, .92
    DrawText2D x0 + 8, y0 + 8, .55, labelVal
END SUB



' Sub DrawRPMScale2D: kresli vodorovnou barevnou RPM skalu s bilym ukazatelem.

SUB DrawRPMScale2D (xVal AS SINGLE, yVal AS SINGLE, wVal AS SINGLE, hVal AS SINGLE)
    DIM segIndex AS LONG
    DIM segCount AS LONG
    DIM posVal AS SINGLE
    DIM nextPos AS SINGLE
    DIM normVal AS SINGLE
    DIM markX AS SINGLE
    DIM colR AS SINGLE
    DIM colG AS SINGLE
    DIM colB AS SINGLE

    segCount = 36
    normVal = (gEngineRPM - ENGINE_IDLE_RPM) / (ENGINE_MAX_RPM - ENGINE_IDLE_RPM)
    IF normVal < 0 THEN normVal = 0
    IF normVal > 1 THEN normVal = 1

    FOR segIndex = 0 TO segCount - 1
        posVal = segIndex / (segCount - 1)
        nextPos = (segIndex + 1) / segCount

        IF posVal < .5 THEN
            colR = posVal * 2.0
            colG = .88
            colB = .08
        ELSE
            colR = .95
            colG = .88 - (posVal - .5) * 1.65
            IF colG < .06 THEN colG = .06
            colB = .04
        END IF

        IF posVal > normVal THEN
            colR = colR * .20
            colG = colG * .20
            colB = colB * .20
        END IF

        DrawQuad2D xVal + wVal * (segIndex / segCount), yVal, xVal + wVal * nextPos - 1, yVal + hVal, colR, colG, colB, .95
    NEXT

    markX = xVal + wVal * normVal
    DrawQuad2D markX - 2, yVal - 3, markX + 2, yVal + hVal + 3, 1, 1, 1, 1
END SUB



' Sub DrawQuad2D: pomocny vyplneny obdelnik v 2D OpenGL overlayi.

SUB DrawQuad2D (x0 AS SINGLE, y0 AS SINGLE, x1 AS SINGLE, y1 AS SINGLE, rVal AS SINGLE, gVal AS SINGLE, bVal AS SINGLE, aVal AS SINGLE)
    _GLCOLOR4F rVal, gVal, bVal, aVal
    _GLBEGIN _GL_QUADS
    _GLVERTEX2F x0, y0
    _GLVERTEX2F x1, y0
    _GLVERTEX2F x1, y1
    _GLVERTEX2F x0, y1
    _GLEND
END SUB



' Sub DrawSegmentRect2D: segmentovy obdelnik pouzity digitalnimi znaky.

SUB DrawSegmentRect2D (xVal AS SINGLE, yVal AS SINGLE, wVal AS SINGLE, hVal AS SINGLE)
    _GLBEGIN _GL_QUADS
    _GLVERTEX2F xVal, yVal
    _GLVERTEX2F xVal + wVal, yVal
    _GLVERTEX2F xVal + wVal, yVal + hVal
    _GLVERTEX2F xVal, yVal + hVal
    _GLEND
END SUB



' Sub DrawDigit7: kresli jednu cislici sedmisegmentovym stylem.

SUB DrawDigit7 (xVal AS SINGLE, yVal AS SINGLE, sizeVal AS SINGLE, digitVal AS LONG)
    DIM maskVal AS LONG
    DIM wVal AS SINGLE
    DIM hVal AS SINGLE
    DIM tVal AS SINGLE

    wVal = 14.0 * sizeVal
    hVal = 24.0 * sizeVal
    tVal = 3.0 * sizeVal

    SELECT CASE digitVal
        CASE 0
            maskVal = 63 ' top + upper right + lower right + bottom + lower left + upper left.
        CASE 1
            maskVal = 6 ' upper right + lower right.
        CASE 2
            maskVal = 91 ' top + upper right + middle + lower left + bottom.
        CASE 3
            maskVal = 79 ' top + upper right + middle + lower right + bottom.
        CASE 4
            maskVal = 102 ' upper left + middle + upper right + lower right.
        CASE 5
            maskVal = 109 ' top + upper left + middle + lower right + bottom.
        CASE 6
            maskVal = 125 ' top + upper left + middle + lower left + lower right + bottom.
        CASE 7
            maskVal = 7 ' top + upper right + lower right.
        CASE 8
            maskVal = 127 ' all segments.
        CASE 9
            maskVal = 111 ' top + upper left + upper right + middle + lower right + bottom.
        CASE ELSE
            maskVal = 0
    END SELECT

    IF (maskVal AND 1) <> 0 THEN DrawSegmentRect2D xVal + tVal, yVal, wVal - tVal * 2, tVal
    IF (maskVal AND 2) <> 0 THEN DrawSegmentRect2D xVal + wVal - tVal, yVal + tVal, tVal, hVal * .5 - tVal
    IF (maskVal AND 4) <> 0 THEN DrawSegmentRect2D xVal + wVal - tVal, yVal + hVal * .5, tVal, hVal * .5 - tVal
    IF (maskVal AND 8) <> 0 THEN DrawSegmentRect2D xVal + tVal, yVal + hVal - tVal, wVal - tVal * 2, tVal
    IF (maskVal AND 16) <> 0 THEN DrawSegmentRect2D xVal, yVal + hVal * .5, tVal, hVal * .5 - tVal
    IF (maskVal AND 32) <> 0 THEN DrawSegmentRect2D xVal, yVal + tVal, tVal, hVal * .5 - tVal
    IF (maskVal AND 64) <> 0 THEN DrawSegmentRect2D xVal + tVal, yVal + hVal * .5 - tVal * .5, wVal - tVal * 2, tVal
END SUB



' Sub DrawNumber7: kresli cele kladne cislo sedmisegmentovymi cislicemi.

SUB DrawNumber7 (xVal AS SINGLE, yVal AS SINGLE, sizeVal AS SINGLE, numVal AS LONG, minDigits AS LONG)
    DIM textVal AS STRING
    DIM idxVal AS LONG
    DIM codeVal AS LONG
    DIM digitVal AS LONG
    DIM drawX AS SINGLE

    IF numVal < 0 THEN numVal = -numVal

    textVal = LTRIM$(STR$(numVal))
    DO WHILE LEN(textVal) < minDigits
        textVal = "0" + textVal
    LOOP

    drawX = xVal
    FOR idxVal = 1 TO LEN(textVal)
        codeVal = ASC(MID$(textVal, idxVal, 1))
        IF codeVal >= 48 AND codeVal <= 57 THEN
            digitVal = codeVal - 48
            DrawDigit7 drawX, yVal, sizeVal, digitVal
        END IF
        drawX = drawX + 18.0 * sizeVal
    NEXT
END SUB



' Sub DrawGlyph2D: jednoduche blokove pismeno nebo cislice pro HUD.

SUB DrawGlyph2D (xVal AS SINGLE, yVal AS SINGLE, sizeVal AS SINGLE, glyphVal AS STRING)
    DIM codeVal AS LONG
    DIM wVal AS SINGLE
    DIM hVal AS SINGLE
    DIM tVal AS SINGLE

    IF LEN(glyphVal) <= 0 THEN EXIT SUB
    codeVal = ASC(UCASE$(glyphVal))
    wVal = 12.0 * sizeVal
    hVal = 22.0 * sizeVal
    tVal = 2.4 * sizeVal

    IF codeVal >= 48 AND codeVal <= 57 THEN
        DrawDigit7 xVal, yVal, sizeVal * .92, codeVal - 48
        EXIT SUB
    END IF

    SELECT CASE codeVal
        CASE 65 ' A
            DrawSegmentRect2D xVal + tVal, yVal, wVal - tVal * 2, tVal
            DrawSegmentRect2D xVal, yVal + tVal, tVal, hVal - tVal
            DrawSegmentRect2D xVal + wVal - tVal, yVal + tVal, tVal, hVal - tVal
            DrawSegmentRect2D xVal + tVal, yVal + hVal * .48, wVal - tVal * 2, tVal
        CASE 69 ' E
            DrawSegmentRect2D xVal, yVal, tVal, hVal
            DrawSegmentRect2D xVal + tVal, yVal, wVal - tVal, tVal
            DrawSegmentRect2D xVal + tVal, yVal + hVal * .48, wVal - tVal * 1.4, tVal
            DrawSegmentRect2D xVal + tVal, yVal + hVal - tVal, wVal - tVal, tVal
        CASE 76 ' L
            DrawSegmentRect2D xVal, yVal, tVal, hVal
            DrawSegmentRect2D xVal, yVal + hVal - tVal, wVal, tVal
        CASE 78 ' N
            DrawSegmentRect2D xVal, yVal, tVal, hVal
            DrawSegmentRect2D xVal + wVal - tVal, yVal, tVal, hVal
            _GLLINEWIDTH 3
            _GLBEGIN _GL_LINES
            _GLVERTEX2F xVal + tVal, yVal + tVal
            _GLVERTEX2F xVal + wVal - tVal, yVal + hVal - tVal
            _GLEND
            _GLLINEWIDTH 1
        CASE 80 ' P
            DrawSegmentRect2D xVal, yVal, tVal, hVal
            DrawSegmentRect2D xVal + tVal, yVal, wVal - tVal * 2, tVal
            DrawSegmentRect2D xVal + wVal - tVal, yVal + tVal, tVal, hVal * .46
            DrawSegmentRect2D xVal + tVal, yVal + hVal * .48, wVal - tVal * 2, tVal
        CASE 82 ' R
            DrawSegmentRect2D xVal, yVal, tVal, hVal
            DrawSegmentRect2D xVal + tVal, yVal, wVal - tVal * 2, tVal
            DrawSegmentRect2D xVal + wVal - tVal, yVal + tVal, tVal, hVal * .42
            DrawSegmentRect2D xVal + tVal, yVal + hVal * .48, wVal - tVal * 2, tVal
            _GLLINEWIDTH 3
            _GLBEGIN _GL_LINES
            _GLVERTEX2F xVal + tVal, yVal + hVal * .52
            _GLVERTEX2F xVal + wVal - tVal, yVal + hVal - tVal
            _GLEND
            _GLLINEWIDTH 1
        CASE 83 ' S
            DrawSegmentRect2D xVal + tVal, yVal, wVal - tVal, tVal
            DrawSegmentRect2D xVal, yVal + tVal, tVal, hVal * .43
            DrawSegmentRect2D xVal + tVal, yVal + hVal * .48, wVal - tVal * 1.4, tVal
            DrawSegmentRect2D xVal + wVal - tVal, yVal + hVal * .50, tVal, hVal * .43
            DrawSegmentRect2D xVal, yVal + hVal - tVal, wVal - tVal, tVal
    END SELECT
END SUB



' Sub DrawText2D: kresli kratky blokovy text.

SUB DrawText2D (xVal AS SINGLE, yVal AS SINGLE, sizeVal AS SINGLE, textVal AS STRING)
    DIM idxVal AS LONG
    DIM chVal AS STRING
    DIM drawX AS SINGLE

    drawX = xVal
    FOR idxVal = 1 TO LEN(textVal)
        chVal = MID$(textVal, idxVal, 1)
        IF chVal <> " " THEN DrawGlyph2D drawX, yVal, sizeVal, chVal
        drawX = drawX + 15.0 * sizeVal
    NEXT
END SUB



' Sub DrawGear2D: kresli aktualni stupen R/N/1..8.

SUB DrawGear2D (xVal AS SINGLE, yVal AS SINGLE, sizeVal AS SINGLE)
    SELECT CASE gCurrentGear
        CASE GEAR_REVERSE
            DrawGlyph2D xVal, yVal, sizeVal, "R"
        CASE GEAR_NEUTRAL
            DrawGlyph2D xVal, yVal, sizeVal, "N"
        CASE ELSE
            DrawNumber7 xVal, yVal, sizeVal, gCurrentGear, 1
    END SELECT
END SUB



' Sub DrawNeedle2D: kresli rucicku analogoveho ukazatele.

SUB DrawNeedle2D (cxVal AS SINGLE, cyVal AS SINGLE, angVal AS SINGLE, lenVal AS SINGLE)
    _GLLINEWIDTH 4
    _GLCOLOR4F 1.0, 1.0, 1.0, .96
    _GLBEGIN _GL_LINES
    _GLVERTEX2F cxVal, cyVal
    _GLVERTEX2F cxVal + COS(angVal) * lenVal, cyVal + SIN(angVal) * lenVal
    _GLEND
    _GLLINEWIDTH 1
END SUB




' Sub DrawStuckPrompt: pri zaseknuti zobrazi cervenou vyzvu Press R.

SUB DrawStuckPrompt
    DIM panelW AS SINGLE
    DIM panelH AS SINGLE
    DIM panelX AS SINGLE
    DIM panelY AS SINGLE
    DIM pulseVal AS SINGLE
    DIM jumpVal AS SINGLE
    DIM rSize AS SINGLE
    DIM rX AS SINGLE
    DIM rY AS SINGLE

    IF gStuckPrompt = 0 THEN EXIT SUB

    panelW = 330.0
    panelH = 104.0
    panelX = (SCR_W - panelW) * .5
    panelY = (SCR_H - panelH) * .5

    pulseVal = (SIN(gTotalTime * 8.5) + 1.0) * .5
    jumpVal = -ABS(SIN(gTotalTime * 8.5)) * 13.0
    rSize = 1.55 + pulseVal * .62
    rX = panelX + 231.0 - pulseVal * 5.0
    rY = panelY + 33.0 + jumpVal

    _GLVIEWPORT 0, 0, SCR_W, SCR_H
    _GLMATRIXMODE _GL_PROJECTION
    _GLLOADIDENTITY
    _GLORTHO 0, SCR_W, SCR_H, 0, -1, 1
    _GLMATRIXMODE _GL_MODELVIEW
    _GLLOADIDENTITY

    _GLDISABLE _GL_SCISSOR_TEST
    _GLDISABLE _GL_DEPTH_TEST
    _GLDISABLE _GL_CULL_FACE
    _GLDISABLE _GL_TEXTURE_2D
    _GLENABLE _GL_BLEND
    _GLBLENDFUNC _GL_SRC_ALPHA, _GL_ONE_MINUS_SRC_ALPHA

    DrawQuad2D panelX, panelY, panelX + panelW, panelY + panelH, .05, .01, .01, .82
    DrawQuad2D panelX, panelY, panelX + panelW, panelY + 5.0, .95, .02, .01, .95
    DrawQuad2D panelX, panelY + panelH - 5.0, panelX + panelW, panelY + panelH, .95, .02, .01, .95
    DrawQuad2D panelX, panelY, panelX + 5.0, panelY + panelH, .95, .02, .01, .95
    DrawQuad2D panelX + panelW - 5.0, panelY, panelX + panelW, panelY + panelH, .95, .02, .01, .95

    _GLCOLOR4F 1.0, .03, .02, 1.0
    DrawText2D panelX + 46.0, panelY + 40.0, 1.38, "PRESS"

    _GLCOLOR4F 1.0, .08 + pulseVal * .20, .04, 1.0
    DrawGlyph2D rX, rY, rSize, "R"
END SUB



' Sub DrawMiniMap: kresli minimapu vcetne objektu okolo trate.

SUB DrawMiniMap
    DIM pointIndex AS LONG
    DIM nextIndex AS LONG
    DIM minX AS SINGLE
    DIM maxX AS SINGLE
    DIM minZ AS SINGLE
    DIM maxZ AS SINGLE
    DIM worldW AS SINGLE
    DIM worldH AS SINGLE
    DIM mapFit AS SINGLE
    DIM mapScaleVal AS SINGLE
    DIM centerX AS SINGLE
    DIM centerZ AS SINGLE
    DIM boxX AS SINGLE
    DIM boxY AS SINGLE
    DIM boxW AS SINGLE
    DIM boxH AS SINGLE
    DIM sx0 AS SINGLE
    DIM sy0 AS SINGLE
    DIM sx1 AS SINGLE
    DIM sy1 AS SINGLE
    DIM carMapX AS SINGLE
    DIM carMapY AS SINGLE
    DIM padVal AS SINGLE
    DIM lotIndex AS LONG
    DIM standIndex AS LONG
    DIM sceneIndex AS LONG
    DIM lifeIndex AS LONG
    DIM lakeIndex AS LONG
    DIM cityIndex AS LONG
    DIM boatIndex AS LONG
    DIM railDot AS LONG
    DIM mapDotIndex AS LONG
    DIM boundRad AS SINGLE
    DIM railPos AS SINGLE
    DIM mapPX AS SINGLE
    DIM mapPY AS SINGLE
    DIM rectHX AS SINGLE
    DIM rectHZ AS SINGLE
    DIM mapCX AS SINGLE
    DIM mapCY AS SINGLE
    DIM hMinVal AS SINGLE
    DIM hMaxVal AS SINGLE
    DIM hNormVal AS SINGLE
    DIM hMapIndex AS LONG
    DIM hRVal AS SINGLE
    DIM hGVal AS SINGLE
    DIM hBVal AS SINGLE

    boxX = MINIMAP_X
    boxY = MINIMAP_Y
    boxW = MINIMAP_SIZE
    boxH = MINIMAP_SIZE
    padVal = MINIMAP_PAD

    minX = trackPath(0).x
    maxX = trackPath(0).x
    minZ = trackPath(0).z
    maxZ = trackPath(0).z

    hMinVal = trackPath(0).groundY
    hMaxVal = trackPath(0).groundY

    FOR pointIndex = 1 TO trackCount - 1
        IF trackPath(pointIndex).x < minX THEN minX = trackPath(pointIndex).x
        IF trackPath(pointIndex).x > maxX THEN maxX = trackPath(pointIndex).x
        IF trackPath(pointIndex).z < minZ THEN minZ = trackPath(pointIndex).z
        IF trackPath(pointIndex).z > maxZ THEN maxZ = trackPath(pointIndex).z
        IF trackPath(pointIndex).groundY < hMinVal THEN hMinVal = trackPath(pointIndex).groundY
        IF trackPath(pointIndex).groundY > hMaxVal THEN hMaxVal = trackPath(pointIndex).groundY
    NEXT


    FOR lakeIndex = 0 TO MAX_LAKES - 1
        IF lakeObj(lakeIndex).active THEN
            boundRad = lakeObj(lakeIndex).halfLen + lakeObj(lakeIndex).halfWid + 8.0
            IF lakeObj(lakeIndex).centerX - boundRad < minX THEN minX = lakeObj(lakeIndex).centerX - boundRad
            IF lakeObj(lakeIndex).centerX + boundRad > maxX THEN maxX = lakeObj(lakeIndex).centerX + boundRad
            IF lakeObj(lakeIndex).centerZ - boundRad < minZ THEN minZ = lakeObj(lakeIndex).centerZ - boundRad
            IF lakeObj(lakeIndex).centerZ + boundRad > maxZ THEN maxZ = lakeObj(lakeIndex).centerZ + boundRad
        END IF
    NEXT

    FOR lotIndex = 0 TO MAX_PARK_AREAS - 1
        IF parkArea(lotIndex).active THEN
            boundRad = parkArea(lotIndex).halfLen + parkArea(lotIndex).halfWid + 8.0
            IF parkArea(lotIndex).centerX - boundRad < minX THEN minX = parkArea(lotIndex).centerX - boundRad
            IF parkArea(lotIndex).centerX + boundRad > maxX THEN maxX = parkArea(lotIndex).centerX + boundRad
            IF parkArea(lotIndex).centerZ - boundRad < minZ THEN minZ = parkArea(lotIndex).centerZ - boundRad
            IF parkArea(lotIndex).centerZ + boundRad > maxZ THEN maxZ = parkArea(lotIndex).centerZ + boundRad
        END IF
    NEXT

    FOR cityIndex = 0 TO MAX_CITY_TOWERS - 1
        IF cityTower(cityIndex).active THEN
            boundRad = 12.0
            IF cityTower(cityIndex).x - boundRad < minX THEN minX = cityTower(cityIndex).x - boundRad
            IF cityTower(cityIndex).x + boundRad > maxX THEN maxX = cityTower(cityIndex).x + boundRad
            IF cityTower(cityIndex).z - boundRad < minZ THEN minZ = cityTower(cityIndex).z - boundRad
            IF cityTower(cityIndex).z + boundRad > maxZ THEN maxZ = cityTower(cityIndex).z + boundRad
        END IF
    NEXT

    IF railOn THEN
        IF railX - ABS(railDX * railLen * .5) - 20.0 < minX THEN minX = railX - ABS(railDX * railLen * .5) - 20.0
        IF railX + ABS(railDX * railLen * .5) + 20.0 > maxX THEN maxX = railX + ABS(railDX * railLen * .5) + 20.0
        IF railZ - ABS(railDZ * railLen * .5) - 20.0 < minZ THEN minZ = railZ - ABS(railDZ * railLen * .5) - 20.0
        IF railZ + ABS(railDZ * railLen * .5) + 20.0 > maxZ THEN maxZ = railZ + ABS(railDZ * railLen * .5) + 20.0
    END IF

    minX = minX - 36
    maxX = maxX + 36
    minZ = minZ - 36
    maxZ = maxZ + 36

    worldW = maxX - minX
    worldH = maxZ - minZ
    mapFit = boxW - padVal * 2
    mapScaleVal = mapFit / worldW
    IF worldH * mapScaleVal > mapFit THEN mapScaleVal = mapFit / worldH

    centerX = (minX + maxX) * .5
    centerZ = (minZ + maxZ) * .5

    _GLMATRIXMODE _GL_PROJECTION
    _GLLOADIDENTITY
    _GLORTHO 0, SCR_W, SCR_H, 0, -1, 1

    _GLMATRIXMODE _GL_MODELVIEW
    _GLLOADIDENTITY

    _GLDISABLE _GL_DEPTH_TEST
    _GLDISABLE _GL_TEXTURE_2D
    _GLENABLE _GL_BLEND
    _GLBLENDFUNC _GL_SRC_ALPHA, _GL_ONE_MINUS_SRC_ALPHA

    _GLCOLOR4F .02, .04, .07, .72
    _GLBEGIN _GL_QUADS
    _GLVERTEX2F boxX, boxY
    _GLVERTEX2F boxX + boxW, boxY
    _GLVERTEX2F boxX + boxW, boxY + boxH
    _GLVERTEX2F boxX, boxY + boxH
    _GLEND

    ' Height map projection: green lowland, brown hills, pale high ground.
    IF hMaxVal - hMinVal < .1 THEN hMaxVal = hMinVal + .1
    FOR hMapIndex = 0 TO trackCount - 1 STEP MINIMAP_HEIGHT_DOT_STEP
        hNormVal = (trackPath(hMapIndex).groundY - hMinVal) / (hMaxVal - hMinVal)
        IF hNormVal < 0 THEN hNormVal = 0
        IF hNormVal > 1 THEN hNormVal = 1
        hRVal = .12 + hNormVal * .72
        hGVal = .34 + (1.0 - ABS(hNormVal - .34) * 1.35) * .28
        hBVal = .10 + hNormVal * .18
        IF hNormVal > .78 THEN
            hRVal = .78 + (hNormVal - .78) * .70
            hGVal = .76 + (hNormVal - .78) * .60
            hBVal = .70 + (hNormVal - .78) * .82
        END IF
        IF hRVal > 1 THEN hRVal = 1
        IF hGVal > 1 THEN hGVal = 1
        IF hBVal > 1 THEN hBVal = 1
        mapPX = boxX + boxW * .5 + (trackPath(hMapIndex).x - centerX) * mapScaleVal
        mapPY = boxY + boxH * .5 - (trackPath(hMapIndex).z - centerZ) * mapScaleVal
        _GLCOLOR4F hRVal, hGVal, hBVal, .52
        DrawFilledCircle2D mapPX, mapPY, MINIMAP_HEIGHT_DOT_R
    NEXT

    ' Modra cara: proceduralni reka/potok pod mostem.
    IF gRiverBridgeOn THEN
        sx0 = boxX + boxW * .5 + ((gRiverCenterX - gRiverDirX * gRiverHalfLen) - centerX) * mapScaleVal
        sy0 = boxY + boxH * .5 - ((gRiverCenterZ - gRiverDirZ * gRiverHalfLen) - centerZ) * mapScaleVal
        sx1 = boxX + boxW * .5 + ((gRiverCenterX + gRiverDirX * gRiverHalfLen) - centerX) * mapScaleVal
        sy1 = boxY + boxH * .5 - ((gRiverCenterZ + gRiverDirZ * gRiverHalfLen) - centerZ) * mapScaleVal
        _GLLINEWIDTH 3
        _GLCOLOR4F .05, .42, 1.0, .88
        _GLBEGIN _GL_LINES
        _GLVERTEX2F sx0, sy0
        _GLVERTEX2F sx1, sy1
        _GLEND
        _GLLINEWIDTH 1
    END IF


    ' Semi-transparent object map: lakes, depot/paddock, grandstands, signs, parking.
    FOR lakeIndex = 0 TO MAX_LAKES - 1
        IF lakeObj(lakeIndex).active THEN
            mapCX = boxX + boxW * .5 + (lakeObj(lakeIndex).centerX - centerX) * mapScaleVal
            mapCY = boxY + boxH * .5 - (lakeObj(lakeIndex).centerZ - centerZ) * mapScaleVal
            rectHX = lakeObj(lakeIndex).halfLen * mapScaleVal
            rectHZ = lakeObj(lakeIndex).halfWid * mapScaleVal
            _GLCOLOR4F .10, .36, .88, .42
            _GLBEGIN _GL_QUADS
            _GLVERTEX2F mapCX - rectHX, mapCY - rectHZ
            _GLVERTEX2F mapCX + rectHX, mapCY - rectHZ
            _GLVERTEX2F mapCX + rectHX, mapCY + rectHZ
            _GLVERTEX2F mapCX - rectHX, mapCY + rectHZ
            _GLEND
        END IF
    NEXT

    FOR lotIndex = 0 TO MAX_PARK_AREAS - 1
        IF parkArea(lotIndex).active THEN
            mapCX = boxX + boxW * .5 + (parkArea(lotIndex).centerX - centerX) * mapScaleVal
            mapCY = boxY + boxH * .5 - (parkArea(lotIndex).centerZ - centerZ) * mapScaleVal
            rectHX = parkArea(lotIndex).halfLen * mapScaleVal
            rectHZ = parkArea(lotIndex).halfWid * mapScaleVal
            _GLCOLOR4F .92, .92, .92, .28
            _GLBEGIN _GL_QUADS
            _GLVERTEX2F mapCX - rectHX, mapCY - rectHZ
            _GLVERTEX2F mapCX + rectHX, mapCY - rectHZ
            _GLVERTEX2F mapCX + rectHX, mapCY + rectHZ
            _GLVERTEX2F mapCX - rectHX, mapCY + rectHZ
            _GLEND
        END IF
    NEXT

    FOR standIndex = 0 TO MAX_TRACK_STANDS - 1
        IF trackStand(standIndex).active THEN
            mapCX = boxX + boxW * .5 + (trackStand(standIndex).centerX - centerX) * mapScaleVal
            mapCY = boxY + boxH * .5 - (trackStand(standIndex).centerZ - centerZ) * mapScaleVal
            rectHX = trackStand(standIndex).halfLen * mapScaleVal
            rectHZ = (trackStand(standIndex).baseDepth * .5) * mapScaleVal
            _GLCOLOR4F 1.0, .08, .04, .42
            _GLBEGIN _GL_QUADS
            _GLVERTEX2F mapCX - rectHX, mapCY - rectHZ
            _GLVERTEX2F mapCX + rectHX, mapCY - rectHZ
            _GLVERTEX2F mapCX + rectHX, mapCY + rectHZ
            _GLVERTEX2F mapCX - rectHX, mapCY + rectHZ
            _GLEND
        END IF
    NEXT

    FOR sceneIndex = 0 TO MAX_SCENERY - 1
        IF sceneObj(sceneIndex).active THEN
            mapCX = boxX + boxW * .5 + ((trackPath(sceneObj(sceneIndex).pathIndex).x + trackPath(sceneObj(sceneIndex).pathIndex).nx * (trackPath(sceneObj(sceneIndex).pathIndex).halfWidth + sceneObj(sceneIndex).offsetVal) * sceneObj(sceneIndex).sideSign) - centerX) * mapScaleVal
            mapCY = boxY + boxH * .5 - ((trackPath(sceneObj(sceneIndex).pathIndex).z + trackPath(sceneObj(sceneIndex).pathIndex).nz * (trackPath(sceneObj(sceneIndex).pathIndex).halfWidth + sceneObj(sceneIndex).offsetVal) * sceneObj(sceneIndex).sideSign) - centerZ) * mapScaleVal
            rectHX = 2.0 * mapScaleVal
            rectHZ = 2.0 * mapScaleVal
            _GLCOLOR4F .96, .92, .18, .38
            _GLBEGIN _GL_QUADS
            _GLVERTEX2F mapCX - rectHX, mapCY - rectHZ
            _GLVERTEX2F mapCX + rectHX, mapCY - rectHZ
            _GLVERTEX2F mapCX + rectHX, mapCY + rectHZ
            _GLVERTEX2F mapCX - rectHX, mapCY + rectHZ
            _GLEND
        END IF
    NEXT

    FOR lifeIndex = 0 TO MAX_TRACK_LIFE - 1
        IF trackLife(lifeIndex).active THEN
            IF trackLife(lifeIndex).kindVal = TRACK_LIFE_PADDOCK THEN
                mapCX = boxX + boxW * .5 + (trackLife(lifeIndex).x - centerX) * mapScaleVal
                mapCY = boxY + boxH * .5 - (trackLife(lifeIndex).z - centerZ) * mapScaleVal
                rectHX = (trackLife(lifeIndex).lenVal * .5) * mapScaleVal
                rectHZ = (trackLife(lifeIndex).widVal * .5) * mapScaleVal
                _GLCOLOR4F .22, .90, .92, .42
                _GLBEGIN _GL_QUADS
                _GLVERTEX2F mapCX - rectHX, mapCY - rectHZ
                _GLVERTEX2F mapCX + rectHX, mapCY - rectHZ
                _GLVERTEX2F mapCX + rectHX, mapCY + rectHZ
                _GLVERTEX2F mapCX - rectHX, mapCY + rectHZ
                _GLEND
            END IF
        END IF
    NEXT

    _GLLINEWIDTH 3
    _GLCOLOR4F .02, .02, .02, .88
    _GLBEGIN _GL_LINE_STRIP
    FOR pointIndex = 0 TO trackCount - 1
        sx0 = boxX + boxW * .5 + (trackPath(pointIndex).x - centerX) * mapScaleVal
        sy0 = boxY + boxH * .5 - (trackPath(pointIndex).z - centerZ) * mapScaleVal
        _GLVERTEX2F sx0, sy0
    NEXT
    sx0 = boxX + boxW * .5 + (trackPath(0).x - centerX) * mapScaleVal
    sy0 = boxY + boxH * .5 - (trackPath(0).z - centerZ) * mapScaleVal
    _GLVERTEX2F sx0, sy0
    _GLEND
    _GLLINEWIDTH 1

    ' A thin lighter line inside helps show the whole circuit shape.
    _GLLINEWIDTH 1
    _GLCOLOR4F .23, .25, .27, .95
    _GLBEGIN _GL_LINE_STRIP
    FOR pointIndex = 0 TO trackCount - 1
        nextIndex = pointIndex
        sx1 = boxX + boxW * .5 + (trackPath(nextIndex).x - centerX) * mapScaleVal
        sy1 = boxY + boxH * .5 - (trackPath(nextIndex).z - centerZ) * mapScaleVal
        _GLVERTEX2F sx1, sy1
    NEXT
    sx1 = boxX + boxW * .5 + (trackPath(0).x - centerX) * mapScaleVal
    sy1 = boxY + boxH * .5 - (trackPath(0).z - centerZ) * mapScaleVal
    _GLVERTEX2F sx1, sy1
    _GLEND

    ' Bridge/underpass overlay: yellow = overpass, blue = underpass.
    _GLLINEWIDTH 2
    FOR pointIndex = 0 TO trackCount - 1
        nextIndex = pointIndex + 1
        IF nextIndex >= trackCount THEN nextIndex = 0

        IF trackPath(pointIndex).bridgeMode = ROAD_BRIDGE OR trackPath(pointIndex).bridgeMode = ROAD_UNDERPASS THEN
            IF trackPath(pointIndex).bridgeMode = ROAD_BRIDGE THEN
                _GLCOLOR4F 1.0, .82, .10, 1.0
            ELSE
                _GLCOLOR4F .15, .45, 1.0, 1.0
            END IF

            sx0 = boxX + boxW * .5 + (trackPath(pointIndex).x - centerX) * mapScaleVal
            sy0 = boxY + boxH * .5 - (trackPath(pointIndex).z - centerZ) * mapScaleVal
            sx1 = boxX + boxW * .5 + (trackPath(nextIndex).x - centerX) * mapScaleVal
            sy1 = boxY + boxH * .5 - (trackPath(nextIndex).z - centerZ) * mapScaleVal

            _GLBEGIN _GL_LINES
            _GLVERTEX2F sx0, sy0
            _GLVERTEX2F sx1, sy1
            _GLEND
        END IF
    NEXT
    _GLLINEWIDTH 1

    ' Sede body: silnice/parkoviste.  Hlavni okruh zustava cernou carou,
    ' body jen rychle ukazuji, kudy vede sjizdna infrastruktura.
    _GLCOLOR4F .72, .72, .72, .90
    FOR mapDotIndex = 0 TO trackCount - 1 STEP 18
        mapPX = boxX + boxW * .5 + (trackPath(mapDotIndex).x - centerX) * mapScaleVal
        mapPY = boxY + boxH * .5 - (trackPath(mapDotIndex).z - centerZ) * mapScaleVal
        DrawFilledCircle2D mapPX, mapPY, 1.5
    NEXT

    FOR lotIndex = 0 TO MAX_PARK_AREAS - 1
        IF parkArea(lotIndex).active THEN
            mapPX = boxX + boxW * .5 + (parkArea(lotIndex).centerX - centerX) * mapScaleVal
            mapPY = boxY + boxH * .5 - (parkArea(lotIndex).centerZ - centerZ) * mapScaleVal
            DrawFilledCircle2D mapPX, mapPY, 2.6
        END IF
    NEXT

    ' Cerne body: budovy mesta a paddock/depot objekty.
    _GLCOLOR4F .00, .00, .00, .95
    FOR cityIndex = 0 TO MAX_CITY_TOWERS - 1
        IF cityTower(cityIndex).active THEN
            mapPX = boxX + boxW * .5 + (cityTower(cityIndex).x - centerX) * mapScaleVal
            mapPY = boxY + boxH * .5 - (cityTower(cityIndex).z - centerZ) * mapScaleVal
            DrawFilledCircle2D mapPX, mapPY, 2.3
        END IF
    NEXT

    FOR lifeIndex = 0 TO MAX_TRACK_LIFE - 1
        IF trackLife(lifeIndex).active THEN
            IF trackLife(lifeIndex).kindVal = TRACK_LIFE_PADDOCK THEN
                mapPX = boxX + boxW * .5 + (trackLife(lifeIndex).x - centerX) * mapScaleVal
                mapPY = boxY + boxH * .5 - (trackLife(lifeIndex).z - centerZ) * mapScaleVal
                DrawFilledCircle2D mapPX, mapPY, 2.8
            END IF
        END IF
    NEXT

    ' Cervene body: tribuny.
    _GLCOLOR4F 1.0, .02, .02, .95
    FOR standIndex = 0 TO MAX_TRACK_STANDS - 1
        IF trackStand(standIndex).active THEN
            mapPX = boxX + boxW * .5 + (trackStand(standIndex).centerX - centerX) * mapScaleVal
            mapPY = boxY + boxH * .5 - (trackStand(standIndex).centerZ - centerZ) * mapScaleVal
            DrawFilledCircle2D mapPX, mapPY, 2.7
        END IF
    NEXT

    ' Hnede body: zeleznice/vlakovy most.
    IF railOn THEN
        _GLCOLOR4F .48, .24, .08, .95
        FOR railDot = -5 TO 5
            railPos = railDot * railLen / 10.0
            mapPX = boxX + boxW * .5 + ((railX + railDX * railPos) - centerX) * mapScaleVal
            mapPY = boxY + boxH * .5 - ((railZ + railDZ * railPos) - centerZ) * mapScaleVal
            DrawFilledCircle2D mapPX, mapPY, 2.0
        NEXT
    END IF

    ' Purpurove body: lode.
    _GLCOLOR4F .82, .12, 1.0, .95
    FOR boatIndex = 0 TO MAX_LAKE_BOATS - 1
        IF lakeBoat(boatIndex).active THEN
            mapPX = boxX + boxW * .5 + (lakeBoat(boatIndex).x - centerX) * mapScaleVal
            mapPY = boxY + boxH * .5 - (lakeBoat(boatIndex).z - centerZ) * mapScaleVal
            DrawFilledCircle2D mapPX, mapPY, 2.7
        END IF
    NEXT

    carMapX = boxX + boxW * .5 + (gCarWorldX - centerX) * mapScaleVal
    carMapY = boxY + boxH * .5 - (gCarWorldZ - centerZ) * mapScaleVal

    IF carMapX < boxX + padVal THEN carMapX = boxX + padVal
    IF carMapX > boxX + boxW - padVal THEN carMapX = boxX + boxW - padVal
    IF carMapY < boxY + padVal THEN carMapY = boxY + padVal
    IF carMapY > boxY + boxH - padVal THEN carMapY = boxY + boxH - padVal

    _GLCOLOR4F 1, .03, .02, 1
    DrawFilledCircle2D carMapX, carMapY, MINIMAP_CAR_R

    _GLCOLOR4F 1, 1, 1, .35
    _GLBEGIN _GL_LINE_LOOP
    _GLVERTEX2F boxX, boxY
    _GLVERTEX2F boxX + boxW, boxY
    _GLVERTEX2F boxX + boxW, boxY + boxH
    _GLVERTEX2F boxX, boxY + boxH
    _GLEND

    _GLDISABLE _GL_BLEND
    _GLENABLE _GL_DEPTH_TEST
END SUB



' Sub DrawFilledCircle2D: pomocna rutina pro vyplneny 2D kruh.

SUB DrawFilledCircle2D (cxVal AS SINGLE, cyVal AS SINGLE, radiusVal AS SINGLE)
    DIM circIndex AS LONG
    DIM angVal AS SINGLE

    _GLBEGIN _GL_TRIANGLE_FAN
    _GLVERTEX2F cxVal, cyVal

    FOR circIndex = 0 TO 24
        angVal = circIndex * 6.2831853 / 24.0
        _GLVERTEX2F cxVal + COS(angVal) * radiusVal, cyVal + SIN(angVal) * radiusVal
    NEXT

    _GLEND
END SUB

