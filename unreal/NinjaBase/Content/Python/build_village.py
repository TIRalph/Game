"""
Monta (ou remonta) o blockout da Vila Oculta de Kazehara, um mapa original.

Como rodar no Unreal Editor: Tools > Execute Python Script... e escolha este arquivo.
Pode rodar de novo quando quiser: apaga só o que está na pasta "Kazehara" do mapa e monta tudo outra vez.

Unidades: centímetros (1 m = 100). Ponto (0, 0, 0) = centro da praça.
A vila fica num vale: rio de oeste para leste, cachoeira no penhasco oeste,
Torre do Conselho ao norte, portão principal a leste, campo de treino ao sul.
Casas encostadas umas nas outras e com alturas diferentes, para correr pelos telhados.
"""

import math
import random

import unreal

LEVEL_PATH = "/Game/Maps/Vila_Kazehara"
MAT_DIR = "/Game/Kazehara/Materials"
ROOT_FOLDER = "Kazehara"
SEED = 7

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary

CUBE = eal.load_asset("/Engine/BasicShapes/Cube")
CYLINDER = eal.load_asset("/Engine/BasicShapes/Cylinder")
SPHERE = eal.load_asset("/Engine/BasicShapes/Sphere")
CONE = eal.load_asset("/Engine/BasicShapes/Cone")


# ---------------------------------------------------------------- materiais

def make_material(name, rgb, roughness=0.85, emissive=0.0):
    path = f"{MAT_DIR}/{name}"
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    mat = asset_tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    color = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -500, 0)
    color.set_editor_property("constant", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -500, 200)
    rough.set_editor_property("r", roughness)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if emissive > 0:
        glow = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -500, 400)
        glow.set_editor_property("constant", unreal.LinearColor(rgb[0] * emissive, rgb[1] * emissive, rgb[2] * emissive, 1.0))
        mel.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat


M = {}


def build_materials():
    M["grass"] = make_material("M_Grama", (0.16, 0.30, 0.09))
    M["dirt"] = make_material("M_Terra", (0.36, 0.26, 0.16))
    M["stone"] = make_material("M_Pedra", (0.42, 0.42, 0.40))
    M["cliff"] = make_material("M_Penhasco", (0.33, 0.28, 0.24))
    M["wood"] = make_material("M_Madeira", (0.40, 0.24, 0.12))
    M["dark_wood"] = make_material("M_MadeiraEscura", (0.16, 0.09, 0.05))
    M["plaster"] = make_material("M_Reboco", (0.80, 0.74, 0.62))
    M["roof_teal"] = make_material("M_TelhadoVerdeAgua", (0.07, 0.30, 0.30), 0.6)
    M["roof_slate"] = make_material("M_TelhadoArdosia", (0.14, 0.15, 0.20), 0.6)
    M["roof_ochre"] = make_material("M_TelhadoOcre", (0.55, 0.32, 0.08), 0.6)
    M["vermilion"] = make_material("M_Vermelhao", (0.70, 0.12, 0.05), 0.5)
    M["water"] = make_material("M_Agua", (0.05, 0.22, 0.32), 0.05)
    M["foam"] = make_material("M_Espuma", (0.80, 0.90, 0.95), 0.3)
    M["leaf"] = make_material("M_Folhas", (0.10, 0.25, 0.07))
    M["leaf_autumn"] = make_material("M_FolhasOutono", (0.60, 0.22, 0.05))
    M["lantern"] = make_material("M_Lanterna", (1.0, 0.55, 0.2), 0.5, emissive=8.0)


# ---------------------------------------------------------------- primitivas

def _place(mesh, label, folder, loc, scale, rot, mat):
    actor = eas.spawn_actor_from_object(mesh, unreal.Vector(*loc), unreal.Rotator(*rot))
    actor.set_actor_scale3d(unreal.Vector(*scale))
    actor.set_actor_label(label)
    actor.set_folder_path(f"{ROOT_FOLDER}/{folder}")
    if mat is not None:
        actor.static_mesh_component.set_material(0, mat)
    return actor


