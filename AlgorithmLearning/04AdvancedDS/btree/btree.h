#ifndef _BTREE_H
#define _BTREE_H

#define MIN_T 3
#define MAX_T (MIN_T * 2)

typedef int KeyType;

typedef struct BTreeNodeData /* 结构体声明和 typedef 定义的区别；结构体定义和匿名结构体的含义？ */
{
    int         key_num;
    KeyType     key[MAX_T - 1];
    int         leaf;
    struct BTreeNodeData*  child[MAX_T]; /* 结构体嵌套；结构体自引用怎么定义？；声明为 BTreeNode 和 BTreeNode* 的区别是什么 */
} BTreeNode;

typedef struct
{
    BTreeNode*  root;
} BTree;

void btree_create(BTree* tree);	            //初始化树
void btree_level_traverse(BTreeNode* node);            //遍历树
void btree_split_child(BTreeNode* node, int location);	//分裂子结点
void btree_insert_nonfull(BTreeNode* node, int key);	//向未满结点插入关键字
void btree_insert(BTree* tree, int key);	//向树插入关键字

void btree_remove_from_internal(BTreeNode* node, int location);	//删除内部节点中的关键字
void btree_remove_from_leaf(BTreeNode* node, int location);	//删除叶子节点中的关键字
void btree_remove(BTreeNode* node, int key);	//删除树中的关键字

void btree_borrow_from_prev(BTreeNode* node, int location); // 借用 node->child[location - 1] 子树的关键字
void btree_borrow_from_next(BTreeNode* node, int location); // 借用 node->child[location + 1] 子树的关键字
void btree_merge(BTreeNode* node, int location);
void btree_rebalance(BTreeNode* node, int location); //调整关键字所在节点的相关子树和关键字实现再平衡

#endif