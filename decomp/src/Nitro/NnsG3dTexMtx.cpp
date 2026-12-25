#include "Nitro/G3dInternal.hpp"

// The matrices of textures that are scaled, turned and moved, the way 3ds Max and Softimage XSI mean it. The engine wants
// texture coordinates in 1/16 texels.

typedef void (*TexMtxFunc)(MtxFx44* m, const NNSG3dMatAnmResult* result);

// A function's name has the letters of what isn't there: S scale, R rotation, T translation.
extern "C" {
void texmtxCalc_flagTRS_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalc_flagTR_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalc_flagTS_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalc_flagT_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalc_flagRS_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalc_flagR_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalc_flagS_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalc_flag_(MtxFx44* m, const NNSG3dMatAnmResult* result);

void texmtxCalcXsi_flagTRS_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalcXsi_flagTR_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalcXsi_flagTS_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalcXsi_flagT_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalcXsi_flagRS_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalcXsi_flagR_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalcXsi_flagS_(MtxFx44* m, const NNSG3dMatAnmResult* result);
void texmtxCalcXsi_flag_(MtxFx44* m, const NNSG3dMatAnmResult* result);

// By the lowest bits of NNSG3dMatAnmResult::flag.
TexMtxFunc texmtxCalcFuncs_[8] = {
    texmtxCalc_flag_, texmtxCalc_flagS_, texmtxCalc_flagR_, texmtxCalc_flagRS_,
    texmtxCalc_flagT_, texmtxCalc_flagTS_, texmtxCalc_flagTR_, texmtxCalc_flagTRS_,
};
TexMtxFunc texmtxCalcXsiFuncs_[8] = {
    texmtxCalcXsi_flag_, texmtxCalcXsi_flagS_, texmtxCalcXsi_flagR_, texmtxCalcXsi_flagRS_,
    texmtxCalcXsi_flagT_, texmtxCalcXsi_flagTS_, texmtxCalcXsi_flagTR_, texmtxCalcXsi_flagTRS_,
};
}

#define FUNC_INDEX(flag) ((flag) & (NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SCALE_ONE | \
                                    NNS_G3D_MATANM_RESULTFLAG_TEXMTX_ROT_ZERO | \
                                    NNS_G3D_MATANM_RESULTFLAG_TEXMTX_TRANS_ZERO))

// ---------------------------------------------------------------- what both have

struct TexMtxParameters {               // for the geometry engine
    u32 textureMode;
    MtxFx44 m;
    u32 positionMode;
};

static inline u32 texMtxCommand(const NNSG3dMatAnmResult* result)
{
    return result->flag & NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SET
               ? G3OP_PACK(G3OP_MTX_MODE, G3OP_MTX_LOAD_4x4, G3OP_MTX_MODE, G3OP_NOP)
               : G3OP_PACK(G3OP_MTX_MODE, G3OP_MTX_MULT_4x4, G3OP_MTX_MODE, G3OP_NOP);
}

// All but what the functions above write.
static inline void prepareTexMtx(TexMtxParameters& parameters)
{
    MtxFx44& m = parameters.m;
    parameters.textureMode = GX_MTXMODE_TEXTURE;
    parameters.positionMode = GX_MTXMODE_POSITION_VECTOR;
    m.m[0][2] = m.m[0][3] = 0;
    m.m[1][2] = m.m[1][3] = 0;
    m.m[2][0] = m.m[2][1] = m.m[2][2] = m.m[2][3] = 0;
    m.m[3][2] = 0;
    m.m[3][3] = FX32(1);
}

// For a texture of another size than the one the material was made for.
static inline void adjustTexMtx(MtxFx44& m, const NNSG3dMatAnmResult* result)
{
    if (result->magW != FX32(1)) {
        m.m[0][0] = FX_MulDown(result->magW, m.m[0][0]);
        m.m[0][1] = FX_MulDown(result->magW, m.m[0][1]);
        m.m[3][0] = FX_MulDown(result->magW, m.m[3][0]);
    }
    if (result->magH != FX32(1)) {
        m.m[1][0] = FX_MulDown(result->magH, m.m[1][0]);
        m.m[1][1] = FX_MulDown(result->magH, m.m[1][1]);
        m.m[3][1] = FX_MulDown(result->magH, m.m[3][1]);
    }
}