def box(label, folder, x, y, z, sx, sy, sz, mat, yaw=0.0, roll=0.0, pitch=0.0):
    """Caixa com a BASE em (x, y, z) e tamanho (sx, sy, sz) em cm."""
    return _place(CUBE, label, folder, (x, y, z + sz / 2), (sx / 100, sy / 100, sz / 100), (roll, pitch, yaw), mat)


def cylinder(label, folder, x, y, z, diameter, height, mat):
    return _place(CYLINDER, label, folder, (x, y, z + height / 2), (diameter / 100, diameter / 100, height / 100), (0, 0, 0), mat)


def sphere(label, folder, x, y, z, diameter, mat):
    return _place(SPHERE, label, folder, (x, y, z), (diameter / 100,) * 3, (0, 0, 0), mat)


def cone(label, folder, x, y, z, diameter, height, mat):
    return _place(CONE, label, folder, (x, y, z + height / 2), (diameter / 100, diameter / 100, height / 100), (0, 0, 0), mat)


def local(cx, cy, yaw, lx, ly):
    r = math.radians(yaw)
    return cx + lx * math.cos(r) - ly * math.sin(r), cy + lx * math.sin(r) + ly * math.cos(r)


# ---------------------------------------------------------------- peças da vila

def house(name, cx, cy, ground, w, d, floors, yaw, roof_mat):
    folder = "Casas"
    floor_h = 320
    h = floors * floor_h
    box(f"{name}_Base", folder, cx, cy, ground, w, d, h, M["plaster"], yaw)
    # vigas escuras nos cantos
    for sx in (-1, 1):
        for sy in (-1, 1):
            px, py = local(cx, cy, yaw, sx * (w / 2 - 10), sy * (d / 2 - 10))
            box(f"{name}_Pilar", folder, px, py, ground, 24, 24, h, M["dark_wood"], yaw)
    # faixa entre andares
    for f in range(1, floors):
        box(f"{name}_Faixa{f}", folder, cx, cy, ground + f * floor_h - 15, w + 20, d + 20, 30, M["dark_wood"], yaw)
    # porta
    px, py = local(cx, cy, yaw, w / 2 + 2, 0)
    box(f"{name}_Porta", folder, px, py, ground, 10, 110, 220, M["dark_wood"], yaw)
    # telhado em dois níveis (chato o bastante para andar em cima)
    top = ground + h
    box(f"{name}_Telhado1", folder, cx, cy, top, w + 120, d + 120, 35, roof_mat, yaw)
    box(f"{name}_Telhado2", folder, cx, cy, top + 35, w * 0.6, d * 0.6, 90, roof_mat, yaw)
    return top + 35


def lantern(name, x, y, z):
    box(f"{name}_Haste", "Lanternas", x, y, z, 12, 12, 240, M["dark_wood"])
    box(f"{name}_Luz", "Lanternas", x, y, z + 240, 45, 45, 60, M["lantern"])
    light = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(x, y, z + 270), unreal.Rotator(0, 0, 0))
    light.set_actor_label(f"{name}_PointLight")
    light.set_folder_path(f"{ROOT_FOLDER}/Lanternas")
    comp = light.get_component_by_class(unreal.PointLightComponent)
    comp.set_editor_property("intensity", 4000.0)
    comp.set_editor_property("attenuation_radius", 900.0)
    comp.set_editor_property("light_color", unreal.Color(255, 170, 90, 255))
    comp.set_editor_property("cast_shadows", False)


def tree(name, x, y, z, rng, autumn=False):
    h = rng.uniform(500, 900)
    cylinder(f"{name}_Tronco", "Arvores", x, y, z, 60, h, M["dark_wood"])
    leaf = M["leaf_autumn"] if autumn else M["leaf"]
    for i in range(3):
        sphere(f"{name}_Copa{i}", "Arvores", x + rng.uniform(-90, 90), y + rng.uniform(-90, 90), z + h - 50 + i * 110, rng.uniform(320, 460), leaf)


