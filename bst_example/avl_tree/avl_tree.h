#ifndef AVL_TREE_H_
#define AVL_TREE_H_

typedef struct avl_node {
	void *data;
	int height;
	struct avl_node *left;
	struct avl_node *right;
} avl_node;

avl_node *avl_create_node(void *data);
void avl_free_tree(avl_node *root, void (*free_data)(void *));
avl_node *
avl_insert(avl_node *root, void *data, int (*compare)(void *, void *));
avl_node *avl_delete(avl_node *root,
		     void *data,
		     int (*compare)(void *, void *),
		     void (*free_data)(void *));
void *avl_search(avl_node *root, void *data, int (*compare)(void *, void *));

#endif // AVL_TREE_H_
