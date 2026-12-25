#include "Nitro/SplInternal.hpp"

u32 SPLi_RandomSeed;

SPLNode* SPLi_Remove(SPLList* list, SPLNode* node)
{
    if (node->next == NULL) {
        if (list->first == node) {
            list->first = NULL;
            list->last = NULL;
        } else {
            node->prev->next = NULL;
            list->last = list->last->prev;
        }
    } else if (list->first == node) {
        list->first = node->next;
        list->first->prev = NULL;
    } else {
        node->next->prev = node->prev;
        node->prev->next = node->next;
    }
    list->count--;
    return node;
}

SPLNode* SPLi_PopFront(SPLList* list)
{
    SPLNode* node = NULL;
    if (list->first != NULL) {
        node = list->first;
        list->first = node->next;
        if (list->first != NULL) {
            node->next->prev = NULL;
        } else {
            list->first = NULL;
            list->last = NULL;
        }
        list->count--;
    }
    return node;
}

void SPLi_PushFront(SPLList* list, SPLNode* node)
{
    if (list->first == NULL) {
        list->first = node;
        list->last = node;
        node->next = node->prev = NULL;
    } else {
        node->next = list->first;
        node->prev = NULL;
        list->first->prev = node;
        list->first = node;
    }
    list->count++;
}

void SPLi_RandomDirectionXY(VecFx32* out)
{
    out->x = (s32)SPLi_Random() >> 8;
    out->y = (s32)SPLi_Random() >> 8;
    out->z = 0;
    VEC_Normalize(out, out);
}

void SPLi_RandomDirection(VecFx32* out)
{
    out->x = (s32)SPLi_Random() >> 8;
    out->y = (s32)SPLi_Random() >> 8;
    out->z = (s32)SPLi_Random() >> 8;
    VEC_Normalize(out, out);
}