def bridge(name, x, width, river_half):
    length = river_half * 2 + 400
    box(f"{name}_Deque", "Pontes", x, 0, -10, width, length, 40, M["wood"])
    for side in (-1, 1):
        box(f"{name}_Corrimao", "Pontes", x + side * (width / 2 - 10), 0, 30, 14, length, 14, M["vermilion"])
        for k in range(-3, 4):
            box(f"{name}_Poste", "Pontes", x + side * (width / 2 - 10), k * length / 7, 30, 18, 18, 90, M["vermilion"])
    box(f"{name}_PilarN", "Pontes", x, river_half - 20, -250, width * 0.6, 60, 240, M["stone"])
    box(f"{name}_PilarS", "Pontes", x, -river_half + 20, -250, width * 0.6, 60, 240, M["stone"])


def gate(x, y):
    folder = "Portao"
    for side in (-1, 1):
        cylinder("Portao_Coluna", folder, x, y + side * 700, 0, 140, 1400, M["vermilion"])
        box("Portao_BaseColuna", folder, x, y + side * 700, 0, 220, 220, 120, M["stone"])
    box("Portao_VigaSuperior", folder, x, y, 1400, 260, 2000, 120, M["dark_wood"])
    box("Portao_VigaInferior", folder, x, y, 1150, 160, 1600, 70, M["vermilion"])
    box("Portao_Placa", folder, x - 90, y, 1220, 20, 400, 160, M["dark_wood"])
    # muralha que sai do portão até os penhascos
    for side in (-1, 1):
        start, end = 850, 8400
        length = end - start
        box("Muralha", folder, x, y + side * (start + length / 2), 0, 260, length, 900, M["stone"])
        box("Muralha_Topo", folder, x, y + side * (start + length / 2), 900, 320, length, 60, M["roof_slate"])


def council_tower(cx, cy):
    folder = "TorreDoConselho"
    box("Torre_Plataforma", folder, cx, cy, 0, 2600, 2600, 250, M["stone"])
    # escadaria de frente para a praça (lado sul)
    for i in range(5):
        box(f"Torre_Degrau{i}", folder, cx, cy - 1300 - 250 + i * 50, 0, 1000, 300 - i * 50, 50 * (i + 1), M["stone"])
    levels = [(1800, 500), (1400, 450), (1000, 420), (650, 380)]
    z = 250
    for i, (size, h) in enumerate(levels):
        box(f"Torre_Andar{i}", folder, cx, cy, z, size, size, h, M["plaster"] if i % 2 == 0 else M["wood"])
        z += h
        box(f"Torre_Beiral{i}", folder, cx, cy, z, size + 500, size + 500, 50, M["roof_teal"])
        box(f"Torre_BeiralCima{i}", folder, cx, cy, z + 50, size + 200, size + 200, 60, M["roof_teal"])
        z += 110
    cone("Torre_Pinaculo", folder, cx, cy, z, 300, 600, M["vermilion"])


def waterfall(x, y, width, top, bottom):
    box("Cachoeira", "Rio", x, y, bottom, 200, width, top - bottom, M["foam"])
    box("Cachoeira_Poco", "Rio", x + 700, y, bottom - 10, 1400, width + 1200, 30, M["foam"])


