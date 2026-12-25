"""Which model of New Super Mario Bros. U Deluxe stands in for which of the DS game's, and what goes with what."""

# DS model files; Deluxe's file and model; which of its bones moves with which DS joint: 'joint=bone', more bones behind a comma go
# along with the first; '!' before the bone: it turns around its place in Deluxe's model at rest, '@': around the joint's; joints and bones with the same name (but for
# upper and lower case and underscores) belong together anyway.
# '+bone=a,b': that one goes halfway between two others. hide: shapes that are left out. only: the variants a shape is seen in. scale: how large one of Deluxe's pixels
# is, in place of what is worked out from both; its root is at the DS's then, or with middle: their middles meet. bent: bones turned around an axis by so many degrees at first: mouths
# that are open in only one of the two. sizes: how much larger a bone's part is made. still: arms that stay as they are. up: moved up so many DS pixels. looks: textures by
# the variant that the game tells (PC_modelVariant). A file with wii: before it is one of New Super Mario Bros. Wii's, if the player has that. spikes: faces longer than so many DS pixels don't count for how large it is:
# some DS models have long thin ones that are never seen. instead: another of its textures for one. swapped: a new one, with red and blue exchanged.
# Bowser and Bowser Jr. stay the DS's: the player wants them so.
MODELS = [
    (['kuribo'], 'kuribo', 'kuribo', '', {}),
    (['nokonoko'], 'nokonokoA', 'nokonokoA', 'armL=arm_l armR=arm_r legL=leg_l legR=leg_r', {'scale': 0.89, 'looks': {1: {'nokonoko.1': 'nokonoko.2'}}}),
    (['net_nokonoko'], 'nokonokoA', 'nokonokoA', 'arm_l1=arm_l arm_r1=arm_r face_1=head leg_l1=leg_l ankle_l1=foot_l leg_r1=leg_r ankle_r1=foot_r',
     {'scale': 0.89, 'looks': {1: {'nokonoko.1': 'nokonoko.2'}}}),
    (['shell_green_b'], 'nokonokoA', 'nokonoko_shell', 'shell_g_model=nokonoko_shell_model', {}),
    (['noko_shell_red'], 'nokonokoA', 'nokonoko_shell', 'shell_r_model=nokonoko_shell_model', {'looks': {0: {'nokonoko_shell.1': 'nokonoko_shell.2'}}}),
    (['pakkun'], 'pakkun', 'pakkun', '+head=mouth_lower,mouth_upper', {'still': ['hand_L', 'hand_R']}),
    (['v_pakkun'], 'pakkun', 'pakkun', '+head=mouth_lower,mouth_upper neck_02=@neck_02 neck_03=@neck_03 mouth_lower=@mouth_lower mouth_upper=@mouth_upper',
     {'scale': 0.85, 'sizes': {'hand_L': 0.7, 'hand_R': 0.7}, 'still': ['hand_L', 'hand_R'],
      'bent': {'hand_L': ('y', -90), 'hand_R': ('y', -90), 'mouth_lower': ('x', 35), 'mouth_upper': ('x', -35)}}),
    (['hammer_bros'], 'bros', 'bros', 'armL=arm_l1 armR=arm_r1 joint7=wrist_r1 head=face_1 legL=leg_l1 foot_L=ankle_l1 legR=leg_r1 foot_R=ankle_r1',
     {'scale': 0.857, 'looks': {1: {'bros_all.0': 'bros_all.1'}, 2: {'bros_all.0': 'bros_all.2'}}}),
    (['himan'], 'bros_mega', 'bros_mega', 'armL=arm_l1 armL_end=wrist_l1 armR=arm_r1 armR_end=wrist_r1 head=face_1 legL=leg_l1 legR=leg_r1', {}),
    (['I_hanmmer'], 'bros', 'bros_hammer', 'pPlane1=bros_hammer_model', {'scale': 0.75, 'middle': True}),
    (['boomerang'], 'bros', 'bros_boomerang', 'pCube1=bros_boomerang_model', {'scale': 1.05, 'middle': True}),
    (['m_hammer'], 'bros_mega', 'mega_hammer', 'm_hammer=mega_hammer', {'bent': {'mega_hammer': ('y', 90)}}),
    (['wanwan'], 'wanwan', 'wanwan', 'skl_root=body_center jaw_lower1=!mouth_Downer_1,mouth_Downer_2,mouth_Downer_3 '
     'jaw_upper1=!mouth_Upper_1,mouth_Upper_2,mouth_Upper_3 jaw_upper1=!eye', {'bent': {'mouth_Upper_1': ('x', 20), 'mouth_Downer_1': ('x', -20)}}),
    (['wanwan_chain'], 'wanwan', 'wanwan_chainA', 'wanwan_chain=wanwan_chainA_model', {}),
    (['dossun'], 'dossun', 'dossun', 'dossun_model=dossun_root', {'only': {'polygon2': [0], 'polygon3': [1], 'polygon4': [2]}}),
    (['killer'], 'killer', 'killer', 'killer_model=skl_root', {}),
    (['mag_killer'], 'killer_mag', 'killer_mag', 'mag_killer=skl_root', {}),
    (['crow'], 'wii:Object/crow', 'crow', 'hane_L1=wing_L1 hane_L2=wing_L2 hane_R1=wing_R1 hane_R2=wing_R2', {'scale': 1.36}),
    (['basabasa'], 'basabasa', 'basabasa_fly', '', {}),
    (['basabasa_wait'], 'basabasa', 'basabasa_wait', 'face=head', {}),
    (['bilikyu'], 'bilikyu', 'bilikyu', '', {'scale': 0.8}),
    (['bombhei'], 'bombhei', 'bombhei', 'ef_fire=ef_bombhei', {'scale': 0.87}),
    (['met_body'], 'met', 'met', 'L_foot=foot_L L_hand=hand_L R_foot=foot_R R_hand=hand_R', {}),
    (['met_shell'], 'met', 'met_shell', 'head=met_shell_model', {}),
    (['toge_met_body'], 'met_toge', 'met_toge', 'L_foot=foot_L L_hand=hand_L R_foot=foot_R R_hand=hand_R', {}),
    (['karon_body'], 'karon', 'karon', '', {'scale': 0.465}),
    (['karon_head'], 'karon', 'karon_head', 'karon_ago=karon_head_all', {}),
    (['togezo'], 'togezo', 'togezo', '', {'spikes': 7}),
    (['togezo_shell'], 'togezo', 'togezo_shell', 'togezo_model=togezo_shell', {}),
    (['paipo'], 'paipo', 'paipo', '', {}),
    (['jugem_body'], 'jugem', 'jugem', 'arm_l=arm_L1 arm_l_end=hand_L arm_r=arm_R1 arm_r_end=hand_R', {}),
    (['jugem_cloud'], 'jugem', 'cloud', 'cloud_model=skl_root', {}),
    (['gabon'], 'gabon', 'gabon', 'arm_L=arm_l1 arm_R=arm_r1 leg_L=leg_l1 leg_R=leg_r1 lip_l=mouth_lower lip_h=mouth_upper', {'scale': 1.05, 'up': -2.2, 'sizes': {'leg_l1': 1.28, 'leg_r1': 1.28}}),
    (['gesso'], 'gesso', 'gesso', '', {}),
    (['pukupuku', 'big_pukupuku'], 'pukupuku', 'pukupuku', '', {}),
    (['togepuku'], 'pukupuku_toge', 'pukupuku_toge', 'ski_root=skl_root', {}),
    (['crasher'], 'crasher', 'crasher', '', {}),
    (['choropu'], 'choropoo', 'choropoo', 'backbone=skl_root L_foot=foot_left L_hand=arm_left R_foot=foot_right R_hand=arm_right', {'hide': ['polygon0', 'polygon1']}),
    (['f_snake'], 'fire_snake', 'fire_snake_head', 'locator1=skl_root f_snake=body', {'cut': 1}),
    (['f_body'], 'fire_snake', 'fire_snake_body', 'f_body1=fire_snake_body_model', {'cut': 1}),
    (['keronpa'], 'keronpa', 'keronpa', '', {'scale': 1.0}),
    (['sanbo_head'], 'sanbo', 'sanbo_head_orange', 'skl_root=sanbo_head_orange_model', {'scale': 0.82, 'middle': True}),
    (['sanbo_body'], 'sanbo', 'sanbo_orange', 'needle=sanbo_body_orange_model', {'scale': 0.8, 'middle': True}),
    (['head'], 'hanachan', 'hanachan_head', 'flower=flower_1', {'only': {'polygon0': [1], 'polygon1': [0]}, 'scale': 1.1}),
    (['body01', 'body02', 'body03', 'body04'], 'hanachan', 'hanachan_body', 'leg_L=leg_L1 foot_L=leg_L2 leg_R=leg_R1 foot_R=leg_R2',
     {'scale': 1.1, 'looks': {1: {'hanachan_body.0': 'hanachan_body.1'}}}),
    (['t_head'], 'hanachan_big', 'hanachan_big_head', 'ha_head_model=skl_root flower=flower_1', {'hide': ['polygon0'], 'scale': 1.6}),
    (['t_body01', 't_body02', 't_body03', 't_body04'], 'hanachan_big', 'hanachan_big_body', 'skl_root1=skl_root', {}),
    (['balloon_teresa'], 'teresa', 'teresaA', 'mouth1=chin1', {}),
    (['bakubaku'], 'bakubaku', 'bakubaku', 'skl_root_=skl_root rifht_hand=right_hand', {}),
    (['moray'], 'unabon', 'unabon_S', 'skl_root=skl_root_S,body01,fin0,body02 fin_01=body03 fin_02=body04 fin_03=body05,body06 fin_04=body07,body08,body09 head_01=nose mouth_u_01=mouth',
     {'scale': .8, 'out': 32, 'instead': {'body_env': 'lm_02e'}}),
    (['moray_big'], 'unabon', 'unabon_S', 'skl_1=skl_root_S,body01 skl_2=fin0 fin_01=body02 fin_02=body03,body04 fin_03=body05 fin_04=body06,body07 fin_05=body08,body09 head_01=nose mouth_u_01=mouth',
     {'scale': .8, 'out': 32, 'instead': {'body_env': 'lm_02e'}, 'swapped': {'body_R': 'body_S'}, 'looks': {0: {'body_S': 'body_R'}}}),
]

