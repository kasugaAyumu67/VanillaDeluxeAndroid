#include "Entity/List.hpp"

bool LinkedList::prepend(ProcessNode* node)
{
    if (node == NULL)
        return false;
    if (first != NULL) {
        first->previous = node;
        node->next = first;
    } else
        last = node;
    first = node;
    return true;
}

bool LinkedList::append(ProcessNode* node)
{
    if (node == NULL)
        return false;
    if (last != NULL) {
        last->next = node;
        node->previous = last;
    } else
        first = node;
    last = node;
    return true;
}

bool LinkedList::remove(ProcessNode* node)
{
    if (node == NULL)
        return false;
    if (node->previous != NULL)
        node->previous->next = node->next;
    else if (node == first)
        first = node->next;
    if (node->next != NULL)
        node->next->previous = node->previous;
    else if (node == last)
        last = node->previous;
    node->previous = NULL;
    node->next = NULL;
    return true;
}

bool LinkedList::insert(ProcessNode* node, ProcessNode* previous)
{
    if (previous == NULL)
        return prepend(node);
    if (node == NULL)
        return false;
    node->next = previous->next;
    node->previous = previous;
    previous->next = node;
    if (node->next != NULL)
        node->next->previous = node;
    else
        last = node;
    return true;
}

SceneNode* SceneNode::getParentNext()
{
    if (next != NULL)
        return next;
    for (SceneNode* node = parent; node != NULL; node = node->parent)
        if (node->next != NULL)
            return node->next;
    return NULL;
}

SceneNode* SceneNode::getNext()
{
    SceneNode* node = firstChild;
    if (node == NULL)
        node = getParentNext();
    return node;
}

bool SceneGraph::removeChild(SceneNode* node)
{
    if (node == NULL)
        return false;
    if (node->firstChild != NULL)
        return false;
    if (node->previous != NULL)
        node->previous->next = node->next;
    else if (node->parent != NULL)
        node->parent->firstChild = node->next;
    else
        root = NULL;
    if (node->next != NULL)
        node->next->previous = node->previous;
    node->previous = NULL;
    node->next = NULL;
    node->parent = NULL;
    return true;
}

bool SceneGraph::addChild(SceneNode* node, SceneNode* parent)
{
    if (node == NULL)
        return false;
    if (parent != NULL) {
        node->parent = parent;
        SceneNode* child = parent->firstChild;
        if (child == NULL)
            parent->firstChild = node;
        else {
            while (child->next != NULL)
                child = child->next;
            child->next = node;
            node->previous = child;
        }
    } else {
        if (root != NULL)
            return false;
        root = node;
    }
    return true;
}

void SceneNode::reset()
{
    parent = NULL;
    firstChild = NULL;
    previous = NULL;
    next = NULL;
}

SceneNode::SceneNode()
{
    reset();
}