def training_ground(cx, cy, rng):
    folder = "CampoDeTreino"
    box("Treino_Chao", folder, cx, cy, -5, 3200, 2400, 10, M["dirt"])
    box("Treino_Plataforma", folder, cx, cy, 0, 1000, 1000, 80, M["wood"])
    for i in range(10):
        a = i / 10 * math.tau
        px, py = cx + math.cos(a) * 1300, cy + math.sin(a) * 950
        cylinder(f"Treino_Alvo{i}", folder, px, py, 0, 50, 170, M["wood"])
        box(f"Treino_AlvoPlaca{i}", folder, px, py, 120, 70, 70, 50, M["vermilion"])
    # postes altos para pular de um para o outro
    for i in range(7):
        h = 200 + i * 120
        cylinder(f"Treino_Poste{i}", folder, cx - 1500 + i * 350, cy - 1500, 0, 90, h, M["dark_wood"])


# ---------------------------------------------------------------- mapa

def clear_previous():
    for actor in eas.get_all_level_actors():
        if str(actor.get_folder_path()).startswith(ROOT_FOLDER):
            eas.destroy_actor(actor)


def open_or_create_level():
    if eal.does_asset_exist(LEVEL_PATH):
        les.load_level(LEVEL_PATH)
        clear_previous()
    else:
        les.new_level(LEVEL_PATH)


def environment():
    folder = f"{ROOT_FOLDER}/Ambiente"
    sun = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 3000), unreal.Rotator(0, -38, 35))
    sun.set_actor_label("Sol")
    sun.set_folder_path(folder)
    sun_comp = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sun_comp.set_mobility(unreal.ComponentMobility.MOVABLE)
    try:
        sun_comp.set_editor_property("atmosphere_sun_light", True)
    except Exception:
        pass
    sun_comp.set_editor_property("intensity", 8.0)

    sky = eas.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 2000), unreal.Rotator(0, 0, 0))
    sky.set_actor_label("LuzDoCeu")
    sky.set_folder_path(folder)
    sky_comp = sky.get_component_by_class(unreal.SkyLightComponent)
    sky_comp.set_mobility(unreal.ComponentMobility.MOVABLE)
    try:
        sky_comp.set_editor_property("real_time_capture", True)
    except Exception:
        pass

    for cls, label in ((unreal.SkyAtmosphere, "Atmosfera"), (unreal.ExponentialHeightFog, "Neblina"), (unreal.VolumetricCloud, "Nuvens")):
        try:
            a = eas.spawn_actor_from_class(cls, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
            a.set_actor_label(label)
            a.set_folder_path(folder)
        except Exception as exc:
            unreal.log_warning(f"Nao consegui criar {label}: {exc}")

    start = eas.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, -1800, 150), unreal.Rotator(0, 0, 90))
    start.set_actor_label("InicioDoJogador")
    start.set_folder_path(folder)


def terrain(river_half):
    folder = "Terreno"
    size = 19000
    bank = (size / 2) - river_half
    # margem norte e sul (topo em z = 0), rio no meio mais fundo
    box("Margem_Norte", folder, 0, river_half + bank / 2, -400, size, bank, 400, M["grass"])
    box("Margem_Sul", folder, 0, -(river_half + bank / 2), -400, size, bank, 400, M["grass"])
    box("Leito_Rio", folder, 0, 0, -700, size, river_half * 2, 400, M["dirt"])
    box("Agua_Rio", folder, 0, 0, -330, size, river_half * 2, 20, M["water"])
    # muros de pedra nas margens
    for side in (-1, 1):
        box("Cais", folder, 0, side * (river_half + 40), -300, size, 80, 330, M["stone"])
    # praça central e ruas de terra
    box("Praca", folder, 0, -2200, 0, 3200, 2200, 8, M["stone"])
    box("Rua_Principal", folder, 4500, -2200, 0, 9000, 700, 6, M["dirt"])
    box("Rua_Norte", folder, 0, 3000, 0, 700, 4600, 6, M["dirt"])


