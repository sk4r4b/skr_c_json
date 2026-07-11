/*
** p4p1: http://leosmith.wtf/
** Created on: Sat 27 Jun 2026 10:09:08 PM CEST
** json.c
** File description:
**  This is a PIC compatible NO CRT json parser built from scratch using the datatypes
**  included in the .h file. This lib creates a BST out of the json string char * you
**  give it. You can then use the function to get /edit / insert data out of the json.
*/

#include "json.h"

/*
** The actual JSON Parser, Next Comment is for the Free Tree functions..
*/

static struct json_tree	*parser(struct json_tree *parent, char const *json, int *pos);
static struct json_node	*parse_value(char *key, char const *json, int *pos);

static int				is_int_heler(char ch)
{
	if (ch >= '0' && ch <= '9')
		return			(1);
	return				(0);
}

static int				skip_spaces(char const *json, int pos)
{
	int					i = 0;

	while ((json[pos + i] == ' ' || json[pos + i] == '\t' ||
			json[pos + i] == '\n' || json[pos + i] == '\r') && json[pos + i] != '\0')
		i++;
	if (json[pos + i] == '\0')
		return			(-1);
	return				(i);
}

static struct json_tree	*insert_tree(struct json_tree *root, struct json_node *node)
{
	struct json_tree	*self = 0;
	int					diff = 0;
	int					biggest = 0;

	if (node == 0)
		return			(0);
	if (root == 0) {
		self = (struct json_tree *)json_malloc(sizeof(struct json_tree));
		if (self == 0)
			return		(0);
		json_memset(self, 0, sizeof(struct json_tree));
		self->node = node;
	} else {
		if (root->node && root->node->key == 0) { // Here is master root insertion
			if (root->right != 0) {
				return	(insert_tree(root->right, node));
			} else {
				self = (struct json_tree *)json_malloc(sizeof(struct json_tree));
				if (self == 0)
					return		(0);
				json_memset(self, 0, sizeof(struct json_tree));
				self->node = node;
				self->parent = root;
				root->right = self;
			}
		} else {
			if (node->key == 0 || root->node->key == 0)
				return			(0);
			biggest = (json_strlen(root->node->key) > json_strlen(node->key)) ? json_strlen(root->node->key) : json_strlen(node->key);
			diff = json_strncmp(root->node->key, node->key, biggest);
			if (diff > 0) {
				if (root->right != 0) {
					return	(insert_tree(root->right, node));
				} else {
					self = (struct json_tree *)json_malloc(sizeof(struct json_tree));
					if (self == 0)
						return		(0);
					json_memset(self, 0, sizeof(struct json_tree));
					self->node = node;
					self->parent = root;
					root->right = self;
					// insert right
				}
			} else if (diff < 0) {
				if (root->left != 0) {
					return			(insert_tree(root->left, node));
				} else {
					self = (struct json_tree *)json_malloc(sizeof(struct json_tree));
					if (self == 0)
						return		(0);
					json_memset(self, 0, sizeof(struct json_tree));
					self->node = node;
					self->parent = root;
					root->left = self;
					// insert left
				}
			}
		}
	}
	return				(self);
}

static struct json_node	*create_node(char *key, enum json_types type)
{
	struct json_node	*node = (struct json_node *)json_malloc(sizeof(struct json_node));

	if (node == 0)
		return			(0);
	node->type = type;
	node->key = key;
	return				(node);
}

static struct json_node	*parse_array(char *key, char const *json, int *pos)
{
	struct array_builder   *head = 0;
	struct array_builder   *tail = 0;
	struct array_builder   *tmp = 0;
	struct json_node    *node = 0;
	struct json_node    *element = 0;
	unsigned int        count = 0;
	int                 move = 0;

