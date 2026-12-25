#include "Nitro/Cp.hpp"

void CP_RestoreContext(const CPContext* context)
{
    REG_DIV_NUMER = context->numerator[0];
    REG_DIV_NUMER_H = context->numerator[1];
    REG_DIV_DENOM_L = context->denominator[0];
    REG_DIV_DENOM_H = context->denominator[1];
    REG_DIVCNT = context->divMode;
    REG_SQRT_PARAM_L = context->sqrtParameter[0];
    REG_SQRT_PARAM_H = context->sqrtParameter[1];
    REG_SQRTCNT = context->sqrtMode;
}

void CP_SaveContext(CPContext* context)
{
    context->numerator[0] = REG_DIV_NUMER;
    context->numerator[1] = REG_DIV_NUMER_H;
    context->denominator[0] = REG_DIV_DENOM_L;
    context->denominator[1] = REG_DIV_DENOM_H;
    context->divMode = REG_DIVCNT & CP_DIV_MODE_MASK;
    context->sqrtParameter[0] = REG_SQRT_PARAM_L;
    context->sqrtParameter[1] = REG_SQRT_PARAM_H;
    context->sqrtMode = REG_SQRTCNT & CP_SQRT_MODE_MASK;
}
