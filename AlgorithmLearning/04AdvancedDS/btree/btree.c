#include "btree.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <memory.h>
#include <assert.h>

void btree_create(BTree* tree)
{
    BTreeNode* root = malloc(sizeof(BTreeNode));

    root->key_num = 0;
    root->leaf = 1;

    tree->root = root;
}

void btree_level_traverse(BTreeNode* node)
{
    if (node == NULL)
    {
        return;
    }

    int i;

    for (i = 0; i < node->key_num; i++)
    {
        printf("%d ", node->key[i]);
        if (node->leaf == 0)
        {
            btree_level_traverse(node->child[i]);
        }
    }

    if (node->leaf == 0)
    {
        btree_level_traverse(node->child[i]);
    }
}

void btree_split_child(BTreeNode* node, int location)
{
    BTreeNode* child = node->child[location];
    BTreeNode* new_node = malloc(sizeof(BTreeNode));
    new_node->leaf = child->leaf;
    new_node->key_num = MIN_T - 1;

    /* 拷贝 child 的 [t,2t-1] 的关键字到 new_node */
    for (int i = 0; i < MIN_T - 1; i++)
    {
        new_node->key[i] = child->key[i + MIN_T];
    }

    /* 如果 child 是非叶子节点，还需要修改 [t,2t] 的子节点*/
    if (!child->leaf)
    {
        for (int i = 0; i < MIN_T; i++)
        {
            new_node->child[i] = child->child[i + MIN_T];
        }
    }

    /* 拷贝完成之后修改 node 的关键字数 */
    child->key_num = MIN_T - 1;
    
    /* 将 node 的子节点从 location 开始向后移动一位 */
    for (int i = node->key_num; i >= location + 1; i--)
    {
        node->child[i+1] = node->child[i];
    }

    /* 将 new_node 插入到 node 的子节点中 */
    node->child[location + 1] = new_node;
    
    /* 将 node 的关键字从 location 开始向后移动一位 */
    for (int i = node->key_num-1; i >= location; i--)
    {
        node->key[i+1] = node->key[i];
    }

    node->key[location] = child->key[MIN_T-1];

    node->key_num++;
}

void btree_insert_nonfull(BTreeNode* node, int key)
{
    int i = node->key_num - 1;

    /* 在叶子节点中插入数据 */
    if (node->leaf)
    {
        /**
         * 1. 找到插入数据的位置
         * 2. 将所有值更大的关键字右移一位
         */
        while (i >= 0 && node->key[i] > key)
        {
            node->key[i+1] = node->key[i];
            i--;
        }
        
        node->key[i+1] = key;
        node->key_num++;
    }
    else
    {
        /* 根据 key 值找到可插入新数据的子节点 */
        while (i >= 0 && node->key[i] > key)
        {
            i--;
        }

        /* 子节点满的情况下，进行分裂 */
        if (node->child[i+1]->key_num == MAX_T - 1)
        {
            btree_split_child(node->child[i+1], i+1);

            if (node->key[i+1] < key)
            {
                i++;
            }
        }
        
        btree_insert_nonfull(node->child[i+1], key);
        
    }
    
}

void btree_insert(BTree* tree, int key)
{
    /* BTree 根节点为空时，初始化根节点 */
    if (tree->root == NULL)
    {
        btree_create(tree);

        tree->root->key[0] = key;
        tree->root->key_num = 1;
        tree->root->leaf = 1;
    }
    else
    {
        /* root 满的情况下，创建新的根节点 */
        if (tree->root->key_num == MAX_T - 1)
        {
            BTreeNode* new_root = malloc(sizeof(BTreeNode));
            new_root->child[0] = tree->root;
            new_root->leaf = 0;

            /* 根节点分裂 */
            btree_split_child(new_root,0);

            /* 向分裂后的结构中插入 key */
            int i = 0;
            if (new_root->key[0] < key)
            {
                i++;
            }
            btree_insert_nonfull(new_root->child[i], key);
            
            tree->root = new_root;
        }
        else
        {
            /* root 没满的情况下，从 root 开始查找关键字的插入位置并插入数据 */
            btree_insert_nonfull(tree->root, key);
        }
    }
    
}

void btree_remove_from_internal(BTreeNode* node, int location)
{
    KeyType key = node->key[location];
    BTreeNode* cur = NULL; 

    /* 如果子节点的 key_num 大于 MIN_T，那么从子节点中借用一个关键字 */
    if (node->child[location]->key_num >= MIN_T)
    {
        cur = node->child[location];
        while (!cur->leaf)
        {
            cur = cur->child[cur->key_num];
        }

        KeyType pred = cur->key[cur->key_num - 1];
        node->key[location] = pred;
        btree_remove(node->child[location], pred);
    }
    else if (node->child[location + 1]->key_num >= MIN_T)
    {
        cur = node->child[location + 1];
        while (!cur->leaf)
        {
            cur = cur->child[0];
        }

        KeyType succ = cur->key[0];
        node->key[location] = succ;
        btree_remove(node->child[location + 1], succ);
    }
    else /* 子节点关键字数量都小于 MIN_T，需要合并子节点 */
    {
        btree_merge(node, location);
        btree_remove(node, key);
    }
    
    return;
}

