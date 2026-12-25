"""Which model of New Super Mario Bros. U Deluxe stands in for which of the DS game's objects: as MODELS in enemies.py, but these go with the coins, blocks and HUD
(tools/elements), not with the enemies. More options: turned: Deluxe's model is turned around its height by so many degrees first; sharper: textures that the first
picture of a loop in the common tileset takes the place of, which has more pixels; red: another one from it, with the yellow made red. one: textures that a material
draws over another, put on it for good: new name, lower, upper; looks may name them. cube: the front of a block that all six of its sides get. scale: also
(wide, high, deep). out: moved to the player. mirrored: left and right exchanged. parts: several of the file's models as one, see make_pack.together. light: its picture times
this. bright: lit as Deluxe's characters are, not as its world map is. cap: a Toad house's mushroom in other colors.
letter: a new texture with it."""

RED = {v: {'goal_flag.0': 'goal_flag.1', 'goal_pole.0': 'goal_pole.1'} for v in range(4)}
FLAG = ' '.join('%s=@%s' % (n, n) for n in ('skl_root', 'flag_start', 'flag01', 'flag02', 'flag03'))

# Doors: the DS's leaves are open at rest, Deluxe's are closed; both turn around their own hinges
SINGLE = {'doorA': ('y', 180), 'obake_door_A': ('y', 180)}
GATE = 'tobira=obj_door_torideboss %s=door_torideboss_L %s=door_torideboss_R'
LEAVES = {'door_torideboss_L': ('y', -180), 'door_torideboss_R': ('y', 180)}


def wood(blocks, y=0, *more):
    """A beam of Deluxe's turning wood, of so many blocks, and what holds it."""
    names = ['L'] + ['M'] * (blocks - 2) + ['R']
    return [('lift_zen_rotate_wood_' + n, (16 * i - 8 * blocks + 8, y, 0), 1, 0) for i, n in enumerate(names)] + list(more)


def leaf(which, wide, high, low, upper):
    return 'obj_sea_wakame', (0, 1.6, 0), (wide, high, .4), 0, 'wakame_%s_01' % which, low, 'wakame_%s_02' % which, upper


CLASP = 'lift_zen_rotate_wood_clasp', (0, 0, 2), .72, 0
SPOKE = 'lift_zen_rotate_wood_pillar'

# The world map's Toad houses: a mushroom, and the piece of wood that it is on and that stays. The large one is yellow.
HOUSES = {'r': ((214, 14, 14), (255, 255, 255)), 'g': ((22, 170, 44), (255, 255, 255)), 'a': ((112, 84, 236), (255, 255, 255)), 'b': ((255, 196, 28), (232, 60, 20))}


def houses():
    out = []
    for worlds, k in (((1, 3, 7, 8), 1), ((2, 5), 1.25)):
        for kind, colors in HOUSES.items():
            new = {'cap': {'house_' + kind: ('KinokoRed_alb', *colors)}, 'looks': {v: {'KinokoRed_alb': 'house_' + kind} for v in range(4)}, 'bright': True}
            out.append((['w%d_kinoko_%s' % (w, kind) for w in worlds if kind != 'a' or w == 1], 'cobKinokoRed', 'cobKinokoRed', 'kinoko_%s=cobKinokoRed' % kind,
                        {'scale': k * (.44 if kind == 'b' else .282), 'up': 3 if kind == 'b' else 3.8, 'hide': ['trunk__mtKinokoRed'], **new}))
        out.append((['w%d_kinoko_p' % w for w in worlds], 'cobKinokoRed', 'cobKinokoRed', 'kinoko_p=cobKinokoRed',
                    {'scale': k * .39, 'up': k * 4.8, 'hide': ['kinoko__mtKinokoRed'], 'bright': True}))
    return out


