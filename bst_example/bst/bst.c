#include "bst.h"
#include <stdlib.h>

bst_node *bst_create_node(void *data)
{
	bst_node *node = (bst_node *)malloc(sizeof(bst_node));
	node->data = data;
	node->left = NULL;
	node->right = NULL;
	return node;
}

void bst_free_tree(bst_node *root, void (*free_data)(void *))
{
	if (root == NULL)
		return;

	bst_free_tree(root->left, free_data);
	bst_free_tree(root->right, free_data);

	if (free_data)
		free_data(root->data);
	free(root);
}

bst_node *bst_insert(bst_node *root, void *data, int (*compare)(void *, void *))
{
	if (root == NULL)
		return bst_create_node(data);

	int cmp = compare(data, root->data);
	if (cmp < 0) {
		root->left = bst_insert(root->left, data, compare);
	} else if (cmp > 0) {
		root->right = bst_insert(root->right, data, compare);
	} else {
		// Duplicate data, do not insert
		return root;
	}

	return root;
}

bst_node *_bst_pop_successor_recursive(bst_node *node)
{
	if (node->left->left == NULL) {
		bst_node *successor = node->left;
		node->left = node->left->right;
		return successor;
	}

	return _bst_pop_successor_recursive(node->left);
}

bst_node *_bst_pop_successor(bst_node *node)
{
	if (!node->right)
		return node;
	if (!node->right->left) {
		bst_node *successor = node->right;
		node->right = node->right->right;
		return successor;
	}

	bst_node *new_root = _bst_pop_successor_recursive(node->right);
	return new_root;
}

bst_node *bst_delete(bst_node *root,
		     void *data,
		     int (*compare)(void *, void *),
		     void (*free_data)(void *))
{
	bst_node *new_root = root;
	if (root == NULL)
		return NULL;

	int cmp = compare(data, root->data);
	if (cmp < 0) {
		root->left = bst_delete(root->left, data, compare, free_data);
	} else if (cmp > 0) {
		root->right = bst_delete(root->right, data, compare, free_data);
	} else {
		if (free_data)
			free_data(root->data);
		new_root = _bst_pop_successor(root);
		if (new_root != root) {
			new_root->left = root->left;
			new_root->right = root->right;
		} else {
			new_root = root->left;
		}
		free(root);
	}

	return new_root;
}
void *bst_search(bst_node *root, void *data, int (*compare)(void *, void *))
{
	if (root == NULL)
		return NULL;

	int cmp = compare(data, root->data);
	if (cmp < 0) {
		return bst_search(root->left, data, compare);
	} else if (cmp > 0) {
		return bst_search(root->right, data, compare);
	} else {
		return root->data; // Found
	}
	return NULL;
}