	node = create_node(key, JSON_ARRAY);
	if (node == 0)
		return (0);
	(*pos) += 1; // consume '['
	while (json[*pos] != '\0') {
		move = skip_spaces(json, *pos);
		if (move < 0)
			break;
		*pos += move;
		if (json[*pos] == ']') {
			(*pos) += 1;
			break;
		}
		element = parse_value(0, json, pos);
		if (element == 0)
			break;
		tmp = (struct array_builder *)json_malloc(sizeof(struct array_builder));
		if (tmp == 0)
			break;
		json_memset(tmp, 0, sizeof(struct array_builder));
		tmp->node = element;
		if (head == 0) {
			head = tmp;
			tail = tmp;
		} else {
			tail->next = tmp;
			tail = tmp;
		}
		count++;
		move = skip_spaces(json, *pos);
		if (move >= 0)
			*pos += move;
		if (json[*pos] == ',')
			(*pos) += 1;
	}
	// convert to flat array
	node->value.array.count = count;
	node->value.array.items = (struct json_node **)json_malloc(sizeof(struct json_node *) * count);
	if (node->value.array.items == 0)
		return (node); // return what we have, count is set but items is null
	tmp = head;
	for (unsigned int i = 0; i < count; i++) {
		node->value.array.items[i] = tmp->node;
		tmp = tmp->next;
	}
	// free the linked list wrappers
	tmp = head;
	while (tmp != 0) {
		struct array_builder *next = tmp->next;
		json_free(tmp);
		tmp = next;
	}
	return (node);
}

static struct json_node	*parse_value(char *key, char const *json, int *pos)
{
	struct json_node	*node = 0;
	char				*tmp = 0;
	int					move = 0;
	char				null_string[] = { 'n', 'u', 'l', 'l', '\0' };
	char				true_string[] = { 't', 'r', 'u', 'e', '\0' };
	char				false_string[] = { 'f', 'a', 'l', 's', 'e', '\0' };

	if (json[*pos] == '\"') {
		node = create_node(key, JSON_STRING);
		if (node == 0) { // free + Error detection here!
			return	(0);
		}
		*pos += 1; // move after \"
		tmp = json_strchr((char *)(json + *pos), '"');
		if (tmp == 0)
			return		(0);
		move = (int)(tmp - (json + *pos)); // move till \" at the end of the string..
		node->value.string = (char *)json_strndup((unsigned char *)(json + *pos), move);
		if (node->value.string == 0)
			return			(0);
		*pos += (move + 1); //Move at end of value and skip \"
	} else if (is_int_heler(json[*pos])) {
		node = create_node(key, JSON_INTEGER);
		if (node == 0) { // free + Error detection here!
			return		(0);
		}
		while (is_int_heler(json[*pos + move])) // length of integer...
			move++;
		tmp = (char *)json_strndup((unsigned char *)(json + *pos), move);
		if (tmp == 0)
			return		(0);
		node->value.integer = json_atoi(tmp);
		*pos += (move); //Move at end of value
		json_free(tmp);
	} else if (json[*pos] == 't' || json[*pos] == 'f') {
		node = create_node(key, JSON_BOOL);
		if (node == 0) { // free + Error detection here!
			return			(0);
		}
		if (json_strncmp(json + *pos, true_string, 4) == 0) {
			node->value.boolean = JSON_TRUE;
			*pos += 4;
		} else if (json_strncmp(json + *pos, false_string, 5) == 0) {
			node->value.boolean = JSON_FALSE;
			*pos += 5;
		} else {
			return			(0);
		}
	} else if (json_strncmp(json + *pos, null_string, 4) == 0) {
		node = create_node(key, JSON_NULL);
		if (node == 0) { // free + Error detection here!
			return			(0);
		}
		*pos += 4;
	} else if (json[*pos] == '[') {
		return			(parse_array(key, json, pos));
	} else if (json[*pos] == '{') {
		node = create_node(key, JSON_OBJECT);
		if (node == 0)
			return		(0);
		node->value.object = parser(0, json, pos);
	}
	return				(node);
}

static struct json_node	*create_key_value_pair(char const *json, int *pos)
{
	struct json_node	*node = 0;
	char				*key = 0;
	char				*tmp = 0;
	int					move = 0;

