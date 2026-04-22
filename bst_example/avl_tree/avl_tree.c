#include "avl_tree.h"
#include <stdlib.h>

#define max(a, b) ((a) > (b) ? (a) : (b))
#define abs(x) ((x) < 0 ? -(x) : (x))

avl_node *avl_create_node(void *data)
{
	avl_node *node = (avl_node *)malloc(sizeof(avl_node));
	node->data = data;
	node->height = 1; // New node is initially added at leaf position
	node->left = NULL;
	node->right = NULL;
	return node;
}

void avl_free_tree(avl_node *root, void (*free_data)(void *))
{
	if (root == NULL)
		return;

	avl_free_tree(root->left, free_data);
	avl_free_tree(root->right, free_data);

	if (free_data)
		free_data(root->data);
	free(root);
}

int _sync_node_height(avl_node *node)
{
	if (node == NULL)
		return 0;

	int lheight = node->left ? node->left->height : 0;
	int rheight = node->right ? node->right->height : 0;
	return node->height = 1 + max(lheight, rheight);
}

int _get_balance_factor(avl_node *node)
{
	if (node == NULL)
		return 0;

	int lheight = node->left ? node->left->height : 0;
	int rheight = node->right ? node->right->height : 0;
	return lheight - rheight;
}

avl_node *_rotate_right(avl_node *y)
{
	avl_node *x = y->left;
	avl_node *T2 = x->right;

	// Perform rotation
	x->right = y;
	y->left = T2;

	// Update heights
	_sync_node_height(y);
	_sync_node_height(x);

	return x; // New root
}

avl_node *_rotate_left(avl_node *x)
{
	avl_node *y = x->right;
	avl_node *T2 = y->left;

	// Perform rotation
	y->left = x;
	x->right = T2;

	// Update heights
	_sync_node_height(x);
	_sync_node_height(y);

	return y; // New root
}

avl_node *_rebalance(avl_node *node)
{
	int bf = _get_balance_factor(node);

	// Left heavy
	if (bf > 1) {
		if (_get_balance_factor(node->left) < 0) {
			node->left = _rotate_left(node->left);
		}
		return _rotate_right(node);
	}

	// Right heavy
	if (bf < -1) {
		if (_get_balance_factor(node->right) > 0) {
			node->right = _rotate_right(node->right);
		}
		return _rotate_left(node);
	}

	return node; // No imbalance
}

avl_node *avl_insert(avl_node *root, void *data, int (*compare)(void *, void *))
{
	int bf;
	avl_node *new_root = root;

	if (root == NULL) {
		return avl_create_node(data);
	}

	int cmp = compare(data, root->data);
	if (cmp < 0) {
		avl_node *new_left = avl_insert(root->left, data, compare);
		if (!new_left)
			return NULL; // Insertion failed
		root->left = new_left;
	} else if (cmp > 0) {
		avl_node *new_right = avl_insert(root->right, data, compare);
		if (!new_right)
			return NULL; // Insertion failed
		root->right = new_right;
	} else {
		return root; // Duplicate data, do not insert
	}

	_sync_node_height(root);
	bf = _get_balance_factor(root);

	if (abs(bf) > 1)
		new_root = _rebalance(root);

	return new_root;
}

void *avl_search(avl_node *root, void *data, int (*compare)(void *, void *))
{
	if (root == NULL)
		return NULL;

	int cmp = compare(data, root->data);
	if (cmp < 0) {
		return avl_search(root->left, data, compare);
	} else if (cmp > 0) {
		return avl_search(root->right, data, compare);
	} else {
		return root->data; // Found
	}
}

avl_node *_avl_pop_succesor_recursive(avl_node *node)
{
	int bf;
	avl_node *successor;
	if (node->left->left == NULL) {
		successor = node->left;
		node->left = node->left->right;
		return successor;
	}
	successor = _avl_pop_succesor_recursive(node->left);
	_sync_node_height(node->left);
	bf = _get_balance_factor(node->left);

	if (abs(bf) > 1)
		node->left = _rebalance(node->left);

	return successor;
}

avl_node *_avl_pop_succesor(avl_node *root)
{
	int bf;
	avl_node *successor;
	if (!root->right) {
		return root;
	}
	if (!root->right->left) {
		successor = root->right;
		root->right = root->right->right;

		return successor;
	}

	successor = _avl_pop_succesor_recursive(root->right);

	_sync_node_height(root->right);
	bf = _get_balance_factor(root->right);

	if (abs(bf) > 1)
		root->right = _rebalance(root->right);
	return successor;
}

avl_node *avl_delete(avl_node *root,
		     void *data,
		     int (*compare)(void *, void *),
		     void (*free_data)(void *))
{
	int bf;
	avl_node *new_root = root;

	if (root == NULL)
		return NULL;

	int cmp = compare(data, root->data);
	if (cmp < 0) {
		root->left = avl_delete(root->left, data, compare, free_data);
	} else if (cmp > 0) {
		root->right = avl_delete(root->right, data, compare, free_data);
	} else {
		if (free_data)
			free_data(root->data);
		new_root = _avl_pop_succesor(root);
		if (new_root != root) {
			new_root->left = root->left;
			new_root->right = root->right;
			free(root);
		} else {
			new_root = root->left;
			free(root);

			if (!new_root)
				return NULL;
		}
	}

	_sync_node_height(new_root);
	bf = _get_balance_factor(new_root);

	if (abs(bf) > 1)
		new_root = _rebalance(new_root);

	return new_root;
}