struct TexTurn {                        // the sine and the cosine with the scales of both directions
    fx32 cosS;
    fx32 sinS;
    fx32 cosT;
    fx32 sinT;
};

static inline TexTurn turnWithScale(const NNSG3dMatAnmResult* result)
{
    TexTurn turn;
    turn.cosS = FX_MulDown(result->scaleS, result->cosR);
    turn.sinS = FX_MulDown(result->scaleS, result->sinR);
    turn.cosT = FX_MulDown(result->scaleT, result->cosR);
    turn.sinT = FX_MulDown(result->scaleT, result->sinR);
    return turn;
}

static inline TexTurn turnAlone(const NNSG3dMatAnmResult* result)
{
    TexTurn turn = { result->cosR, result->sinR, result->cosR, result->sinR };
    return turn;
}

// It turns in a square; a texture may be wider than high.
static inline void setTurn(MtxFx44* m, const NNSG3dMatAnmResult* result, const TexTurn& turn)
{
    fx32 width = FX32(result->origWidth);
    fx32 height = FX32(result->origHeight);
    m->m[0][0] = turn.cosS;
    m->m[1][1] = turn.cosT;
    FX_DivAsync(height, width);
    m->m[0][1] = turn.sinT * FX_GetDivResult() >> 12;
    FX_DivAsync(width, height);
    m->m[1][0] = -turn.sinS * FX_GetDivResult() >> 12;
}

static inline void setScale(MtxFx44* m, fx32 scaleS, fx32 scaleT)
{
    m->m[0][0] = scaleS;
    m->m[0][1] = 0;
    m->m[1][0] = 0;
    m->m[1][1] = scaleT;
}

// ---------------------------------------------------------------- 3ds Max: around the middle of the texture

#define HALF_IN_16THS(size) (FX32(size) * 8)
#define TO_16THS(product) ((fx32)((product) >> 8))      // of a product with 24 binary places

// x and y: where the middle comes to, in texels.
static inline void moveTurned(MtxFx44* m, const NNSG3dMatAnmResult* result, const TexTurn& turn, fx32 x, fx32 y)
{
    m->m[3][0] = TO_16THS((fx64)turn.cosS * x - (fx64)turn.sinS * y) + HALF_IN_16THS(result->origWidth);
    m->m[3][1] = TO_16THS((fx64)turn.cosT * y + (fx64)turn.sinT * x) + HALF_IN_16THS(result->origHeight);
}

static inline fx32 middleX(const NNSG3dMatAnmResult* result) { return -FX32(result->origWidth) / 2; }
static inline fx32 middleY(const NNSG3dMatAnmResult* result) { return -FX32(result->origHeight) / 2; }
static inline fx32 movedX(const NNSG3dMatAnmResult* result) { return middleX(result) - result->transS * result->origWidth; }
static inline fx32 movedY(const NNSG3dMatAnmResult* result) { return middleY(result) + result->transT * result->origHeight; }

extern "C" {
void NNSi_G3dSendTexSRT3dsMax(NNSG3dMatAnmResult* result)
{
    TexMtxParameters parameters;
    prepareTexMtx(parameters);
    texmtxCalcFuncs_[FUNC_INDEX(result->flag)](&parameters.m, result);
    adjustTexMtx(parameters.m, result);
    NNS_G3dGeBufferOP_N(texMtxCommand(result), (const u32*)&parameters, sizeof(parameters) / 4);
}

void texmtxCalc_flagTRS_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    setScale(m, FX32(1), FX32(1));
    m->m[3][0] = 0;
    m->m[3][1] = 0;
}

void texmtxCalc_flagTR_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    setScale(m, result->scaleS, result->scaleT);
    m->m[3][0] = (FX32(1) - result->scaleS) * result->origWidth * 8;
    m->m[3][1] = (FX32(1) - result->scaleT) * result->origHeight * 8;
}

void texmtxCalc_flagTS_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    TexTurn turn = turnAlone(result);
    setTurn(m, result, turn);
    moveTurned(m, result, turn, middleX(result), middleY(result));
}

void texmtxCalc_flagT_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    TexTurn turn = turnWithScale(result);
    setTurn(m, result, turn);
    moveTurned(m, result, turn, middleX(result), middleY(result));
}

void texmtxCalc_flagRS_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    setScale(m, FX32(1), FX32(1));
    m->m[3][0] = -result->transS * result->origWidth * 16;
    m->m[3][1] = result->transT * result->origHeight * 16;
}