	tmp = json_strchr((char *)(json + *pos), '"');
	if (tmp == 0)
		return			(0);
	move = (int)(tmp - (json + *pos)); // move till \" at the end of the key...
	key = (char *)json_strndup((unsigned char *)(json + *pos), move);
	if (key == 0)
		return			(0);
	*pos += (move + 1); // walk past the quote of the key
	tmp = json_strchr((char *)(json + *pos), ':');
	if (tmp == 0)
		return			(0);
	move = (int)(tmp - (json + *pos)); // move till :
	*pos += (move + 1); // walk past the : of the key
	move = skip_spaces(json, *pos);
	if (move < 0)
		return			(0);
	*pos += move;
	node = parse_value(key, json, pos);
	if (node == 0) {
		return			(0);
	}
	return				(node);
}

static struct json_tree	*parser(struct json_tree *parent, char const *json, int *pos)
{
	struct json_tree	*self = 0;
	struct json_node	*node = 0;
	int					move = 0;

	move = skip_spaces(json, *pos);
	if (move < 0)
		return			(parent);
	*pos += move;
	switch (json[*pos]) {
		case '[':
			node = parse_array(0, json, pos);
			if (node == 0) { // free + Error detection here!
				return	(0);
			}
			self = insert_tree(parent, node);
			if (self == 0) {
				return	(parent);
			}
			return		(parser(self, json, pos));
		case '{': // Found an object so creating one
			node = create_node(0, JSON_OBJECT);
			if (node == 0) { // free + Error detection here!
				return	(0);
			}
			self = insert_tree(parent, node);
			if (self == 0) {
				return	(parent);
			}
			(*pos) += 1; // move past '{'
			return		(parser(self, json, pos));
		case '\"':
			(*pos) += 1;
			node = create_key_value_pair(json, pos);
			if (node == 0) {
				return	(parent);
			}
			self = insert_tree(parent, node);
			if (self == 0) {
				return	(parent);
			}
			return		(parser(parent, json, pos));
		case ',':
			(*pos) += 1;
			move = skip_spaces(json, *pos);
			if (move < 0)
				return			(parent);
			*pos += move;
			return		(parser(parent, json, pos));
		case '}':
			(*pos) += 1;
			return		(parent);
		default: // Here we wan't to skip unknown characters.
			while (json[*pos] && json[*pos] != '{' && json[*pos] != '"' && json[*pos] != '}')
				(*pos) += 1;
			return		(parser(parent, json, pos));
	}
	return			(parent);
}

struct json_tree		*json_to_tree(char const *json)
{
	struct json_tree	*root = 0;
	int					pos = 0;

	root = parser(0, json, &pos);
	if (root == 0)
		return			(0);
	while (root->parent != 0)
		root = root->parent;
	return				(root);
}

/*
** Free the datastrucre section
*/

static void				free_node(struct json_node *node)
{
	if (node != 0) {
		if (node->key)
			json_free(node->key);
		switch (node->type) {
			case JSON_STRING:
				json_free(node->value.string);
				break;
			case JSON_OBJECT:
				free_tree(node->value.object);
				break;
			case JSON_ARRAY:
				for (unsigned int i = 0; i < node->value.array.count; i++) {
					free_node(node->value.array.items[i]);
				}
				json_free(node->value.array.items);
				break;
		}
		json_free(node);
	}
}

void					free_tree(struct json_tree *root)
{
	if (root) {
		if (root->right)
			free_tree(root->right);
		if (root->left)
			free_tree(root->left);
		free_node(root->node);
		json_free(root);
	}
}

/*
** GET and SET json data
*/

struct json_node		*json_get_data(struct json_tree *root, char const *key)
{
	int					diff = 0;

	if (root == 0 || key == 0)
		return			(0);
	if (root->node && root->node->key == 0)
		return			(json_get_data(root->right, key));
	if (root->node == 0)
		return			(0);
	diff = json_strncmp(root->node->key, key, json_strlen(key));
	if (diff > 0) {
		return			(json_get_data(root->right, key));
	} else if (diff < 0) {
		return			(json_get_data(root->left, key));
	} else {
		return			(root->node);
	}
}

struct json_node		*json_set_data(struct json_tree *root, char const *key, void *value, int type, unsigned int length)
{
	int					diff = 0;