OBJECTS = [
    # star coins, and those that were collected before
    (['coin'], 'star_coin', 'star_coinA', 'coin_model=star_coinA_model', {'scale': 0.8}),
    (['blie_coin'], 'star_coin', 'star_coinB', 'blue_coin_model=star_coinB_model', {'scale': 0.8}),
    (['pata_block'], 'obj_block', 'pata_block', 'block=skl_root', {'scale': 1.0, 'cube': 'polygon0', 'sharper': {'pata_block': 'hatena_anime_L'}, 'red': {'pata_block.red': 'pata_block'}, 'looks': {1: {'pata_block': 'pata_block.red'}}}),
    # the goal's flag, and it with its pole; the red ones are of the secret exits
    (['obj_goal_flag'], 'goal_set', 'goal_flag', FLAG, {'scale': 1.3, 'turned': 180, 'hide': ['polygon0']}),
    (['obj_goal_flagR'], 'goal_set', 'goal_flag', FLAG, {'scale': 1.3, 'turned': 180, 'hide': ['polygon0'], 'looks': RED}),
    (['all_goal_flag'], 'goal_set', 'goal_flag', 'goal_post=all_root', {'scale': 1.0, 'turned': -90}),
    (['all_goal_flagR'], 'goal_set', 'goal_flag', 'goal_post=all_root', {'scale': 1.0, 'turned': -90, 'looks': RED}),
    # the one on the castle: Mario's or Luigi's
    (['s_flag'], 'middle_flag', 'middle_flag', 'all_loot=skl_root pole=flag_pole00 flag1=flag_start flag2=flag01',
     {'scale': 0.834, 'turned': 90, 'one': [('cloth.%d' % n, 'middle_flag_base.%d' % n, 'middle_flag.%d' % n) for n in (0, 1, 2)],
      'looks': {v: {'cloth.0': 'cloth.%d' % n, 'middle_flag_base.0': 'middle_flag_base.%d' % n} for v, n in ((0, 1), (1, 2))}}),
    (['barrel'], 'block_taru', 'block_taru', 'barrel_model_fix=block_taru_model', {'scale': 2.0}),
    (['W_tobira'], 'obj_door', 'obj_doorA', 'joint1=obj_doorA joint2=doorA', {'scale': (.5556, .778, .5), 'bent': SINGLE}),
    (['W_tobira_o'], 'obj_door_obake', 'obj_obake_door', 'joint1=obj_obake_door joint2=obake_door_A', {'scale': (.814, 1.043, .5), 'bent': SINGLE}),
    (['W_tobira_b'], 'obj_door_torideboss', 'obj_door_torideboss', GATE % ('L', 'R'), {'scale': (.6667, .7059, .5), 'bent': LEAVES}),
    (['W_tobira_k'], 'obj_door_torideboss', 'obj_door_torideboss', GATE % ('l', 'r'), {'scale': (.6667, .9412, .5), 'bent': LEAVES}),
    # what hurts
    (['I_tekkyu'], 'guru', 'guru', 'chain=guru_center,guru_chain iron_ball=guru_iron_ball', {'scale': 1.0}),
    (['iron_ball'], 'gabon', 'ball', 'iron_ball=ball_model', {'scale': 1.2}),
    (['big_iron_ball'], 'gabon', 'ball', 'big_iron_ball=ball_model', {'scale': 2.44}),
    (['I_TEST_kui'], 'daikonbou', 'daikonbou', 'daikonbou=daikonbou_model', {'scale': 1.0}),
    (['obj_rot_cannon_a'], 'killer_rot_houdai', 'killer_rot_houdai_a', 'cannon_a=killer_rot_houdai_a_model', {'scale': .97}),
    (['obj_rot_cannon_b'], 'killer_rot_houdai', 'killer_rot_houdai_b', 'canon_b=killer_rot_houdai_b_model', {'scale': .97}),
    (['I_killer_houdai'], 'killer_houdai', 'killer_houdai_a', 'pPlane1=houdai_a_model', {'scale': 1.0, 'turned': 90, 'middle': True}),
    (['I_killer_black'], 'killer_houdai', 'killer_houdai_c', 'pPlane1=houdai_c_model', {'scale': 1.0, 'middle': True}),
    (['I_killer_ashiba'], 'killer_houdai', 'killer_houdai_b', 'pPlane1=houdai_b_model', {'scale': (1.0, 1.07, 1.0), 'turned': 90, 'up': -16}),
    (['magnum_battery'], 'killer_mag_houdai', 'killer_mag_houdai', 'magnum_battery=all_root', {'scale': 1.0, 'up': -48, 'hide': ['polygon0', 'polygon1']}),
    (['magnum_battery2'], 'killer_mag_houdai', 'killer_mag_houdai', 'magnum_battery2=all_root', {'scale': 1.0, 'hide': ['polygon2']}),
    (['fire_cannon'], 'fire_cannon', 'fire_cannon', 'fire_cannon=fire_cannon', {'scale': 1.0}),
    (['W_yougan'], 'kazan_rock', 'kazan_rock', 'polySurface1=kazan_rock', {'scale': 1.15}),
    # what helps
    (['s_pulley'], 'lift_tenbin', 'lift_tenbin_kassha', 's_pulley1=lift_tenbin_kassha_model', {'scale': 1.08, 'light': (1.7, 1.7, 1.7)}),
    (['obj_e3_ring'], 'red_ring', 'red_ring', 'modle=red_ring', {'scale': .48, 'light': (3.2, 3.2, 3.2)}),
    (['hatena_switch'], 'switch', 'switch_hatena', 'skl_root=switch_hatena_all_root hatena_switch_jo=scale_joint', {'scale': 1.7}),
    (['t_box'], 'treasure_box', 'treasure_box', 'skl_root=box t_box_top=top', {'scale': .7}),
    (['W_kusari'], 'tarzantsuta', 'tarzanchain', 'kusari=node_root', {'scale': 1.0, 'parts': [('tarzanchain', (0, 250, 0), 1, 0), ('tarzanchain', (0, 122, 0), 1, 0)]}),
    (['W_maruta'], 'lift_maruta', 'lift_maruta', 'maruta=lift_maruta', {'scale': (.836, .92, .92)}),
    (['yajirusi_r'], 'kanban_yajirushi', 'kanban_yajirushi', 'world_root=kanban', {'scale': 1.25}),
    (['yajirusi_l'], 'kanban_yajirushi', 'kanban_yajirushi', 'world_root=kanban', {'scale': 1.25, 'mirrored': True}),
    (['obj_wakame'], 'obj_sea_wakame', 'obj_sea_wakame', ' '.join('wakame_%s_0%d=wakame_%s_0%d' % (w, i, w, i) for w in 'LMS' for i in (1, 2)),
     {'scale': 1.0, 'parts': [leaf('L', .2, .42, 1.6, 37.5), leaf('M', .19, .33, 1.6, 29.7), leaf('S', .18, .255, 1.6, 23.4)]}),
    (['balanceA'], 'lift_guraIwa', 'lift_guraIwa', 'balance_isletA1=lift_guraIwa', {'scale': (.47, .8, .47)}),
    (['r_lift_S'], 'lift_zen_rotate_wood', 'lift_zen_rotate_wood_M', 'r_lift_S1=lift_zen_rotate_wood_M', {'scale': 1.0, 'parts': wood(4, 0, CLASP)}),
    (['r_lift_L'], 'lift_zen_rotate_wood', 'lift_zen_rotate_wood_M', 'pPlane1=lift_zen_rotate_wood_M', {'scale': 1.0, 'parts': wood(8, 0, CLASP)}),
    (['seesaw'], 'lift_zen_rotate_wood', 'lift_zen_rotate_wood_M', 'seesaw1=lift_zen_rotate_wood_M', {'scale': 1.0, 'parts': wood(16, 0, CLASP)}),
    (['swing'], 'lift_zen_rotate_wood', 'lift_zen_rotate_wood_M', 'swing=lift_zen_rotate_wood_M',
     {'scale': 1.0, 'parts': wood(8, -116, (SPOKE, (0, 0, -2), (.6, .56, .6), 0), CLASP)}),
    (['savage_lift'], 'lift_kanransha', 'lift_kanransha_M', 'savage_lift=lift_kanransha_M',
     {'scale': 1.0, 'parts': [('lift_kanransha_' + n, (16 * i - 56, 0, 0), 1, 0) for i, n in enumerate('LMMMMMMR')]}),
    (['rect_lift'], 'lift_zen_kaitenita', 'lift_zen_kaitenita_A', 'rect_lift=lift_zen_kaitenita_A', {'scale': .5}),
    (['square_lift'], 'lift_zen_kaitenita', 'lift_zen_kaitenita_D', 'square_lift1=lift_zen_kaitenita_D', {'scale': (.5, .75, .5)}),
    (['W_rift'], 'lift_huriko_yougan', 'lift_huriko_yougan_L', 'riht=lift_huriko_yougan_L', {'scale': (1.45, 1.9, 1.45), 'up': 16}),
    (['kuruma4'], 'lift_suisha', 'lift_suisha_4line', 'kuruma4=lift_suisha_4line_model', {'scale': .64}),
    (['kuruma3_L'], 'lift_zen_rotate_wood', SPOKE, 'kuruma3_L=' + SPOKE, {'scale': 1.0, 'parts': [(SPOKE, (0, 0, 6), (.36, .24, .36), a) for a in (60, 180, 300)] + [CLASP]}),
    (['kuruma3_S'], 'lift_zen_rotate_wood', SPOKE, 'polySurface1=' + SPOKE, {'scale': 1.0, 'parts': [(SPOKE, (0, 0, 6), (.36, .2, .36), a) for a in (60, 180, 300)] + [CLASP]}),
    (['jump_step'], 'wii:Object/jump_step', 'jump_step', 'j_base=j_base j_spring=j_spring j_top=j_top', {'scale': 1.0}),
    (['koopa_key'], 'wii:Object/key_boss_castle', 'key_boss_castle', 'koopa_key=key_boss_castle', {'scale': .26, 'middle': True}),
    (['w_cannon'], 'wii:Object/warp_cannon', 'warp_cannon', 'all_root=warp_cannon battery=warp_cannon_body gun_barrel1=warp_cannon_gun gun_barrel2=warp_cannon_gun_mouth',
     {'scale': .75, 'letter': {'number.7': '7'}, 'looks': {1: {'number.0': 'number.1'}, 2: {'number.0': 'number.7'}, 3: {'number.0': 'number.2'}}}),
    # the world map
    *houses(),
    (['hammer_map'], 'bros', 'bros_hammer', 'polySurface1=bros_hammer_model', {'scale': 0.75, 'middle': True}),
    (['I_yukidama'], 'seichan', 'ball_ice', 'I_yukidama=ball_model', {'scale': 3.05}),
]