void texmtxCalc_flagR_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    setScale(m, result->scaleS, result->scaleT);
    m->m[3][0] = TO_16THS((fx64)result->scaleS * movedX(result)) + HALF_IN_16THS(result->origWidth);
    m->m[3][1] = TO_16THS((fx64)result->scaleT * movedY(result)) + HALF_IN_16THS(result->origHeight);
}

void texmtxCalc_flagS_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    TexTurn turn = turnAlone(result);
    setTurn(m, result, turn);
    moveTurned(m, result, turn, movedX(result), movedY(result));
}

void texmtxCalc_flag_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    TexTurn turn = turnWithScale(result);
    setTurn(m, result, turn);
    moveTurned(m, result, turn, movedX(result), movedY(result));
}
}

// ---------------------------------------------------------------- Softimage XSI: around the lower left corner

// s and t: how far, in textures; t goes up.
static inline void setMove(MtxFx44* m, const NNSG3dMatAnmResult* result, fx32 s, fx32 t)
{
    m->m[3][0] = result->origWidth * s * 16;
    m->m[3][1] = -result->origHeight * t * 16;
}

// The translation, turned.
static inline fx64 turnedTransS(const NNSG3dMatAnmResult* result)
{
    return ((fx64)result->transT * result->sinR + (fx64)result->transS * result->cosR) >> 12;
}

static inline fx64 turnedTransT(const NNSG3dMatAnmResult* result)
{
    return ((fx64)result->transS * result->sinR - (fx64)result->transT * result->cosR) >> 12;
}

extern "C" {
void NNSi_G3dSendTexSRTXsi(NNSG3dMatAnmResult* result)
{
    TexMtxParameters parameters;
    prepareTexMtx(parameters);
    if (result->flag & NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SCALE_ONE)
        result->scaleS = result->scaleT = FX32(1);
    if (result->flag & NNS_G3D_MATANM_RESULTFLAG_TEXMTX_ROT_ZERO) {
        result->cosR = FX16(1);
        result->sinR = 0;
    }
    if (result->flag & NNS_G3D_MATANM_RESULTFLAG_TEXMTX_TRANS_ZERO)
        result->transS = result->transT = 0;
    texmtxCalcXsiFuncs_[FUNC_INDEX(result->flag)](&parameters.m, result);
    adjustTexMtx(parameters.m, result);
    NNS_G3dGeBufferOP_N(texMtxCommand(result), (const u32*)&parameters, sizeof(parameters) / 4);
}

void texmtxCalcXsi_flagTRS_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    setScale(m, FX32(1), FX32(1));
    m->m[3][0] = 0;
    m->m[3][1] = 0;
}

void texmtxCalcXsi_flagTR_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    setScale(m, result->scaleS, result->scaleT);
    setMove(m, result, 0, result->scaleT - FX32(1));
}

void texmtxCalcXsi_flagTS_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    setTurn(m, result, turnAlone(result));
    setMove(m, result, result->sinR, result->cosR - FX32(1));
}

void texmtxCalcXsi_flagT_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    TexTurn turn = turnWithScale(result);
    setTurn(m, result, turn);
    setMove(m, result, turn.sinS, turn.cosT - FX32(1));
}

void texmtxCalcXsi_flagRS_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    setScale(m, FX32(1), FX32(1));
    setMove(m, result, -result->transS, -result->transT);
}

void texmtxCalcXsi_flagR_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    setScale(m, result->scaleS, result->scaleT);
    setMove(m, result, -FX_MulDown(result->transS, result->scaleS),
            result->scaleT + FX_MulDown(-result->transT, result->scaleT) - FX32(1));
}

void texmtxCalcXsi_flagS_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    setTurn(m, result, turnAlone(result));
    setMove(m, result, result->sinR - (fx32)turnedTransS(result), result->cosR + (fx32)turnedTransT(result) - FX32(1));
}

void texmtxCalcXsi_flag_(MtxFx44* m, const NNSG3dMatAnmResult* result)
{
    TexTurn turn = turnWithScale(result);
    setTurn(m, result, turn);
    setMove(m, result, turn.sinS - (fx32)(turnedTransS(result) * result->scaleS >> 12),
            turn.cosT + (fx32)(turnedTransT(result) * result->scaleT >> 12) - FX32(1));
}
}
