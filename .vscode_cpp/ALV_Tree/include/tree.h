#pragma once
#include<stdbool.h>
typedef int Item;
typedef struct trnode
{
    int height;
    struct trnode* left;
    struct trnode* right;
    Item item;
}Trnode;
typedef struct tree
{
    Trnode* root;
    Trnode* num;
}Tree;
bool IsEmpty(Tree* ptree);
void AddItem(Tree* ptree,const Item* item);
void moveTrnode(Trnode* trnode,Trnode* mtrnode);
int compareItem(Tree* trnode,const Item* item);
void seekPlace(Tree* ptree,Trnode* trnode,const Item* item);
void DeleteItem(Tree* ptree,const Item* item);
