// ov008
#include "Ending/Script.hpp"

namespace End {

namespace Script {

// Short names, so that the text can be read.
enum {
    A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, q, r, s, t, u, v, w, x, y, z,
    AND = AMPERSAND,
    QUOTE = APOSTROPHE,
    _ = SPACE,
    END = TERMINATOR
};

extern const u8 s0[] = { S, t, a, f, f, _, C, r, e, d, i, t, s, END };
extern const u8 s1[] = { G, E, N, E, R, A, L, _, P, R, O, D, U, C, E, R, END };
extern const u8 s2[] = { T, a, k, a, s, h, i, _, T, e, z, u, k, a, END };
extern const u8 s3[] = { P, R, O, D, U, C, E, R, END };
extern const u8 s4[] = { H, i, r, o, y, u, k, i, _, K, i, m, u, r, a, END };
extern const u8 s5[] = { D, I, R, E, C, T, O, R, END };
extern const u8 s6[] = { S, h, i, g, e, y, u, k, i, _, A, s, u, k, e, END };
extern const u8 s7[] = { A, S, S, I, S, T, A, N, T, _, D, I, R, E, C, T, O, R, S, END };
extern const u8 s8[] = { M, a, s, a, h, i, r, o, _, I, m, a, i, z, u, m, i, END };
extern const u8 s9[] = { T, a, k, u, _, M, a, t, o, b, a, END };
extern const u8 s10[] = { M, A, P, _, AND, _, L, E, V, E, L, _, D, E, S, I, G, N, END };
extern const u8 s11[] = { M, a, s, a, t, a, k, a, _, T, a, k, e, m, o, t, o, END };
extern const u8 s12[] = { Y, a, s, u, h, i, s, a, _, Y, a, m, a, m, u, r, a, END };
extern const u8 s13[] = { M, A, P, _, AND, _, L, E, V, E, L, _, D, E, S, I, G, N, END };
extern const u8 s14[] = { K, o, s, o, n, o, _, O, k, i, n, a, END };
extern const u8 s15[] = { H, a, r, u, k, a, _, K, a, k, i, n, u, m, a, END };
extern const u8 s16[] = { S, h, i, n, y, a, _, H, i, r, a, t, a, k, e, END };
extern const u8 s17[] = { D, E, S, I, G, N, _, D, I, R, E, C, T, O, R, END };
extern const u8 s18[] = { M, a, s, a, n, a, o, _, A, r, i, m, o, t, o, END };
extern const u8 s19[] = { C, H, A, R, A, C, T, E, R, _, D, E, S, I, G, N, END };
extern const u8 s20[] = { D, a, i, s, u, k, e, _, K, a, g, e, y, a, m, a, END };
extern const u8 s21[] = { A, k, i, k, o, _, H, i, r, o, n, o, END };
extern const u8 s22[] = { H, i, r, o, h, i, t, o, _, S, h, i, n, o, d, a, END };
extern const u8 s23[] = { R, y, u, j, i, _, K, o, b, a, y, a, s, h, i, END };
extern const u8 s24[] = { F, I, E, L, D, _, D, E, S, I, G, N, END };
extern const u8 s25[] = { Y, a, s, u, y, o, _, I, w, a, w, a, k, i, END };
extern const u8 s26[] = { M, i, k, i, _, W, a, t, a, n, a, b, e, END };
extern const u8 s27[] = { W, O, R, L, D, _, M, A, P, _, D, E, S, I, G, N, END };
extern const u8 s28[] = { T, a, e, k, o, _, S, u, g, a, w, a, r, a, END };
extern const u8 s29[] = { H, i, r, o, t, a, k, e, _, O, t, s, u, b, o, END };
extern const u8 s30[] = { U, I, _, D, E, S, I, G, N, END };
extern const u8 s31[] = { H, i, d, e, k, a, z, u, _, O, t, a, END };
extern const u8 s32[] = { T, a, k, a, h, i, r, o, _, H, a, m, a, g, u, c, h, i, END };
extern const u8 s33[] = { E, F, F, E, C, T, S, _, D, E, S, I, G, N, END };
extern const u8 s34[] = { K, e, i, j, i, r, o, _, I, n, o, u, e, END };
extern const u8 s35[] = { M, o, t, o, a, k, i, _, F, u, k, u, d, a, END };
extern const u8 s36[] = { S, a, y, a, k, a, _, Y, a, n, o, END };
extern const u8 s37[] = { D, E, S, I, G, N, _, A, S, S, I, S, T, A, N, C, E, END };
extern const u8 s38[] = { M, a, r, i, k, o, _, S, a, n, e, f, u, j, i, END };
extern const u8 s39[] = { M, i, t, s, u, k, o, _, O, k, a, d, a, END };
extern const u8 s40[] = { M, a, s, a, a, k, i, _, I, s, h, i, k, a, w, a, END };
extern const u8 s41[] = { P, R, O, G, R, A, M, M, I, N, G, _, D, I, R, E, C, T, O, R, END };
extern const u8 s42[] = { T, o, s, h, i, h, i, k, o, _, N, a, k, a, g, o, END };
extern const u8 s43[] = { M, A, I, N, _, P, R, O, G, R, A, M, M, I, N, G, END };
extern const u8 s44[] = { N, o, b, u, h, i, k, o, _, S, a, d, a, m, o, t, o, END };
extern const u8 s45[] = { E, i, j, i, _, N, o, t, o, END };
extern const u8 s46[] = { P, L, A, Y, E, R, _, P, R, O, G, R, A, M, M, I, N, G, END };
extern const u8 s47[] = { S, a, t, o, r, u, _, T, a, k, a, h, a, t, a, END };
extern const u8 s48[] = { F, I, E, L, D, _, P, R, O, G, R, A, M, M, I, N, G, END };
extern const u8 s49[] = { K, i, y, o, s, h, i, _, K, o, d, a, END };
extern const u8 s50[] = { E, N, E, M, Y, _, P, R, O, G, R, A, M, M, I, N, G, END };
extern const u8 s51[] = { T, a, t, s, u, o, _, N, i, s, h, i, y, a, m, a, END };
extern const u8 s52[] = { H, i, s, a, s, h, i, _, O, k, a, d, a, END };
extern const u8 s53[] = { Y, a, s, u, n, a, r, i, _, S, o, e, j, i, m, a, END };
extern const u8 s54[] = { E, N, E, M, Y, _, P, R, O, G, R, A, M, M, I, N, G, END };
extern const u8 s55[] = { K, e, n, i, c, h, i, _, N, i, s, h, i, y, a, m, a, END };
extern const u8 s56[] = { K, e, i, j, i, _, T, a, k, a, h, a, s, h, i, END };
extern const u8 s57[] = { P, R, O, G, R, A, M, M, I, N, G, END };
extern const u8 s58[] = { M, a, s, a, r, u, _, N, i, i, END };
extern const u8 s59[] = { A, t, s, u, s, h, i, _, N, i, s, h, i, w, a, k, i, END };
extern const u8 s60[] = { M, a, s, a, r, o, _, S, a, k, a, k, i, b, a, r, a, END };
extern const u8 s61[] = { H, i, r, o, m, i, c, h, i, _, M, i, y, a, k, e, END };
extern const u8 s62[] = { P, R, O, G, R, A, M, M, I, N, G, END };
extern const u8 s63[] = { G, e, n, t, a, r, o, _, T, a, k, a, k, i, END };
extern const u8 s64[] = { N, o, r, i, h, i, s, a, _, A, s, h, i, d, a, END };
extern const u8 s65[] = { T, a, k, a, f, u, m, i, _, N, o, m, a, END };
extern const u8 s66[] = { S, Y, S, T, E, M, _, P, R, O, G, R, A, M, M, I, N, G, END };
extern const u8 s67[] = { K, e, n, z, o, _, H, a, y, a, k, a, w, a, END };
extern const u8 s68[] = { Y, o, s, h, i, t, a, k, a, _, T, a, k, e, s, h, i, t, a, END };
extern const u8 s69[] = { Y, u, i, c, h, i, _, Y, a, m, a, m, o, t, o, END };
extern const u8 s70[] = { Y, u, k, a, r, i, _, S, u, z, u, k, i, END };
extern const u8 s71[] = { S, O, U, N, D, _, D, I, R, E, C, T, O, R, END };
extern const u8 s72[] = { K, o, j, i, _, K, o, n, d, o, END };
extern const u8 s73[] = { M, U, S, I, C, END };
extern const u8 s74[] = { A, s, u, k, a, _, O, t, a, END };
extern const u8 s75[] = { H, a, j, i, m, e, _, W, a, k, a, i, END };
extern const u8 s76[] = { S, O, U, N, D, _, P, R, O, G, R, A, M, M, I, N, G, END };
extern const u8 s77[] = { T, a, i, j, u, _, S, u, z, u, k, i, END };
extern const u8 s78[] = { V, O, I, C, E, END };
extern const u8 s79[] = { C, h, a, r, l, e, s, _, M, a, r, t, i, n, e, t, END };
extern const u8 s80[] = { D, E, M, O, _, S, C, E, N, E, _, D, I, R, E, C, T, O, R, END };
extern const u8 s81[] = { S, h, i, g, e, f, u, m, i, _, H, i, n, o, END };
extern const u8 s82[] = { G, R, A, P, H, I, C, _, S, U, P, P, O, R, T, END };
extern const u8 s83[] = { Y, o, _, O, h, n, i, s, h, i, END };
extern const u8 s84[] = { K, a, n, a, e, _, K, o, b, a, t, a, END };
extern const u8 s85[] = { A, y, a, _, O, y, a, m, a, END };
extern const u8 s86[] = { T, s, u, y, o, s, h, i, _, W, a, t, a, n, a, b, e, END };
extern const u8 s87[] = { P, R, O, G, R, E, S, S, _, M, A, N, A, G, E, M, E, N, T, END };
extern const u8 s88[] = { K, e, i, z, o, _, K, a, t, o, END };
extern const u8 s89[] = { T, E, C, H, N, I, C, A, L, _, S, U, P, P, O, R, T, END };
extern const u8 s90[] = { H, i, r, o, n, o, b, u, _, K, a, k, u, i, END };
extern const u8 s91[] = { Y, o, s, h, i, t, o, _, Y, a, s, u, d, a, END };
extern const u8 s92[] = { D, E, B, U, G, END };
extern const u8 s93[] = { K, i, m, i, h, a, r, u, _, H, y, o, d, o, END };
extern const u8 s94[] = { N, O, A, _, P, r, o, d, u, c, t, _, T, e, s, t, i, n, g, END };
extern const u8 s95[] = { D, e, p, a, r, t, m, e, n, t, END };
extern const u8 s96[] = { S, U, P, E, R, _, M, A, R, I, O, _, C, L, U, B, END };
extern const u8 s97[] = { L, O, C, A, L, I, Z, A, T, I, O, N, _, M, A, N, A, G, E, M, E, N, T, END };
extern const u8 s98[] = { J, e, f, f, _, M, i, l, l, e, r, END };
extern const u8 s99[] = { L, e, s, l, i, e, _, S, w, a, n, END };
extern const u8 s100[] = { B, i, l, l, _, T, r, i, n, e, n, END };
extern const u8 s101[] = { N, a, t, e, _, B, i, h, l, d, o, r, f, f, END };
extern const u8 s102[] = { N, O, R, T, H, _, A, M, E, R, I, C, A, N, END };
extern const u8 s103[] = { L, O, C, A, L, I, Z, A, T, I, O, N, END };
extern const u8 s104[] = { R, i, c, h, _, A, m, t, o, w, e, r, END };
extern const u8 s105[] = { T, i, m, _, O, QUOTE, L, e, a, r, y, END };
extern const u8 s106[] = { S, P, E, C, I, A, L, _, T, H, A, N, K, S, END };
extern const u8 s107[] = { S, R, D, END };
extern const u8 s108[] = { E, m, i, _, T, o, m, i, t, a, END };
extern const u8 s109[] = { T, a, k, a, k, o, _, I, s, h, i, i, END };
extern const u8 s110[] = { S, U, P, E, R, V, I, S, O, R, END };
extern const u8 s111[] = { S, h, i, g, e, r, u, _, M, i, y, a, m, o, t, o, END };
extern const u8 s112[] = { E, X, E, C, U, T, I, V, E, _, P, R, O, D, U, C, E, R, END };
extern const u8 s113[] = { S, a, t, o, r, u, _, I, w, a, t, a, END };

}

const ScriptEntry script[115] = {
    { Script::s0, 0, 88, ScriptEntry::RED, false },
    { Script::s1, 1, 76, ScriptEntry::RED, false },
    { Script::s2, 1, 100, ScriptEntry::BLUE, false },
    { Script::s3, 2, 76, ScriptEntry::RED, false },
    { Script::s4, 2, 100, ScriptEntry::BLUE, false },
    { Script::s5, 3, 76, ScriptEntry::RED, false },
    { Script::s6, 3, 100, ScriptEntry::BLUE, false },
    { Script::s7, 4, 64, ScriptEntry::RED, false },
    { Script::s8, 4, 88, ScriptEntry::BLUE, false },
    { Script::s9, 4, 112, ScriptEntry::BLUE, false },
    { Script::s10, 5, 64, ScriptEntry::RED, true },
    { Script::s11, 5, 88, ScriptEntry::BLUE, false },
    { Script::s12, 5, 112, ScriptEntry::BLUE, false },
    { Script::s13, 6, 64, ScriptEntry::RED, false },
    { Script::s14, 6, 88, ScriptEntry::BLUE, false },
    { Script::s15, 6, 112, ScriptEntry::BLUE, false },
    { Script::s16, 6, 136, ScriptEntry::BLUE, false },
    { Script::s17, 7, 76, ScriptEntry::RED, false },
    { Script::s18, 7, 100, ScriptEntry::BLUE, false },
    { Script::s19, 8, 40, ScriptEntry::RED, false },
    { Script::s20, 8, 64, ScriptEntry::BLUE, false },
    { Script::s21, 8, 88, ScriptEntry::BLUE, false },
    { Script::s22, 8, 112, ScriptEntry::BLUE, false },
    { Script::s23, 8, 136, ScriptEntry::BLUE, false },
    { Script::s24, 9, 64, ScriptEntry::RED, false },
    { Script::s25, 9, 88, ScriptEntry::BLUE, false },
    { Script::s26, 9, 112, ScriptEntry::BLUE, false },
    { Script::s27, 10, 64, ScriptEntry::RED, false },
    { Script::s28, 10, 88, ScriptEntry::BLUE, false },
    { Script::s29, 10, 112, ScriptEntry::BLUE, false },
    { Script::s30, 11, 64, ScriptEntry::RED, false },
    { Script::s31, 11, 88, ScriptEntry::BLUE, false },
    { Script::s32, 11, 112, ScriptEntry::BLUE, false },
    { Script::s33, 12, 52, ScriptEntry::RED, false },
    { Script::s34, 12, 76, ScriptEntry::BLUE, false },
    { Script::s35, 12, 100, ScriptEntry::BLUE, false },
    { Script::s36, 12, 124, ScriptEntry::BLUE, false },
    { Script::s37, 13, 52, ScriptEntry::RED, false },
    { Script::s38, 13, 76, ScriptEntry::BLUE, false },
    { Script::s39, 13, 100, ScriptEntry::BLUE, false },
    { Script::s40, 13, 124, ScriptEntry::BLUE, false },
    { Script::s41, 14, 76, ScriptEntry::RED, false },
    { Script::s42, 14, 100, ScriptEntry::BLUE, false },
    { Script::s43, 15, 64, ScriptEntry::RED, false },
    { Script::s44, 15, 88, ScriptEntry::BLUE, false },
    { Script::s45, 15, 112, ScriptEntry::BLUE, false },
    { Script::s46, 16, 76, ScriptEntry::RED, false },
    { Script::s47, 16, 100, ScriptEntry::BLUE, false },
    { Script::s48, 17, 76, ScriptEntry::RED, false },
    { Script::s49, 17, 100, ScriptEntry::BLUE, false },
    { Script::s50, 18, 52, ScriptEntry::RED, true },
    { Script::s51, 18, 76, ScriptEntry::BLUE, false },
    { Script::s52, 18, 100, ScriptEntry::BLUE, false },
    { Script::s53, 18, 124, ScriptEntry::BLUE, false },
    { Script::s54, 19, 52, ScriptEntry::RED, false },
    { Script::s55, 19, 76, ScriptEntry::BLUE, false },
    { Script::s56, 19, 100, ScriptEntry::BLUE, false },
    { Script::s57, 20, 40, ScriptEntry::RED, true },
    { Script::s58, 20, 64, ScriptEntry::BLUE, false },
    { Script::s59, 20, 88, ScriptEntry::BLUE, false },
    { Script::s60, 20, 112, ScriptEntry::BLUE, false },
    { Script::s61, 20, 136, ScriptEntry::BLUE, false },
    { Script::s62, 21, 40, ScriptEntry::RED, false },
    { Script::s63, 21, 64, ScriptEntry::BLUE, false },
    { Script::s64, 21, 88, ScriptEntry::BLUE, false },
    { Script::s65, 21, 112, ScriptEntry::BLUE, false },
    { Script::s66, 22, 40, ScriptEntry::RED, false },
    { Script::s67, 22, 64, ScriptEntry::BLUE, false },
    { Script::s68, 22, 88, ScriptEntry::BLUE, false },
    { Script::s69, 22, 112, ScriptEntry::BLUE, false },
    { Script::s70, 22, 136, ScriptEntry::BLUE, false },
    { Script::s71, 23, 76, ScriptEntry::RED, false },
    { Script::s72, 23, 100, ScriptEntry::BLUE, false },
    { Script::s73, 24, 64, ScriptEntry::RED, false },
    { Script::s74, 24, 88, ScriptEntry::BLUE, false },
    { Script::s75, 24, 112, ScriptEntry::BLUE, false },
    { Script::s76, 25, 76, ScriptEntry::RED, false },
    { Script::s77, 25, 100, ScriptEntry::BLUE, false },
    { Script::s78, 26, 76, ScriptEntry::RED, false },
    { Script::s79, 26, 100, ScriptEntry::BLUE, false },
    { Script::s80, 27, 76, ScriptEntry::RED, false },
    { Script::s81, 27, 100, ScriptEntry::BLUE, false },
    { Script::s82, 28, 40, ScriptEntry::RED, false },
    { Script::s83, 28, 64, ScriptEntry::BLUE, false },
    { Script::s84, 28, 88, ScriptEntry::BLUE, false },
    { Script::s85, 28, 112, ScriptEntry::BLUE, false },
    { Script::s86, 28, 136, ScriptEntry::BLUE, false },
    { Script::s87, 29, 76, ScriptEntry::RED, false },
    { Script::s88, 29, 100, ScriptEntry::BLUE, false },
    { Script::s89, 30, 64, ScriptEntry::RED, false },
    { Script::s90, 30, 88, ScriptEntry::BLUE, false },
    { Script::s91, 30, 112, ScriptEntry::BLUE, false },
    { Script::s92, 31, 44, ScriptEntry::RED, false },
    { Script::s93, 31, 68, ScriptEntry::BLUE, false },
    { Script::s94, 31, 92, ScriptEntry::BLUE, false },
    { Script::s95, 31, 108, ScriptEntry::BLUE, false },
    { Script::s96, 31, 132, ScriptEntry::BLUE, false },
    { Script::s97, 32, 40, ScriptEntry::RED, false },
    { Script::s98, 32, 64, ScriptEntry::BLUE, false },
    { Script::s99, 32, 88, ScriptEntry::BLUE, false },
    { Script::s100, 32, 112, ScriptEntry::BLUE, false },
    { Script::s101, 32, 136, ScriptEntry::BLUE, false },
    { Script::s102, 33, 56, ScriptEntry::RED, false },
    { Script::s103, 33, 72, ScriptEntry::RED, false },
    { Script::s104, 33, 96, ScriptEntry::BLUE, false },
    { Script::s105, 33, 120, ScriptEntry::BLUE, false },
    { Script::s106, 34, 52, ScriptEntry::RED, false },
    { Script::s107, 34, 76, ScriptEntry::BLUE, false },
    { Script::s108, 34, 100, ScriptEntry::BLUE, false },
    { Script::s109, 34, 124, ScriptEntry::BLUE, false },
    { Script::s110, 35, 76, ScriptEntry::RED, false },
    { Script::s111, 35, 100, ScriptEntry::BLUE, false },
    { Script::s112, 36, 76, ScriptEntry::RED, false },
    { Script::s113, 36, 100, ScriptEntry::BLUE, false },
    { NULL, 0, 0, 0, false }
};

}
