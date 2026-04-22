#ifndef BST_H_
#define BST_H_

typedef struct bst_node {
	void *data;
	struct bst_node *left;
	struct bst_node *right;
} bst_node;

bst_node *bst_create_node(void *data);
void bst_free_tree(bst_node *root, void (*free_data)(void *));
bst_node *
bst_insert(bst_node *root, void *data, int (*compare)(void *, void *));
bst_node *bst_delete(bst_node *root,
		     void *data,
		     int (*compare)(void *, void *),
		     void (*free_data)(void *));
void *bst_search(bst_node *root, void *data, int (*compare)(void *, void *));

#endif // BST_H_