	if (root == 0 || key == 0)
		return			(0);
	if (root->node && root->node->key == 0)
		return			(json_set_data(root->right, key, value, type, length));
	if (root->node == 0 || root->node->key == 0)
		return			(0);
	diff = json_strncmp(root->node->key, key, json_strlen(key));
	if (diff > 0) {
		return			(json_set_data(root->right, key, value, type, length));
	} else if (diff < 0) {
		return			(json_set_data(root->left, key, value, type, length));
	} else {
		// Cleanup 1st
		free_node(root->node);
		root->node = (struct json_node *)json_malloc(sizeof(struct json_node));
		if (root->node == 0)
			return		(0);
		json_memset(root->node, 0, sizeof(struct json_node));
		root->node->type = type;
		root->node->key = (char *)json_strndup((unsigned char *)key, json_strlen(key));
		switch (type) {
			case JSON_BOOL:
				root->node->value.boolean = *((unsigned int *)value);
				break;
			case JSON_INTEGER:
				root->node->value.integer = *((int *)value);
				break;
			case JSON_STRING:
				root->node->value.string = (char *)json_strndup((const unsigned char *)value, json_strlen((char *)value));
				break;
			case JSON_ARRAY:
				root->node->value.array.items = (struct json_node **)value;
				root->node->value.array.count = length;
				break;
			case JSON_OBJECT:
				root->node->value.object = (struct json_tree *)value;
				break;
		}
		return			(root->node);
	}
}

struct json_node		*json_insert_data(struct json_tree *root, char const *key, void *value, int type, unsigned int length)
{
	struct json_node	*node = 0;
	struct json_tree	*self = 0;
	char				*internal_key = 0;

	internal_key = (char *)json_strndup((const unsigned char *)key, json_strlen(key));
	node = create_node(internal_key, type);
	if (node == 0)
		return			(0);
	self = insert_tree(root, node);
	if (self == 0) {
		free_node(node);
		return			(0);
	}
	switch (type) {
		case JSON_BOOL:
			node->value.boolean = *((unsigned int *)value);
			break;
		case JSON_INTEGER:
			node->value.integer = *((int *)value);
			break;
		case JSON_STRING:
			node->value.string =(char *)json_strndup((const unsigned char *)value, json_strlen((char *)value));
			break;
		case JSON_ARRAY:
			node->value.array.items = (struct json_node **)value;
			node->value.array.count = length;
			break;
		case JSON_OBJECT:
			node->value.object = (struct json_tree *)value;
			break;
	}
	return				(node);
}

/*
** Serializer to turn the tree into a valid json string
*/
static char			*serializer(struct json_tree *, char *, int *, int *);

static char			*grow_string(char *str, int pos, int *size)
{
	char			*tmp = json_malloc(pos + JSON_BUFSIZ);

	if (tmp == 0)
		return		(0);
	json_strncpy(tmp, str, pos);
	json_free(str);
	*size += JSON_BUFSIZ;
	return			(tmp);
}

