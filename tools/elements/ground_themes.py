"""Which of New Super Mario Bros. U Deluxe's tiles stand for which blocks of the DS's tilesets: for ground.py, which says how to
read a line. The sheets are its levels' tilesets: 1.1-3_1 is Pa1_1-3_1, the first one of 1-3's first area.
"""

# What most of the DS's tilesets have at the same numbers. An inner corner is named after where it is open: in_ur is ground with
# the open air beyond its upper right corner.
NAMES = dict(fill='100-105', left='106-109', ul='10A', right='10B-10E', ur='10F', top='110-113', bottom='114-117', ll='118', lr='119',
             in_ur='11A', in_ul='11B', in_ll='11C', in_lr='11D')

CASTLE = dict.fromkeys('abcd', (.5, .72))
TOWER = {}

BEACH = dict(NAMES, bottom='160', ll='152', lr='153', in_ll='144', in_lr='154')
BEACH_BLOCKS = '''
        fill: b.0D
        left: b.4B|4E
        right: a.B6|B9
        ul: a.0D
        ur: a.17
        top: b.09-0C
        bottom: a.57-58
        ll: a.20
        lr: a.3D
        in_ur: a.08
        in_ul: a.25
        in_ll: a.12
        in_lr: a.B5
        149 14A 15F: s.15-18
        159 15A 14B 14C 14E: s.05-08 / s.09-0C / s.0D-10 / s.11-14
        129-12A = sand[0-1,0]
        139-13A = sand[0-1,0]
        12E: sand[0,1]
        12B-12C = sand[2-3,0]
        13B-13C = sand[2-3,0]
        12F: sand[3,1]
        15B-15E = palm[0-3,0]
        16B-16E = palm[0-3,1]
        17B-17E = palm[0-3,2]
        169 174 184 176 186 170 172 180 182: palm[1,3]
        16A 175 185 177 187 171 173 181 183: palm[2,3]
        140: a.2A
        142 164 145 163: a.2B-2E
        143: a.2F
        150-151 = a.2A a.2F
        '''
BLUE = '''
        fill: c.00 @ 16x12 1,2=c.DA-DD/c.DE-E1/c.E2-E5/c.E6-E9/c.EA-ED/c.EE-F1/c.F2-F5/c.F6-F9 8,1=d.28-2E/d.2F-35/d.36-3C/d.3D-43/d.44-4A/d.4B-51/d.52-58/d.59-5F _ d.8F-96
        left: d.8E / e.0E
        right: d.9C / e.1B
        ul: d.7F
        ur: d.8D
        top 13F: d.81-88
        bottom: blue_edges[0,0]
        ll: blue_edges[1,0]
        lr: blue_edges[2,0]
        in_ul: blue_grass[2,0]
        in_ur: blue_grass[3,0]
        in_ll in_lr: c.00
        11E: d.7D
        12E: blue_grass[0,0]
        11F: d.7B
        12F: blue_grass[1,0]
        '''
PURPLE = .45, .92, (1, .78, 1.1)
LAVA = dict(NAMES, ur='10B', right='10C-10E')
BACK = 'c.4B-4C! c.61-63! / c.4D-4E! c.64-66! / c.4F-50! c.67-69! / c.51-52! c.6A-6C! / c.53-54! c.6D-6F!'
CLIFF = dict(NAMES, left='106-109 11C', right='10B-10D 11D', in_lr='11E', in_ll='11F')
CLIMB = '''
        127 132: lava_steep[0,0]
        137 139 142: lava_steep[0,1]
        128 133: lava_steep[1,0]
        138 13A 143: lava_steep[1,1]
        '''
VOLCANO = '''
        fill: b.00
        left: b.21
        right: b.09
        ul: b.20
        ur: b.08
        top 129: b.04
        bottom: b.0D
        ll: b.25
        lr: b.11
        in_ul: b.2C
        in_ur: b.1F
        in_ll in_lr: b.00
                '''