# What the DS has flat pictures of (PCModel in decomp/include/PC/Values.hpp): parts: file, model, the bone of what is before it that it is
# at, where there. size: DS pixels for one of Deluxe's. up: of what is at the entity's place. motions, by PCMotion: how many times
# the DS's own runs meanwhile; the frames used; for each part the motion and how often it runs, or None: it is not seen then; up: for this motion alone.
PICTURES = [
    ('goomba', 0, 1.0, 0, [('kuribo', 'kuribo')], {0: (3, None, ('walk', 1)), 1: (1, (0, 28), ('damage', 1))}, {}),
    ('paragoomba', 1, 1.0, 0, [('kuribo', 'kuribo'), ('wing', 'wing', 'jnt_wing', (0, 0, 0))], {0: (3, None, ('walk', 1), ('wing_kuri', 8))}, {}),
    ('koopa', 2, 1.0, 0, [('nokonokoA', 'nokonokoA')],
     {0: (1, None, ('walkA', 1)), 2: (1, (40, 78), ('revival', 1)), 4: (1, None, ('BGM_anim_walkA_1', 1))}, 'koopa'),
    ('paratroopa', 3, 1.0, 0, [('nokonokoA', 'nokonokoA'), ('wing', 'wing', 'skl_root', (0, 4, -4))],
     {3: (1, None, ('flyA', 1), ('wing_pata', 1), {'up': 6}), 0: (1, None, ('walkA', 1), ('wing_pata', 2)), 4: (1, None, ('BGM_anim_flyA_1', 1), ('wing_pata', 1))}, 'koopa'),
    ('shell', 4, 1.0, 0, [('nokonokoA', 'nokonoko_shell')], {0: (1, (0, 0), None)}, 'koopa'),
    ('boo', 5, 1.05, -11.2, [('teresa', 'teresaA'), ('teresa', 'teresaB', None, (0, 0, 0))],
     {0: (1, None, ('wait', 1), None), 5: (1, None, None, ('shay_teresaB_wait', 2))}, {}),
    ('podoboo', 6, 0.9, 0, [('bubble', 'bubble')], {0: (1, (0, 0), None)}, {}),
]