static char			*insert_object(struct json_node *node, char *str, int *pos, int *size)
{
	int				length = 0;
	char			true_string[] = { 't', 'r', 'u', 'e', '\0' };
	char			false_string[] = { 'f', 'a', 'l', 's', 'e', '\0' };
	char			null_string[] = { 'n', 'u', 'l', 'l', '\0' };
	char			*integer = 0;

	if (node->key) {
		length = json_strlen(node->key);
		if ((length + 3) + *pos >= *size) { // 3 is for size of " and : taken into account
			str = grow_string(str, *pos, size);
			if (str == 0)
				return	(0);
		}
		str[*pos] = '\"';
		*pos += 1;
		json_strncat(str + *pos, node->key, length);
		*pos += length;
		str[*pos] = '\"';
		*pos += 1;
		str[*pos] = ':';
		*pos += 1;
	}
	switch (node->type) {
		case JSON_STRING:
			length = json_strlen(node->value.string);
			if ((length + 2) + *pos >= *size) { // 3 is for size of " 
				str = grow_string(str, *pos, size);
				if (str == 0)
					return	(0);
			}
			str[*pos] = '\"';
			*pos += 1;
			json_strncat(str + *pos, node->value.string, length);
			*pos += length;
			str[*pos] = '\"';
			*pos += 1;
			break;
		case JSON_INTEGER:
			integer = json_itoa(node->value.integer);
			if (integer == 0)
				return	(0);
			length = json_strlen(integer);
			if ((length + *pos)>= *size) {
				str = grow_string(str, *pos, size);
				if (str == 0)
					return	(0);
			}
			json_strncat(str + *pos, integer, length);
			json_free(integer);
			*pos += length;
			break;
		case JSON_BOOL:
			length = json_strlen((node->value.boolean) ? true_string : false_string);
			if ((length + *pos)>= *size) {
				str = grow_string(str, *pos, size);
				if (str == 0)
					return	(0);
			}
			json_strncat(str + *pos, (node->value.boolean) ? true_string : false_string, length);
			*pos += length;
			break;
		case JSON_NULL:
			length = json_strlen(null_string);
			if ((length + *pos)>= *size) {
				str = grow_string(str, *pos, size);
				if (str == 0)
					return	(0);
			}
			json_strncat(str + *pos, null_string, length);
			*pos += length;
			break;
		case JSON_OBJECT:
			if (node->value.object) {
				if (1 + *pos >= *size) {
					str = grow_string(str, *pos, size);
					if (str == 0)
						return	(0);
				}
				str[*pos] = '{';
				*pos += 1;
				str = serializer(node->value.object, str, pos, size);
				if (1 + *pos >= *size) {
					str = grow_string(str, *pos, size);
					if (str == 0)
						return	(0);
				}
				str[*pos] = '}';
				*pos += 1;
			}
			break;
		case JSON_ARRAY:
			if (1 + *pos >= *size) {
				str = grow_string(str, *pos, size);
				if (str == 0)
					return	(0);
			}
			str[*pos] = '[';
			*pos += 1;
			for (unsigned int i = 0; i < node->value.array.count; i++) {
				str = insert_object(node->value.array.items[i], str, pos, size);
				if (i != node->value.array.count - 1) { 
					if (1 + *pos >= *size) {
						str = grow_string(str, *pos, size);
						if (str == 0)
							return	(0);
					}
					str[*pos] = ',';
					*pos += 1;
				}
			}
			if (1 + *pos >= *size) {
				str = grow_string(str, *pos, size);
				if (str == 0)
					return	(0);
			}
			str[*pos] = ']';
			*pos += 1;
			break;
	}
	return			(str);
}

static char			*serializer(struct json_tree *current, char *str, int *pos, int *size)
{
	if (str == 0) {
		str = (char *)json_malloc(JSON_BUFSIZ);
		if (str == 0)
			return	(0);
		*size = JSON_BUFSIZ;
	}
	if (*pos >= *size) {
		str = grow_string(str, *pos, size);
		if (str == 0)
			return	(0);
	}
	if (current->node) {
		str = insert_object(current->node, str, pos, size);
		if (str == 0)
			return	(0);
	}
	if ((current->left || current->right) && (current->node && current->node->key)) {
		if (1 + *pos >= *size) {
			str = grow_string(str, *pos, size);
			if (str == 0)
				return	(0);
		}
		str[*pos] = ',';
		*pos += 1;
	}
	if (current->left) {
		str = serializer(current->left, str, pos, size);
		if (str == 0)
			return (0);
	}
	if (current->left && current->right && current->right->node->key) {
		str[*pos] = ',';
		*pos += 1;
	}
	if (current->right) {
		str = serializer(current->right, str, pos, size);
		if (str == 0)
			return (0);
	}
	return			(str);
}

char				*tree_to_json(struct json_tree *root)
{
	char 			*json = 0;
	int				pos = 0;
	int				size = 0;
	int				is_array = 0;
	char			*tmp;

	if (root == 0)
		return		(0);
	if (root->node && root->node->type == JSON_ARRAY)
		is_array = 1;
	tmp = serializer(root, 0, &pos, &size);
	pos += (is_array) ? 1 : 3; // either \0 or { } \0
	json = json_malloc(pos);
	if (is_array) {
		json_strncpy(json, tmp, pos - 1);
		json[pos] = '\0';
	} else {
		json[0] = '{';
		json_strncat(json, tmp, pos - 3);
		json[pos - 2] = '}';
		json[pos - 1] = '\0';
	}
	json_free(tmp);
	return			(json);
}