def cliffs(rng):
    folder = "Penhascos"
    half = 9500
    # norte e sul: paredões com alturas variadas (bom para treinar a corrida na parede)
    for side in (-1, 1):
        x = -half
        while x < half:
            w = rng.uniform(900, 1700)
            h = rng.uniform(2200, 4200)
            depth = rng.uniform(1200, 2000)
            box("Penhasco", folder, x + w / 2, side * (half + depth / 2 - 300), -400, w + 50, depth, h, M["cliff"], yaw=rng.uniform(-4, 4))
            x += w
    # oeste: paredão alto com a cachoeira no meio
    y = -half
    while y < half:
        w = rng.uniform(900, 1500)
        if abs(y + w / 2) > 900:
            box("Penhasco_Oeste", folder, -(half + 700), y + w / 2, -400, 1600, w + 50, rng.uniform(3200, 4600), M["cliff"])
        y += w
    box("Penhasco_Cachoeira", folder, -(half + 1100), 0, -400, 1200, 2000, 3600, M["cliff"])
    waterfall(-(half + 450), 0, 900, 3200, -330)


def village(rng, river_half):
    roofs = [M["roof_teal"], M["roof_slate"], M["roof_ochre"]]
    count = 0
    # quarteirões: (x mínimo, x máximo, y mínimo, y máximo)
    districts = [
        (-8200, -1800, river_half + 500, 8200),
        (1800, 8200, river_half + 1500, 8200),
        (-8200, -2000, -8200, -river_half - 500),
        (2000, 7800, -1600, -river_half - 500),
        (-1700, 1700, -8200, -3600),
    ]
    for (x0, x1, y0, y1) in districts:
        x = x0
        while x < x1:
            y = y0
            col_w = rng.uniform(800, 1100)
            while y < y1:
                d = rng.uniform(700, 1000)
                # pula a área da torre, da praça, da rua principal e do campo de treino
                cx, cy = x + col_w / 2, y + d / 2
                if (abs(cx) < 2200 and cy > 1000) or (abs(cy + 2200) < 900 and cx > -2200) \
                        or (-7300 < cx < -3100 and -7300 < cy < -3900):
                    y += d + 150
                    continue
                if rng.random() < 0.88:
                    floors = rng.choice([1, 2, 2, 3, 3, 4])
                    yaw = rng.choice([0, 90, 180, 270]) + rng.uniform(-3, 3)
                    house(f"Casa{count:03d}", x + col_w / 2, y + d / 2, 0, col_w - 120, d - 120, floors, yaw, rng.choice(roofs))
                    count += 1
                else:
                    tree(f"ArvoreQuintal{count:03d}", x + col_w / 2, y + d / 2, 0, rng, autumn=rng.random() < 0.3)
                y += d + 150
            x += col_w + 150
    return count


def build():
    rng = random.Random(SEED)
    river_half = 600

    build_materials()
    open_or_create_level()

    environment()
    terrain(river_half)
    cliffs(rng)
    council_tower(0, 4200)
    gate(8600, -2200)
    training_ground(-5200, -5600, rng)
    for i, x in enumerate((-5500, -2600, 0, 3200, 6200)):
        bridge(f"Ponte{i}", x, 500 if x != 0 else 900, river_half)
    houses = village(rng, river_half)

    # lanternas na praça e na rua principal
    for i, (lx, ly) in enumerate([(-1500, -1200), (1500, -1200), (-1500, -3200), (1500, -3200)]):
        lantern(f"LanternaPraca{i}", lx, ly, 0)
    for i in range(7):
        x = 2200 + i * 950
        lantern(f"LanternaRua{i}a", x, -1780, 0)
        lantern(f"LanternaRua{i}b", x, -2620, 0)

    # árvores nas bordas, perto dos penhascos
    for i in range(70):
        side = rng.choice([-1, 1])
        tree(f"Arvore{i:02d}", rng.uniform(-8800, 8000), side * rng.uniform(8300, 9000), 0, rng, autumn=rng.random() < 0.25)

    les.save_current_level()
    unreal.log(f"Vila de Kazehara pronta: {houses} casas. Mapa salvo em {LEVEL_PATH}.")


build()