ICE = '''
        {fill}: b.0D
        {top}: a.CF
        {ul}: a.C9
        {ur}: a.C1
        {left}: a.CA
        {right}: a.C0
        {bottom}: b.28-2A
        {ll}: a.CC
        {lr}: a.C4
        {up}: b.5D
        {down}: b.5F
        {under_up}: b.60<
        {under_down}: b.60
        {in_ul}: b.04
        {in_ur}: b.06
        {in_ll}: a.CD
        {in_lr}: a.BE
        '''

CAVE = '''
        fill: f.64 _ f.64 f.BE-BF f.64 f.64 f.DC-E3 f.64
        left: f.7C
        right: f.72
        ul: f.86
        ur: f.80
        top: ^ f.76 f.BC-BD f.76 f.76 f.D4-DB f.76 ~ f.76
        bottom: f.60
        ll: f.68
        lr: f.71
        in_ul: f.85
        in_ur: f.7A
        in_ll: e.04
        in_lr: e.05
        '''

THEMES = {
    # Grassland: Acorn Plains
    'I_M_nohara': dict(names=NAMES, sheets='a=1.1-1_1 b=2.1-3_1 c=1.9-1_1 d=1.1-5_1 e=2.1-1_1', blocks='''
        fill 316: a.E2-E5 a.E2 a.E3 a.E5 a.E4 a.E2 a.E3 a.E4 a.E2 a.E5 a.E3 a.E2 a.E4 _ e.51-53 e.2E-2F e.51-53 e.2E-2F e.51-53 e.51-53
        left: a.E7|EA
        right 124 134: a.FA|FD
        ul: a.E0
        ur 137: a.E6
        top 13D: ^ e.4E-50 e.2C-2D e.4E-50 e.2C-2D e.4E-50 e.4E-50 ~ a.F3-F6
        bottom: a.9E-A1
        ll: a.E1
        lr: a.F9
        in_ur 126: a.FF
        in_ul: a.F7
        in_ll: d.FF
        in_lr: d.FD
        11E: b.7D
        12E: b.7E
        11F: b.7B
        12F: b.7C
        120-121 = b.72-73
        130-131 = b.74-75
        122-123 = a.EB-EC
        132-133 = a.ED-EE
        150-153 = bush_wide[1-4,0]
        154-159 = bush_wide[0-5,1]
        15A-15F = bush_wide[0-5,2]
        307-30A = bush_high[0-1,0] bush_high[0-1,1]
        30B-30E = bush_low[0-1,0] bush_low[0-1,1]
        160-161 170-171 = pink[0-1,0] pink[0-1,1]
        162-163 172-173 = white[0-1,0] white[0-1,1]
        164-165 174-175 = blue[0-1,0] blue[0-1,1]
        '''),
    # Castles: the frosted one's, with less blue
    'I_M_yakata': dict(sheets='a=1.4-23_1 b=2.4-23_1 c=3.4-23_1 d=1.3-23_1', tones=CASTLE, blocks='''
        12C: a.A7-AE / a.9F-A6
        12B: b.58 / b.62
        12D: b.4B / b.49
        128: a.DE
        129: a.DF-E6
        12A: b.00
        161 163 164: a.A7+b.00 / a.9F+b.00
        162: a.A8+a.DE / a.A0+a.DE
        165: a.8B
        166: b.6E-75
        167: b.6D
        10A: stone[0,0]
        10C 10D: stone[1,0]
        100-103 = d.A7-AA
        110-113 = pyramid[0-3,0]
        114-117 = ice2[0-1,0] ice2[0-1,1]
        118-119 = ice_tall[0,0] ice_tall[0,1]
        11A-11B = ice_wide[0-1,0]
        11C: ice1[0,0]
        195-197 = ice_floor[0-2,0]
        193-194 1A3-1A4 = face[0-1,0] face[0-1,1]
        126: spikes[0,0]
        13A: castle_right[0,0]
        13B: castle_left[0,0]
        17A-17C 18A-18C 17D-17F = gate[0-2,0] gate[0-2,1] gate[0-2,2]
        14E-14F 15E-15F 16E-16F = door[0-1,0] door[0-1,1] door[0-1,2]
        '''),
    # What levels end with: the castle, and the pieces of it that are drawn once more before the player who goes in; the tower's
    # wall beside a tower's exit
    'I_S_nohara': dict(sheets='a=1.6-21_1', blocks='''
        5C0-5C5 = goal[0-5,0]
        5C6-5CB = goal[0-5,1]
        5D0-5D5 = goal[0-5,2]
        5D6-5DB = goal[0-5,3]
        5E0-5E5 = goal[0-5,4]
        5E6-5EB = goal[0-5,5]
        5B0-5B3 5B4-5B7 5B8-5BB = goal[1-4,0] goal[1-4,1] goal[1-4,2]
        5F0-5F2 5F3-5F5 5F6-5F8 = goal[3-5,3] goal[3-5,4] goal[3-5,5]
        5CD-5CF 5DD-5DF = a.0E-10 a.0F-11
        5ED-5EF = a.6F-71
        '''),
    # Towers: Meringue Clouds' neighbor in the Rock-Candy Mines
    'I_M_toride': dict(sheets='a=1.6-21_1 b=2.6-21_1', tones=TOWER, blocks='''
        100 110 = a.28|29
        101: a.2A
        102-103 = a.52-53
        104-105 114-115 = a.6F-72
        111: a.73
        112: b.7B
        106-107 116-117 = a.0E-11
        109 11B: a.A6 / a.A7
        10B 128: a.08|0D
        10C: a.1C
        118-119 = a.B2-B3
        138-139 = a.A8-A9
        120: a.12
        121-122 = a.14-15
        130: a.26
        126-127 136-137 = a.0E-11
        12A-12B 13A-13B = a.0E-11
        12C-12D 13C-13D = a.A8-A9 a.B4-B5
        14A-14B 15A-15B = a.0E-11
        14C-14D 15C-15D = a.0E-11
        140-141 150-151 = a.A8-AB
        142-143 152-153 = a.B2-B5
        154: a.80
        155-156 = a.82-83
        123: tower_right[0,0]
        133: tower_left[0,0]
        124: spikes[0,0]
        134: spikes_down[0,0]
        18A-18C 19A-19C 18D-18F = gate[0-2,0] gate[0-2,1] gate[0-2,2]
        113: rope[0,0]
        '''),
    # Caves: the ones below Acorn Plains
    'I_M_chika': dict(names=dict(NAMES, right='10C-10F', ur='10B', in_ul='11A', in_ur='11B'),
                      sheets='a=1.9-4_2 b=2.9-4_2 e=1.1-1_3 f=1.1-2_2 g=1.1-3_2', blocks='''
        fill: f.64 @ 14x12 1,1=f.9F-A1/f.A2-A4/f.A5-A7 7,1=f.A8-A9/f.AA-AB 9,5=f.AC-AF/f.B0-B3/f.B4-B7/f.B8-BB 3,7=f.A8-A9/f.AA-AB _ f.64 f.BE-BF f.64 f.64 f.DC-E3 f.64
        left: f.7C
        right: f.72
        ul: f.86
        ur: f.80
        top 12A: ^ f.76 f.BC-BD f.76 f.76 f.D4-DB f.76 ~ f.76
        bottom: f.60
        ll: f.68
        lr: f.71
        in_ul: f.85
        in_ur: f.7A
        in_ll: e.04
        in_lr: e.05
        120: g.29
        121: f.93
        122: g.28
        123: g.27
        126: g.17
        127: g.16
        12B: f.86%f.68
        12C-12D: f.76%f.60
        12E: f.80%f.71
        140-145 = cap[0-5,0]
        150-155 = cap[0-5,1]
        180-185 = cap_green[0-5,0]
        190-195 = cap_green[0-5,1]
        319-31A 317-318 = stem[0-1,0] stem[0-1,1]
        1A0: b.6F
        ''' + ICE.format(fill='1A1 1C0', top='1A7 1A8 1AF', ul='1A9', ur='1AA', left='1A3', right='1A5 1A6', bottom='1D2 1D3', ll='1D0',
                          lr='1D1', up='1AB', under_up='1BB', down='1F2', under_down='1F3', in_ul='1AE', in_ur='1AD', in_ll='1D4', in_lr='1D5')),
    # Snow: the Frosted Glacier
    'I_M_setsugen': dict(names=NAMES, sheets='a=1.9-4_2 b=2.9-4_2 c=1.4-4_1 d=2.4-4_1', blocks='''
        fill: c.86 _ c.CF-D1 c.86 c.B6-BD c.86 c.E0-E1 c.86
        left: c.98
        right: c.9C
        ul: c.8F
        ur: c.8E
        top 13D: ^ c.CC-CE c.46 c.AE-B5 c.47 c.DE-DF c.48 ~ c.46-48 c.46
        bottom: c.4A
        ll: c.91
        lr: c.90
        in_ur: c.AB
        in_ul: c.AA
        in_ll: c.9B
        in_lr: c.A0
        11E: c.AC<
        12E: c.AD<
        11F: c.AC
        12F: c.AD
        127: c.98
        128: c.A0
        122: snow[6,0]
        132-134: c.46-48
        120 130 131 121 = snow[1,0] snow[0,0] snow[2,0] snow[0,0]
        126 136 135 125 = snow[4,0] snow[3,0] snow[5,0] snow[3,0]
        1BC-1BF = d.34-37
        140: b.6F
        1F0-1F1 = tubes[3-4,0]
        ''' + ICE.format(fill='141 160-163', top='147 148 14F', ul='149', ur='14A', left='143 144', right='145 146', bottom='172 173', ll='170',
                          lr='171', up='14B', under_up='15B', down='14C', under_down='15C', in_ul='14D', in_ur='14E', in_ll='174', in_lr='175')),
    # Woods: Soda Jungle
    'W_M_jungle': dict(names=dict(NAMES, fill='100-102'), sheets='a=1.5-1_1 c=1.5-6_1', blocks='''
        fill 120-123 132 133 143 146 148 149 158 160-163 170-173 180-183 190-193: a.04 @ 16x12 1,1=a.89-8B/a.8C-8E/a.8F-91 8,3=a.92-93/a.94-95 12,6=a.96-97/a.98-99 4,7=a.F2-F4/a.F5-F7/a.F8-FA _ a.2E-30 a.04 a.2E-30 a.04 a.2E-30 a.04 a.2E-30 a.04
        left 164 174: a.0C
        right: a.08
        ul: a.29
        ur: a.28
        top 13D 150-153: ^ a.2B-2D a.22 a.2B-2D a.22 a.2B-2D a.22 a.2B-2D a.22 ~ a.22
        bottom: a.1A
        ll: a.27
        lr: a.26
        in_ur: d.04
        in_ul: c.31
        in_ll: c.14
        in_lr: c.0F
        126: c.2C
        12E 136: c.33
        11F 128 129: c.32
        12F 138 139: c.33<
        '''.replace('d.04', 'c.31<')),
    # Beaches: Sparkling Waters
    'W_M_kaigan': dict(names=BEACH, sheets='a=1.3-1_1 b=1.3-3_1 s=1.2-1_1', blocks=BEACH_BLOCKS),
    # Under water
    'W_M_suichu': dict(names=dict(NAMES, in_ul='11A', in_ur='11B'), sheets='b=1.3-2_2', blocks='''
        fill: b.22 @ 16x12 2,1=b.5C-5D/b.5E-5F 10,3=b.73-74/b.75-76 6,7=b.60 13,9=b.5C-5D/b.5E-5F
        170: b.3E
        171: b.3F
        172: b.3D
        left 165 175: b.2B
        right 166 176: b.34
        ul: b.2A
        ur: b.33
        top 14A 134 135 141 143 157 158 160 161 173 174: b.26
        bottom 120 121 140 155: b.1C
        ll 145: b.38
        lr: b.45
        in_ul: b.3A
        in_ur: b.39
        in_ll: b.46
        in_lr: b.47
        138: b.2F
        148 13A: b.30
        139: b.3B
        149 13B: b.3C
        150: b.54
        151: b.40
        153-154 163-164 = coral[0-1,0] coral[0-1,1]
        '''),
    # Desert: Layer-Cake Desert
    'I_M_sabaku': dict(names=dict(NAMES, in_ur='11C', in_ul='11D', in_lr='11A', in_ll='11B', ll='119', lr='118'), sheets='a=1.2-1_1', blocks='''
        fill: a.05-08 / a.09-0C / a.0D-10 / a.11-14 @ 16x16 2,2=a.3E-3F/a.40-41 9,4=a.42 5,9=a.42 12,11=a.3E-3F/a.40-41
        left: a.01|04
        right: a.1E|21
        ul: a.00
        ur: a.1D
        top 138: a.15-18
        bottom: a.4C-4F
        ll: a.4B
        lr: a.51
        in_ur: a.34
        in_ul: a.33
        in_ll in_lr: a.05
        132: sand_steep[0,0]
        142: sand_steep[0,1]
        137: sand_steep[1,0]
        147: sand_steep[1,1]
        120-122 123-125 126-128 = rock3[0-2,0] rock3[0-2,1] rock3[0-2,2]
        139-13A 149-14A = rock2[0-1,0] rock2[0-1,1]
        129-12A = rock_tall[0,0] rock_tall[0,1]
        12B-12C = rock_wide[0-1,0]
        12D: rock1[0,0]
        150-152 153-155 156-158 = plates[0-2,0] plates[0-2,1] plates[0-2,2]
        133-134 = sand[0-1,0]
        135-136 = sand[2-3,0]
        143: sand[0,1]
        146: sand[3,1]
        160-162 170-172 180-182 = gate[0-2,0] gate[0-2,1] gate[0-2,2]
        '''),
    # Blue cliffs
    'I_M_kinoko': dict(names=NAMES, sheets='c=1.1-3_1 d=2.1-3_1 e=3.1-3_1', blocks=BLUE + '''
        352-353 362-363 = white[0-1,0] white[0-1,1]
        354-355 364-365 = blue[0-1,0] blue[0-1,1]
        356-357 366-367 = pink[0-1,0] pink[0-1,1]
        140-145 = cap[0-5,0]
        150-155 = cap[0-5,1]
        14C-14D 15C-15D = stem[4,1]+cap[0,0] cap[1,0] stem[4,1]+cap[0,1] cap[1,1]
        120: cap_low[0,0]
        121 123 350 351: cap_low[1,0]
        122: cap_low[2,0]
        130: cap_low_green[0,0]
        131 133 360 361: cap_low_green[1,0]
        132: cap_low_green[2,0]
        319-31A 317-318 = stem[0-1,0] stem[0-1,1]
        312-315 = stem[2-3,0] stem[2-3,1]
        310-311 = stem[4,0] stem[4,1]
        31B 31C-31D 31E-31F = tubes[0,0] tubes[1-2,0] tubes[3-4,0]
        '''),
    'I_M_kumo': dict(names=dict(NAMES, in_ul='11A', in_ur='11B', ll='119', lr='118'), sheets='c=1.1-3_1 d=2.1-3_1 e=3.1-3_1', blocks=BLUE + '        1D0-1D1 1E0-1E1 = wood[0-1,0] wood[0-1,1]\n'),
    # Cliffs: the porous ones of Meringue Clouds
    'W_M_kazangake2': dict(names=CLIFF, sheets='c=1.6-7_1 d=2.6-7_1', blocks='''
        fill 155 165: c.4B-4C c.61-63 / c.4D-4E c.64-66 / c.4F-50 c.67-69 / c.51-52 c.6A-6C / c.53-54 c.6D-6F
        top 145: c.49-4A c.5E-60
        bottom 175: c.55-56 c.70-72
        left: d.03 / d.06 / d.09 / d.0C / d.0F
        right: c.1D / c.20 / c.23 / c.26 / c.29
        ul 147 14E: d.00
        ur 148 14F: c.1A
        ll: d.12
        lr: c.2C
        in_ul in_ur in_ll in_lr: c.4B-4C c.61-63 / c.4D-4E c.64-66 / c.4F-50 c.67-69 / c.51-52 c.6A-6C / c.53-54 c.6D-6F
        142 143 152 153 141 151 144 154 139 149 14A 14C 14D: BACK
        12D: d.03! / d.06! / d.09! / d.0C! / d.0F!
        12E: c.1D! / c.20! / c.23! / c.26! / c.29!
        138: d.12!
        13A: c.2C!
        13B 13C 13D 13E 14B 159 15A 15C 15D: c.49-4A%c.4B-4C! c.5E-60%c.61-63!
        15E: c.4B!+d.03 / c.4B!+d.06 / c.4B!+d.09 / c.4B!+d.0C / c.4B!+d.0F
        15F: c.62!+c.1D / c.62!+c.20 / c.62!+c.23 / c.62!+c.26 / c.62!+c.29
        16E: c.4B!+d.12
        16F: c.62!+c.2C
        127 128 129 146 12C: c.4B-4C!+c.55-56 c.61-63!+c.70-72
        '''.replace('BACK', BACK)),
    # Volcanoes: Peach's Castle's surroundings
    'W_M_kazan': dict(names=NAMES, sheets='b=1.8-1_1', blocks=VOLCANO + CLIMB + '''
        120: b.26
        121: b.29
        122-123 = b.27-28
        '''),
    'I_M_koopa_heigen': dict(names=NAMES, sheets='b=1.8-1_1', tones=dict(b=PURPLE), blocks=VOLCANO + CLIMB.replace('steep', 'purple')
                             .replace('137 139', '137 13A').replace('138 13A', '138 139')),
    'W_M_yougan': dict(names=LAVA, sheets='b=1.8-1_1', blocks=VOLCANO),
    'W_M_yougantate': dict(names=LAVA, sheets='b=1.8-1_1', blocks=VOLCANO.replace('top 129', 'top 12D') + '''
        11E: lava_steep[0,0]
        12E: lava_steep[0,1]
        11F: lava_steep[1,0]
        12F: lava_steep[1,1]
        '''),
    'I_M_koopa_iwa': dict(names=LAVA, sheets='b=1.8-1_1', blocks=VOLCANO),
    # Ghost houses: the Swaying one
    'S_M_obakeyasiki': dict(sheets='a=1.4-20_1', blocks='''
        1C2: a.13-18 / a.1B-20 / a.23-28 / a.2B-30 / a.33-38 / a.3B-40
        1B2: a.0B-10
        1D2: a.43-48
        1C0 1B0: a.12 / a.1A / a.22 / a.2A / a.32 / a.3A
        1D4: a.19 / a.21 / a.29 / a.31 / a.39 / a.41
        1B1: a.0A
        1B3: a.11
        1D0: a.42
        1E4: a.49
        144: a.4A
        145: a.4B-4F
        154: a.51
        156: a.4B
        146: a.50
        147: a.00
        148 157 167: a.01-08
        149: a.09
        158-159 168-169 178-179 188-189 = posts[0-1,0] posts[0-1,1] posts[0-1,2] posts[0-1,3]
        164: a.53
        174: a.53%a.5B
        140 141 155 166 175 190: a.9F
        14A-14B 16A-16B = stairs[0-1,0] stairs[2-3,0]
        184-186 194-196 = stairs[4-6,0] stairs[7-9,0]
        '''),
    # Their gardens
    'S_M_obake_soto': dict(names=NAMES, sheets='a=1.4-20_2 b=2.4-20_2', tones=dict(a=(1, 1.25), b=(1, 1.25)), blocks='''
        fill: a.00 _ a.F3-F8
        left: a.09
        right: a.05
        ul: b.E8
        ur: b.EA
        top: a.ED-F2
        bottom: a.00
        ll: a.09
        lr: a.05
        in_ul: b.EE
        in_ur: b.EC
        in_ll in_lr: a.00
        350-357 358-35F 360-367 368-36F = house[0-7,0] house[0-7,1] house[0-7,2] house[0-7,3]
        300-307 308-30F 310-317 318-31F = house[0-7,4] house[0-7,5] house[0-7,6] house[0-7,7]
        320-327 328-32F 330-337 338-33F = house[0-7,8] house[0-7,9] house[0-7,10] house[0-7,11]
        '''),
    # The same grounds at other times
    'W_M_kaigan2': dict(names=BEACH, sheets='a=1.3-1_1 b=1.3-3_1 s=1.2-1_1', blocks=BEACH_BLOCKS),
    'W_M_kaigan3': dict(names=BEACH, sheets='a=1.3-1_1 b=1.3-3_1 s=1.2-1_1', blocks=BEACH_BLOCKS),
    'I_M_chika3': dict(names=dict(fill='130-135', left='136-139', ul='13A', ur='13B', right='13C-13F', top='140-143 15A', bottom='144-147', ll='148',
                                  lr='149', in_ul='14A', in_ur='14B', in_ll='14C', in_lr='14D'), sheets='e=1.1-1_3 f=1.1-2_2', blocks=CAVE + '''
        150: cave_steep[0,0]
        151: cave_steep[0,1]
        152: cave_steep[1,0]
        153: cave_steep[1,1]
        '''),
    'W_M_dokansoto': dict(sheets='', blocks='''
        110-113 = pyramid[0-3,0]
        104-105 108 109 10A 10C-10D = gold[0-1,0] gold[2,0] gold[3,0] gold[4,0] gold[5-6,0]
        '''),
    # Rooms made of red blocks, also of quarters of one; the arenas' ground
    'I_M_mame_bonus': dict(sheets='', blocks='''
        1C1-1CA 1CB 1CC 1CD-1CE 1CF = jewels[1-10,0] jewels[14,0] jewels[11,0] jewels[12-13,0] jewels[15,0]
        1D0-1D1 1D2-1D3 = jewels[0-1,1] jewels[0-1,2]
        1D4: jewels[2,1]
        '''),
    'W_M_kinokoA': dict(sheets='', blocks='100-102 110-112: jewels[3,1]'),
    'W_M_kinokoB': dict(sheets='', blocks='100-102 110-112: jewels[4,1]'),
    'W_M_kinokoC': dict(sheets='', blocks='100-102 110-112: jewels[5,1]'),
    'W_M_kinokoD': dict(sheets='', blocks='100-102 110-112: jewels[3,1]'),
}

