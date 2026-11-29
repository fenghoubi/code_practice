#include<stdbool.h>
#include<stdlib.h>
#include"tree.h"
bool IsEmpty(Tree* ptree)
{
    if(!ptree || !ptree->root)
        return false;
    return true;
}
static Trnode* copyItem(const Item* item)
{
    if(!item)
        return NULL;
    Trnode* temp = (Trnode*)calloc(1,sizeof(Trnode));
    temp->item = *item;
    return temp;
}
static int height(Trnode* trnode)
{
    if(!trnode)
        return -1;
    return trnode->height;
}
static Trnode* rotationRight(Trnode** trnode)
{
    Trnode* k = (*trnode)->left;
    (*trnode)->left = k->right;
    k->right = *trnode;
    int l1 = height((*trnode)->left);
    int l2 = height((*trnode)->right);
    (*trnode)->height = (l1>l2)?l1+1:l2+1;
    *trnode = k;
    int n1 = height(k->left);
    int n2 = height(k->right);
    k->height = (n1>n2)?n1+1:n2+1;
    return *trnode;
}
static Trnode* rotationLeft(Trnode** trnode)
{
    Trnode* k = (*trnode)->right;
    (*trnode)->right = k->left;
    k->left = *trnode;
        int l1 = height((*trnode)->left);
    int l2 = height((*trnode)->right);
    (*trnode)->height = (l1>l2)?l1+1:l2+1;
    *trnode = k;
    int n1 = height(k->left);
    int n2 = height(k->right);
    k->height = (n1>n2)?n1+1:n2+1;
    return *trnode;
}
static Trnode* rotationDoubleLR(Trnode** trnode)
{
    rotationLeft(&(*trnode)->right);
    return rotationRight(trnode);
}
static Trnode* rotationDoubleRL(Trnode** trnode)
{
    rotationRight(&(*trnode)->left);   
    return rotationLeft(trnode);
}
static int cauculate(Trnode* trnode)
{
    if(!trnode)
        return 0;
    return height(trnode->left)-height(trnode->right);
}
static int compare(const Item* a,const Item* b)
{
    if(a>b)
        return 1;
    else if(a<b)
        return -1;
    else
        return 0;


}
static Trnode* getBalance(Trnode** trnode)
{
    int balance = cauculate(*trnode);
    if(balance >1 && cauculate((*trnode)->left)>0)
        return rotationRight(trnode);
    else if(balance >1 && cauculate((*trnode)->left)<0)
        return  rotationDoubleLR(trnode);
    else if(balance < -1 && cauculate((*trnode)->right)>0) 
        return rotationDoubleRL(trnode);
    else if(balance < -1 && cauculate((*trnode)->right)<0)
        return rotationLeft(trnode);
    return *trnode;
}
Trnode* insert(Trnode** trnode,const Item* item)
{
    if(!(*trnode))
    {
        Trnode* temp = copyItem(item);
        return temp; 
    }
    if(compare(&(*trnode)->item,item) == 1)
        (*trnode)->left = insert(&(*trnode)->left,item);
    else if(compare(&(*trnode)->item,item) == -1)
        (*trnode)->right = insert(&(*trnode)->right,item);
    else
        return *trnode;
    (*trnode)->height = (height((*trnode)->left)>height((*trnode)->right))?height((*trnode)->left)+1:height((*trnode)->right)+1;
    return getBalance(trnode);
}
Trnode* erase(Trnode** trnode,const Item* item)
{
    if(!*trnode)
    {
        free(deleteChange(trnode));
        return NULL;
    }
    if(compare(&(*trnode)->item,item) == -1)
        Trnode* temp = erase(&(*trnode)->left,item);
    else if(compare(&(*trnode)->item,item) == -1)
        Trnode* temp = erase(&(*trnode)->right,item);
    f
}
static Trnode* deleteChange(Trnode** trnode)
{
    if(!(*trnode)->left && !(*trnode)->right)
        return *trnode;
    else if(!(*trnode)->left)
    {
        Trnode* temp = *trnode;
        *trnode = (*trnode)->right;
        return temp;
    }
    else if(!(*trnode)->right)
    {
        Trnode* temp = *trnode;
        *trnode = (*trnode)->left;
        return temp;         
    }
    else
    {
        Trnode* m = *trnode;
        Trnode* temp = (*trnode)->left;
        Trnode* temp0 = (*trnode)->right;
        while(temp0->left)
            temp0 = temp0->left;
        temp0->left = temp;
        *trnode = temp0;
        return m;
    }
}


Trnode* erase(Trnode** trnode,Trnode* item);
static void change(Trnode** trnode)
{


}
void AddItem(Tree* ptree,const Item* item);
void moveTrnode(Trnode* trnode,Trnode* mtrnode);
int compareItem(Tree* trnode,const Item* item);
void seekPlace(Tree* ptree,Trnode* trnode,const Item* item);
void DeleteItem(Tree* ptree,const Item* item);