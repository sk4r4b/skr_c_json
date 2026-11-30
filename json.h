/*
** p4p1: http://p4p1.github.io/
** Created on: Wed 24 Jun 2026 06:39:06 PM CEST
** json.h
** File description:
**  The header of the json library the idea was to build it CRT and PIC compatible.
**  please replace the sk4r4b_ function names to your reimplementation of those functions.
** Example:
**  struct json_tree	*json = 0;
**  struct json_node	*token = 0;
**  char				str[] = "{\"token\":\"aBcDeF\", \"num\":1234}";
**  char				*ptr = my_strdup("coucou");
**  char				*serialized = 0;
**
**  json = json_to_tree(str);                          // create the tree
**  token = json_get_data(json, "token");              // get the data out
**  if (token == 0)
**    // error detection here...
**  token->value.string;                               // use the actual value
**  json_set_data(json, "token", ptr, JSON_STRING, 0); // important: here last argument is used for array lengths only...
**  my_free(ptr);
**  serialized = tree_to_json(json);                   // take the edited tree and put it back into json..
**  free_tree(json);
**  my_printf("%s\n", serialized);
**  my_free(serialized);
*/

#ifndef SKARAB_JSON_H_
#define SKARAB_JSON_H_

#include "sk4r4b.h"

// No CRT baby....
#define json_malloc sk4r4b_malloc
#define json_free sk4r4b_free
#define json_strlen sk4r4b_strlen
#define json_strchr sk4r4b_strchr
#define json_atoi sk4r4b_atoi
#define json_itoa sk4r4b_itoa
#define json_strndup sk4r4b_strndup
#define json_strncat sk4r4b_strncat
#define json_strncmp sk4r4b_strncmp
#define json_strncpy sk4r4b_strncpy
#define json_memset sk4r4b_memset

#ifndef JSON_BUFSIZ
#define JSON_BUFSIZ 1024
#endif

enum json_types {
	JSON_NULL,
	JSON_BOOL,
	JSON_INTEGER,
	JSON_STRING,
	JSON_ARRAY,
	JSON_OBJECT
};

enum json_bool_type{
	JSON_FALSE=0,
	JSON_TRUE=1
};

struct json_node {
	int							type;
	char						*key;
	union value {
		int						integer;
		int						boolean;
		char					*string;
		struct json_tree		*object;
		struct array {
			struct json_node	**items;
			unsigned int		count;
		} array;
	} value;
};

struct json_tree {
	struct json_tree	*right;
	struct json_tree	*left;
	struct json_tree	*parent;
	struct json_node	*node;
};

struct array_builder {
	struct json_node			*node;
	struct array_builder		*next;
};

// Tree creation and deletion
struct json_tree	*json_to_tree(char const *);
void				free_tree(struct json_tree *);

// set / edit / insert data
struct json_node	*json_get_data(struct json_tree *, char const *); // json["key"]
struct json_node	*json_set_data(struct json_tree *, char const *, void *, int, unsigned int);
struct json_node	*json_insert_data(struct json_tree *, char const *, void *, int, unsigned int);

// serializer
char				*tree_to_json(struct json_tree *);

#endif