# Tilesets that have another one's blocks at the same numbers
for _name, _of, _more in (
        ('I_M_setsugen2', 'I_M_setsugen', ''), ('I_M_yakata_boss', 'I_M_yakata', ''), ('I_M_yakata_nise', 'I_M_yakata', ''),
        ('I_M_koopa_boss', 'I_M_yakata', ''), ('I_M_sabaku_boss', 'I_M_toride', '        162: a.12\n'),
        ('I_M_toride_boss', 'I_M_toride', '''
        1C5-1C6 1D5-1D6 = ice2[0-1,0] ice2[0-1,1]
        1C9-1CA = ice_wide[0-1,0]
        1C8 1D8 = ice_tall[0,0] ice_tall[0,1]
        1C7: ice1[0,0]
        1C0-1C2 1D0 1E8 1E9: a.0E-0F
        1C3-1C4 1D3-1D4 1D1-1D2 = a.52-53 a.52-53 a.52-53
        1B0-1B1 = a.6F-70
        1E0 1E1: a.F7
        1E2 1E3: a.F8
        ''')):
    THEMES[_name] = dict(THEMES[_of], blocks=THEMES[_of]['blocks'] + _more)
for _name in ('I_M_yakata_boss', 'I_M_koopa_boss'):
    THEMES[_name]['blocks'] += '        160: girder[0,0]\n' + ('        170-172: girder[0,0]\n' if _name == 'I_M_koopa_boss' else '        16C 16D: ice_floor[1,0]\n')
THEMES['I_M_yakata']['blocks'] += '''
        174-176 184-186 177-179 187-189 = last_gate[0-2,0] last_gate[0-2,1] last_gate[0-2,2] last_gate[0-2,3]
        127: spikes_down[0,0]
        168: a.A7-AE / a.9F-A6
        190: stone[0,0]
        1A0: stone[1,0]
        191-192 1A1-1A2 = face[0-1,0] face[0-1,1]
        370-374 = d.A7-AB
        375 377: a.8B
        376 378: a.8B<
        385 387: a.8B
        386 388: a.8B<
        '''

# Lines that lifts and saws run along, with the balls at their ends: traced from the game's own
LINES = {'I_M_kumo': '300 304 305 307-30E 310-31F 341 343 344 346 348 349 351 356', 'I_M_setsugen': '304 305 310-31F 341 342 345 346 351 356',
         'I_M_toride': '342-345 351 356 361 366', 'I_M_yakata_nise': '340 341 344 345 351 356 358 359 361 366'}
