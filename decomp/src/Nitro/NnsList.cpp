#include "Nitro/FndInternal.hpp"

static inline NNSFndLink* getLink(const NNSFndList* list, const void* object)
{
    return (NNSFndLink*)((u8*)object + list->offset);
}

extern "C" {

void* NNS_FndGetPrevListObject(const NNSFndList* list, const void* object)
{
    return object == NULL ? list->tail : getLink(list, object)->prev;
}

void* NNS_FndGetNextListObject(const NNSFndList* list, const void* object)
{
    return object == NULL ? list->head : getLink(list, object)->next;
}

void NNS_FndRemoveListObject(NNSFndList* list, void* object)
{
    NNSFndLink* link = getLink(list, object);
    if (link->prev == NULL)
        list->head = link->next;
    else
        getLink(list, link->prev)->next = link->next;
    if (link->next == NULL)
        list->tail = link->prev;
    else
        getLink(list, link->next)->prev = link->prev;
    link->prev = NULL;
    link->next = NULL;
    list->count--;
}

void NNS_FndInsertListObject(NNSFndList* list, void* target, void* object)
{
    if (target == NULL) {
        NNS_FndAppendListObject(list, object);
    } else if (target == list->head) {
        NNS_FndPrependListObject(list, object);
    } else {
        void* previous = getLink(list, target)->prev;
        NNSFndLink* link = getLink(list, object);
        link->prev = previous;
        link->next = target;
        getLink(list, previous)->next = object;
        getLink(list, target)->prev = object;
        list->count++;
    }
}

void NNS_FndPrependListObject(NNSFndList* list, void* object)
{
    if (list->head == NULL) {
        NNSi_FndSetFirstObject(list, object);
        return;
    }
    NNSFndLink* link = getLink(list, object);
    link->prev = NULL;
    link->next = list->head;
    getLink(list, list->head)->prev = object;
    list->head = object;
    list->count++;
}

void NNS_FndAppendListObject(NNSFndList* list, void* object)
{
    if (list->head == NULL) {
        NNSi_FndSetFirstObject(list, object);
        return;
    }
    NNSFndLink* link = getLink(list, object);
    link->prev = list->tail;
    link->next = NULL;
    getLink(list, list->tail)->next = object;
    list->tail = object;
    list->count++;
}

void NNSi_FndSetFirstObject(NNSFndList* list, void* object)
{
    NNSFndLink* link = getLink(list, object);
    link->next = NULL;
    link->prev = NULL;
    list->head = object;
    list->tail = object;
    list->count++;
}

void NNS_FndInitList(NNSFndList* list, u16 offset)
{
    list->head = NULL;
    list->tail = NULL;
    list->count = 0;
    list->offset = offset;
}

}