void btree_remove_from_leaf(BTreeNode* node, int location)
{
    for (int i = location + 1; i < node->key_num; i++)
    {
        node->key[i - 1] = node->key[i];
    }

    node->key_num--;
    
    return;
}

void btree_remove(BTreeNode* node, int key)
{
    if (node == NULL)
    {
        return;
    }

    /* 寻找关键字的位置 */
    int location = 0;
    while (location < node->key_num && node->key[location] < key)
    {
        location++;
    }

    /*  要删除的关键字在当前节点 node 中 */
    if (location < node->key_num && node->key[location] == key)
    {
        /* 如果 node 是叶子节点，调用 btree_remove_from_leaf 删除关键字 */
        if (node->leaf)
        {
            btree_remove_from_leaf(node, location);
        }
        else
        {
            /* 如果 node 是内部节点，调用 btree_remove_from_internal 删除关键字 */
            btree_remove_from_internal(node, location);
        }
    }
    else
    {
        /*  要删除的关键字在子树中 */
        if (node->leaf)
        {
            /* node 是叶子节点，该关键不存在*/
            return;
        }

        /* flag 记录是否在是最后一个关键字的子树中 */
        bool flag = ((location == node->key_num)? true : false);

        /* node 的关键字个数少于 B 树阶数一半，则需要进行再平衡 */
        if (node->child[location]->key_num < MIN_T)
        {
            btree_rebalance(node, location);
        }

        if (flag && location > node->key_num)
        {
            btree_remove(node->child[location - 1], key);
        }
        else
        {
            btree_remove(node->child[location], key);
        }
    }

    return;
}

// 借用 node->child[location - 1] 子树的关键字
void btree_borrow_from_prev(BTreeNode* node, int location)
{
    BTreeNode* child = node->child[location];
    BTreeNode* sibling = node->child[location - 1];

    for (int i = child->key_num - 1; i >= 0; --i)
    {
        child->key[location + i] = child->key[i];
        if (!child->leaf)
        {
            child->child[i + 1] = child->child[i];
        }
    }

    child->key[0] = node->key[location - 1];
    
    if (!child->leaf)
    {
        child->child[0] = sibling->child[sibling->key_num];
    }
    
    node->key[location - 1] = sibling->key[sibling->key_num - 1];

    child->key_num++;
    sibling->key_num--;
    
    return;
}

// 借用 node->child[location + 1] 子树的关键字
void btree_borrow_from_next(BTreeNode* node, int location)
{
    BTreeNode* child = node->child[location];
    BTreeNode* sibling = node->child[location + 1];

    child->key[child->key_num] = node->key[location];

    if (!child->leaf)
    {
        child->child[child->key_num + 1] = sibling->child[0];
    }

    node->key[location] = sibling->key[0];

    for (int i = 1; i < sibling->key_num; ++i)
    {
        sibling->key[i - 1] = sibling->key[i];
        if (!child->leaf)
        {
            sibling->child[i - 1] = sibling->child[i];
        }
    }

    child->key_num++;
    sibling->key_num--;

    return;
}

void btree_merge(BTreeNode* node, int location)
{
    BTreeNode* child = node->child[location];
    BTreeNode* sibling = node->child[location + 1];

    child->key[MIN_T - 1] = node->key[location];

    for (int i = 0; i < sibling->key_num; ++i)
    {
        child->key[i + MIN_T] = sibling->key[i];
        if (!child->leaf)
        {
            child->child[i + MIN_T] = sibling->child[i];
        }
    }

    for (int i = location + 1; i < node->key_num; ++i)
    {
        node->key[i - 1] = node->key[i];
    }

    for (int i = location + 2; i <= node->key_num; ++i)
    {
        node->child[i - 2] = node->child[i];
    }

    child->key_num += sibling->key_num + 1;
    node->key_num--;

    free(sibling);
    return;
}

/* 调整关键字所在节点的相关子树和关键字实现再平衡 */
void btree_rebalance(BTreeNode* node, int location)
{
    if (location != 0 && node->child[location - 1]->key_num >= MIN_T)   // 借用 node->child[location - 1] 子树的关键字
    {
        btree_borrow_from_prev(node, location);
    }
    else if (location != node->key_num && node->child[location + 1]->key_num >= MIN_T) // 借用 node->child[location + 1] 子树的关键字
    {
        btree_borrow_from_next(node, location);
    }
    else
    {
        if (location != node->key_num)
        {
            btree_merge(node, location);
        }
        else
        {
            btree_merge(node, location - 1);
        }
    }
    
    return; 
}

int main()
{
    BTree* tree = malloc(sizeof(BTree));
    btree_insert(tree, 10);
    btree_insert(tree, 20);
    btree_insert(tree, 30);
    btree_insert(tree, 40);
    btree_insert(tree, 50);
    btree_insert(tree, 60);
    btree_insert(tree, 70);

    btree_level_traverse(tree->root);
    printf("\n");

    btree_remove(tree->root, 70);

    btree_level_traverse(tree->root);
    printf("\n");

    btree_remove(tree->root, 30);

    btree_level_traverse(tree->root);
    printf("\n");

    btree_remove(tree->root, 40);

    btree_level_traverse(tree->root);
    printf("\n");

    return 0;
}