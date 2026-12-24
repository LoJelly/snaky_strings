#include "exprium.h"
#define _USE_MATH_DEFINES

#include <float.h>
#include <ctype.h>
#include <string.h>
#include "dynamic_array_spellbook.h"
#include "dynamic_map_spellbook.h"
#include "snaky_strings.h"

// number of bytes a snaky_string will increase by automatically in some functions (parsing a string, reading a file, etc.)
#define STR_CAPACITY_INCREASE 50

// syntax and key marker characters:
#define ATTRIB_STRING_OPENING "{<"
#define ATTRIB_STRING_OPENING_LEN 2
#define ATTRIB_STRING_CLOSING ">}"
#define ATTRIB_STRING_CLOSING_LEN ATTRIB_STRING_OPENING_LEN

#define LABEL_OPENING "/["
#define LABEL_OPENING_LEN 2
#define LABEL_CLOSING "]/"
#define LABEL_CLOSING_LEN LABEL_OPENING_LEN

#define COMMENT_OPENING "/*"
#define COMMENT_OPENING_LEN 2
#define COMMENT_CLOSING "*/"
#define COMMENT_CLOSING_LEN COMMENT_OPENING_LEN

#define ARR_OPENING '['
#define ARR_CLOSING ']'
#define ARR_ELEM_DELIM ','
#define ATTRIB_DELIM ';'
#define DATA_TYPE_ASSIGNMENT ':'

#define CHAINED_ATTRIB_DELIM '.'

// strings can be created using "string" or 'string'
#define DOUBLE_QUOTE '"'
#define SINGLE_QUOTE '\''

#define SELF_KEYWORD "SELF"
#define PARENT_KEYWORD "PARENT"

snaky_context *snaky_create()
{
	snaky_context *context = calloc(1, sizeof(snaky_context));
	if(!context)
		return NULL;

	// initialize VibrantLogs instance
	context->logger = vl_create();
	if(!context->logger)
	{
		free(context);
		return NULL;
	}

	// initialize Exprium instance
	context->parser = exprium_create();
	if(!context->parser)
	{
		vl_destroy(context->logger);
		free(context);
		return NULL;
	}

	// define boolean values:
	if(!exprium_define_variable(context->parser, "TRUE", true) &&
			!exprium_define_variable(context->parser, "FALSE", false) &&
			!exprium_define_variable(context->parser, "ON", true) &&
			!exprium_define_variable(context->parser, "OFF", false))
	{
		vl_destroy(context->logger);
		free(context);
		return NULL;
	}

	vl_log(context->logger, VL_IMPORTANT, "snaky_strings context successfully initialized!\n");

	return context;
}
snaky_context *snaky_create_custom_config(vl_config *config)
{
	if(!config)
		return NULL;

	snaky_context *context = calloc(1, sizeof(snaky_context));
	if(!context)
		return NULL;

	// initialize VibrantLogs instance
	context->logger = vl_create_custom_config(config);
	if(!context->logger)
	{
		free(context);
		return NULL;
	}

	// initialize Exprium instance
	context->parser = exprium_create_custom_config(config);
	if(!context->parser)
	{
		vl_destroy(context->logger);
		free(context);
		return NULL;
	}

	// define boolean values:
	if(!exprium_define_variable(context->parser, "TRUE", true) &&
		!exprium_define_variable(context->parser, "FALSE", false) &&
		!exprium_define_variable(context->parser, "ON", true) &&
		!exprium_define_variable(context->parser, "OFF", false))
	{
		vl_destroy(context->logger);
		free(context);
		return NULL;
	}

	vl_log(context->logger, VL_IMPORTANT, "snaky_strings context successfully initialized!\n");

	return context;
}
void snaky_destroy(snaky_context *context)
{
	if(!context)
		return;

	vl_log(context->logger, VL_IMPORTANT, "snaky_strings context successfully destroyed!\n");

	exprium_destroy(context->parser);
	vl_destroy(context->logger);
	free(context);
}

int snaky_create_str(snaky_context *context, snaky_string *str, char *data)
{
	if(!context || !context->logger || !str || !data)
		return 0;

	// clear out old memory if necessary
	if(str->data)
		snaky_free_str(str);

	str->data = strdup(data);
	if(!str->data)
	{
		vl_log(context->logger, VL_ERROR, "Failed to create snaky_string! Memory allocation failed!\n");
		return 0;
	}
	str->len = strlen(data);
	// always one more byte to account for '\0'
	str->size = str->len + 1;

	return 1;
}
int snaky_prepare_str(snaky_context *context, snaky_string *str, size_t bytes)
{
	if(!context || !context->logger || !str)
		return 0;

	// clear out old memory if necessary
	if(str->data)
		snaky_free_str(str);

	str->data = calloc(bytes, sizeof(char));
	if(!str->data)
	{
		vl_log(context->logger, VL_ERROR, "Failed to prepare snaky_string! Memory allocation failed!\n");
		return 0;
	}
	str->len = 0;
	str->size = bytes;

	return 1;
}
void snaky_free_str(snaky_string *str)
{
	if(!str || !str->data)
		return;

	free(str->data);
	str->data = NULL;
	str->len = 0;
	str->size = 0;
}
int snaky_strcpy(snaky_context *context, snaky_string *dest, const char *src)
{
	if(!context || !context->logger || !dest || !src)
		return 0;

	// compare lengths of each string
	size_t curr_size = dest->size;
	size_t src_len = strlen(src);

	// src_len + 1 represents the total amount of bytes 'src' takes up
	if(src_len + 1 > curr_size)
	{
		// realloc necessary

		size_t bytes_needed = (src_len + 1) - curr_size;
		if(dest->size >= SIZE_MAX - bytes_needed)
		{
			vl_log(context->logger, VL_ERROR, "snaky_string size is too large! SIZE_MAX reached.\n");
			return 0;
		}
		size_t new_size = dest->size + bytes_needed;

		if(!snaky_realloc_str(context, dest, new_size))
			return 0;
	}

	// perform strcpy here:
	strcpy(dest->data, src);
	dest->len = strlen(dest->data);

	return 1;
}
int snaky_strcat(snaky_context *context, snaky_string *str, const char *s)
{
	if(!str || !s)
		return 0;

	size_t s_len = strlen(s);

	if(str->size + s_len >= str->size)
	{
		if(!snaky_realloc_str(context, str, str->size + s_len))
			return 0;
	}

	strcat(str->data, s);
	str->len = strlen(str->data);

	return 1;
}
int snaky_strequals(const snaky_string *str1, const snaky_string *str2)
{
	if(!str1 || !str2)
		return 0;

	return strcmp(str1->data, str2->data) == 0;
}
int snaky_realloc_str(snaky_context *context, snaky_string *str, size_t bytes)
{
	if(!context || !context->logger || !str)
		return 0;

	char *new_data = realloc(str->data, bytes);
	if(!new_data)
	{
		vl_log(context->logger, VL_ERROR, "Failed to reallocate snaky_string!\n");
		return 0;
	}
	str->data = new_data;
	str->size = bytes;
	str->len = strlen(str->data);

	return 1;
}

static const char *find_end_of_group(const char *start, char open, char close)
{
	size_t depth = 0;

	for(const char *p = start; *p; ++p)
	{
		if(*p == open)
			depth++;
		else if(*p == close)
		{
			depth--;

			// when the depth matches the starting depth, the end of the group is found
			if(depth == 0)
				// p will point to char directly after the matching closing character
				return p + 1;
		}
	}

	return NULL;
}
static const char *find_end_of_group_str(const char *start, const char *open, const char *close)
{
	// same logic as find_end_of_group(...):

	size_t depth = 0;

	size_t open_len = strlen(open);
	size_t close_len = strlen(close);

	for(const char *p = start; *p; ++p)
	{
		if(strncmp(p, open, open_len) == 0)
			depth++;
		else if(strncmp(p, close, close_len) == 0)
		{
			depth--;

			if(depth == 0)
				return p + close_len;
		}
	}

	return NULL;
}
static const char *find_end_of_str(const char *start)
{
	// the first char should be " or ', now move until the matching string marker is found
	bool search_for_double_quotes = false, search_for_single_quote = false;
	if(*start == DOUBLE_QUOTE)
		search_for_double_quotes = true;
	else if(*start == SINGLE_QUOTE)
		search_for_single_quote = true;
	else
		return NULL;

	for(const char *p = start; *p; ++p)
	{
		// skip any instances of '\"' or '\'' depending on current string marker
		if(*p == '\\')
		{
			if(*(p + 1) == '"' || *(p + 1) == '\'')
			{
				// skip the entire '\"' or '\''string
				p += 2;
				continue;
			}
		}
		else if((search_for_double_quotes && *p == '"') || (search_for_single_quote && *p == '\''))
		{
			// p will point to char directly after the matching closing character
			return p + 1;
		}
	}

	return NULL;
}

const char *snaky_find_end_of_array(const char *start)
{
	return find_end_of_group(start, ARR_OPENING, ARR_CLOSING);
}
const char *snaky_find_end_of_attribs(const char *start)
{
	return find_end_of_group_str(start, ATTRIB_STRING_OPENING, ATTRIB_STRING_CLOSING);
}

// skip all comments in a string until a valid char is reached
static void skip_comment(const char **str, size_t *out_num_spaces)
{
	// after moving to next char, check for a comment
	const char *comment_origin = *str;

	while(**str && strncmp(*str, COMMENT_CLOSING, COMMENT_CLOSING_LEN) != 0)
	{
		(*str)++;

		if(out_num_spaces)
			*out_num_spaces += 1;
	}

	if(!**str)
		return;

	// when the '*/' is found, skip those last 2 chars
	(*str) += 2;
	if(out_num_spaces)
		*out_num_spaces += 2;
}
// skip all comments but backwards
static void skip_comment_reverse(const char *str_origin, const char **str, size_t *out_num_spaces)
{
	const char *comment_origin = *str;

	while(*str != str_origin && strncmp(*str, COMMENT_CLOSING, COMMENT_CLOSING_LEN) != 0)
	{
		(*str)--;

		if(out_num_spaces)
			*out_num_spaces += 1;
	}

	if(*str == str_origin)
		return;

	// skip the '/*'
	(*str) -= 2;
	if(out_num_spaces)
		*out_num_spaces += 2;
}
void snaky_skip_whitespace(const char **iter, size_t *out_num_spaces)
{
	// reset num spaces to 0
	if(out_num_spaces)
		*out_num_spaces = 0;

	// skip all comments found
	while(strncmp(*iter, COMMENT_OPENING, COMMENT_OPENING_LEN) == 0)
		skip_comment(iter, out_num_spaces);

	// now skip all spaces, and comments found after those spaces
	while(**iter && isspace(**iter))
	{
		if(out_num_spaces)
			*out_num_spaces += 1;
		(*iter)++;

		// skip any comments found
		while(strncmp(*iter, COMMENT_OPENING, COMMENT_OPENING_LEN) == 0)
			skip_comment(iter, out_num_spaces);
	}
}
void snaky_skip_whitespace_reverse(const char *origin, const char **iter, size_t *out_num_spaces)
{
	if(out_num_spaces)
		*out_num_spaces = 0;

	while(*iter != origin && strncmp(*iter, COMMENT_CLOSING, COMMENT_CLOSING_LEN) == 0)
		skip_comment_reverse(origin, iter, out_num_spaces);

	while(*iter != origin && isspace(**iter))
	{
		if(out_num_spaces)
			*out_num_spaces += 1;
		(*iter)--;

		while(*iter != origin && strncmp(*iter, COMMENT_CLOSING, COMMENT_CLOSING_LEN) == 0)
			skip_comment_reverse(origin, iter, out_num_spaces);
	}
}

/*
   - 'start' should point to the first char in an attribute

   example: start = "attrib = VALUE;"

   add to total_len for every character until the next available
   attribute is found
*/
static void obtain_total_attrib_len(const char *start, snaky_attrib_info *out_info)
{
	if(out_info)
	{
		// 'start' always points to the first char in the attrib's name:
		out_info->name_pos = start;

		// IMPORTANT: reset the name_len value before adding to it!
		out_info->name_len = 0;

		const char *name_start = start;
		// move forward until first whitespace character or first ';' (the ';' is only included in case there is no value attached to the attribute)
		while(*name_start && !isspace(*name_start) && *name_start != ATTRIB_DELIM)
		{
			out_info->name_len++;
			name_start++;
		}

		// move forward until the end of the string or end of the attribute string
		while(*start && strncmp(start, ATTRIB_STRING_CLOSING, ATTRIB_STRING_CLOSING_LEN) != 0)
		{
			start++;
			out_info->total_len++;

			// if a ';' is found, now move forward until the next valid char, and break
			if(*start == ATTRIB_DELIM)
			{
				// skip the ';'
				start++;
				out_info->total_len++;

				// skip all whitespace
				size_t spaces = 0;
				snaky_skip_whitespace(&start, &spaces);
				// add to total len then break
				out_info->total_len += spaces;
				break;
			}
		}
	}
}
/*
   - 'start' should point to the character directly after the ':' character
   - 'out_jump' is how many characters are in between the last char in the attrib name and the '=' sign
*/
static void resolve_data_type(const char *start, size_t *out_jump, snaky_attrib_info *out_info)
{
	if(!out_info)
		return;

	// default to SNAKY_STRING
	out_info->data_type = SNAKY_STRING;

	const char *origin = start;

	size_t num_spaces = 0;

	// get number of spaces skipped:
	snaky_skip_whitespace(&start, &num_spaces);
	// add that to jump as well
	if(out_jump)
		*out_jump += num_spaces;

	// if the first char is a letter, skip to the ':'
	if(isalpha(*start))
	{
		while(*start && *start != DATA_TYPE_ASSIGNMENT)
			start++;
	}
	// if now on the ':', skip it
	if(*start == DATA_TYPE_ASSIGNMENT)
		start++;
	else
		return;

	// skip all whitespace after the ':'
	snaky_skip_whitespace(&start, &num_spaces);
	if(out_jump)
		*out_jump += num_spaces;

	// now find which data type the user provided
	if(strncmp(start, "char", 4) == 0)
	{
		out_info->data_type = EXPRIUM_CHAR;
		if(out_jump)
			*out_jump += 4;
	}
	else if(strncmp(start, "bool", 4) == 0)
	{
		out_info->data_type = EXPRIUM_BOOL;
		if(out_jump)
			*out_jump += 4;
	}
	else if(strncmp(start, "int", 3) == 0)
	{
		out_info->data_type = EXPRIUM_INT;
		if(out_jump)
			*out_jump += 3;
	}
	else if(strncmp(start, "uint", 4) == 0)
	{
		out_info->data_type = EXPRIUM_UINT;
		if(out_jump)
			*out_jump += 4;
	}
	else if(strncmp(start, "float", 5) == 0)
	{
		out_info->data_type = EXPRIUM_FLOAT;
		if(out_jump)
			*out_jump += 5;
	}
	else if(strncmp(start, "double", 6) == 0)
	{
		out_info->data_type = EXPRIUM_DOUBLE;
		if(out_jump)
			*out_jump += 6;
	}
	else if(strncmp(start, "array", 5) == 0)
	{
		out_info->data_type = SNAKY_ARRAY;
		if(out_jump)
			*out_jump += 5;
	}
	else if(strncmp(start, "string", 6) == 0)
	{
		out_info->data_type = SNAKY_STRING;
		if(out_jump)
			*out_jump += 6;
	}
	else if(strncmp(start, "obj", 6) == 0)
	{
		out_info->data_type = SNAKY_OBJECT;
		if(out_jump)
			*out_jump += 6;
	}
}
static void return_next_attrib_pos(const char *attribs_start, snaky_attrib_info *out_info)
{
	if(out_info)
	{
		const char *origin = attribs_start;

		// first find the start of the next entire attribute string
		while(*attribs_start && strncmp(attribs_start, ATTRIB_STRING_OPENING, ATTRIB_STRING_OPENING_LEN) != 0)
			attribs_start++;

		// when the first '{<' is found, that is the start pos of the next attribute string
		if(*attribs_start)
			out_info->next_object_pos = attribs_start;
		else
			out_info->next_object_pos = NULL;

		// reset iterator
		attribs_start = origin;

		// now find the start pos of just the first attribute after the current one:

		// first move past the end of the current one
		if(*attribs_start == ATTRIB_DELIM)
			attribs_start++;
		// skip any whitespace
		snaky_skip_whitespace(&attribs_start, NULL);
		// then that marks the beginning of the very next attribute
		if(*attribs_start)
			out_info->next_attrib_pos = attribs_start;
		else
			out_info->next_attrib_pos = NULL;
	}
}
static void obtain_pre_value_info(const char *start, snaky_attrib_info *out_info)
{
	obtain_total_attrib_len(start, out_info);
	resolve_data_type(start, NULL, out_info);
}
static void obtain_array_len(size_t *dimensions, size_t num_dimensions, snaky_attrib_info *out_info)
{
	// multiply all the dimensions
	float len = 1.0f;
	for(size_t d = 0; d < num_dimensions; ++d)
		len *= dimensions[d];
	out_info->array_len = len;
}

static void trim_trailing_whitespace_from_value(snaky_string *sbuffer, char *buffer)
{
	if(!sbuffer && !buffer)
		return;

	// only trim trailing whitespace when the value is not a string (example of a string: "..., str = "some string!!    ""):
	char *buf = sbuffer ? sbuffer->data : buffer;
	char *end_of_buf = buf + strlen(buf) - 1;

	// if a valid string, do not trim
	if((*buf == DOUBLE_QUOTE || *buf == SINGLE_QUOTE) && find_end_of_str(buf) != NULL)
		return;

	// otherwise, trim:

	// walk from end to the start, tracking all whitespace:
	while(end_of_buf != buf && isspace(*end_of_buf))
		end_of_buf--;

	// if whitespace was found, the pointers will not be equal
	if(end_of_buf != buf)
		*(end_of_buf + 1) = '\0';
}

static void collect_word(const char *str, char *buf, size_t buf_size)
{
	size_t i = 0;
	while(*str && *str != DATA_TYPE_ASSIGNMENT && !isspace(*str))
	{
		if(i + 1 >= buf_size)
			break;
		buf[i++] = *str++;
	}
	buf[i] = '\0';
}
static int match_word(const char **str, const char *str2, size_t str2_len)
{
	char buf[SNAKY_BUF_SIZE] = {0};
	collect_word(*str, buf, sizeof(buf));

	int match = strncmp(buf, str2, str2_len) == 0;

	if(!match)
		*str += strlen(buf);

	return match;
}

static int parse_dimensions(snaky_context *context, const char *str_origin, const char *attrib_name_pos, size_t attrib_name_len, size_t *out_dimensions, size_t *out_num_dimensions, snaky_attrib_info *out_info)
{
	*out_num_dimensions = 0;

	// track nested array info
	size_t comma_counts[SNAKY_MAX_ARR_DIMENSIONS] = {0};
	int has_elements[SNAKY_MAX_ARR_DIMENSIONS] = {0};

	// track dimension info
	size_t dimension_counts[SNAKY_MAX_ARR_DIMENSIONS] = {0};
	int dimension_seen[SNAKY_MAX_ARR_DIMENSIONS] = {0};

	// depth is used to track the current nested array
	size_t depth = 0;
	// max_depth tracks the most amount of nested arrays currently found
	size_t max_depth = 0;

	// start at the first char in the array's name (using out_info or the argument given)
	const char *array_start = out_info ? out_info->name_pos : attrib_name_pos;
	const char *p = array_start;
	// check for NULL
	if(!p)
	{
		vl_log(context->logger, VL_ERROR, "Failed to parse dimensions, the array starting position is NULL!\n");
		return 0;
	}

	while(*p && *p != ARR_OPENING)
		p++;
	snaky_skip_whitespace(&p, NULL);

	// parse dimensions and commas:
	while(*p)
	{
		snaky_skip_whitespace(&p, NULL);

		if(!*p)
		{
			vl_log(context->logger, VL_ERROR, "Unexpected termination of array string: '%s'!\n", array_start);
			return 0;
		}

		// when a new array is opened:
		if(*p == ARR_OPENING)
		{
			// make sure the max amount of dimensions is not crossed
			if(depth >= SNAKY_MAX_ARR_DIMENSIONS)
			{
				vl_log(context->logger, VL_ERROR, "Max number of array dimensions reached: '%s'!\n", array_start);
				return 0;
			}

			// when depth is at least 1, this array has elements
			if(depth > 0)
				has_elements[depth - 1] = 1;

			// reset counts and statuses for the new array
			comma_counts[depth] = 0;
			has_elements[depth] = 0;

			// a new array means depth must be incremented
			depth++;

			// if max depth is reached, make that depth the new max depth
			if(depth > max_depth)
				max_depth = depth;

			p++;
			continue;
		}

		// when a comma is encountered:
		if(*p == ARR_ELEM_DELIM)
		{
			// if no arrays have been found yet, error out
			if(depth == 0)
			{
				vl_log(context->logger, VL_ERROR, "Empty array encountered: '%s'!\n", array_start);
				return 0;
			}

			// the array at this depth gains a comma count
			comma_counts[depth - 1]++;

			p++;

			// if multiple commas are found, error out (every index must have a valid element)
			snaky_skip_whitespace(&p, NULL);
			if(*p == ARR_ELEM_DELIM)
			{
				vl_log(context->logger, VL_ERROR, "Empty element encountered: '%s'!\n", array_start);
				return 0;
			}
			continue;
		}

		// when a ']' is encountered:
		if(*p == ARR_CLOSING)
		{
			// if no arrays have been found yet, error out
			if(depth == 0)
			{
				vl_log(context->logger, VL_ERROR, "Empty array encountered: '%s'!\n", array_start);
				return 0;
			}

			// go back one level
			depth--;

			// count amount of elements in the array just parsed:
			size_t elem_count = 0;

			// if it had any elements:
			if(has_elements[depth])
				// the amount of elements is the amount of commas + 1
				elem_count = comma_counts[depth] + 1;

			if(dimension_seen[depth])
			{
				// enforce that every array has the same amount of elements:
				if(dimension_counts[depth] != elem_count)
				{
					vl_log(context->logger, VL_ERROR, "Array size does not match other dimensions: '%s'!\n", array_start);
					return 0;
				}
			}
			else
			{
				// save this dimension info for the parsed nested array
				dimension_counts[depth] = elem_count;
				dimension_seen[depth] = 1;
			}

			p++;

			// at the end of parsing, depth of 0 means all arrays were successfully parsed
			if(depth == 0)
			{
				// now copy the dimensions info into the output args:
				for(size_t i = 0; i < max_depth; ++i)
					out_dimensions[i] = dimension_counts[i];

				*out_num_dimensions = max_depth;

				return 1;
			}

			continue;
		}

		// on any other character, a depth of 0 means an element was encountered
		if(depth == 0)
			return 0;

		has_elements[depth - 1] = 1;

		p++;
	}

	if(!*p)
		vl_log(context->logger, VL_ERROR, "Failed to parse dimensions in array: '%s'!\n", array_start);

	return 0;
}

typedef const char *(*end_pos_func)(const char*);
static int prepare_parse_target_attrib(snaky_context *context, const char *origin, const char *start, const char *attrib_name, snaky_string *sbuffer, char *buffer, size_t buffer_size, snaky_attrib_info *out_info);
static int parse_value(snaky_context *context, const char *str_origin, const char *value_start, snaky_string *sbuffer, char *buffer, size_t buffer_size, end_pos_func end_pos_fn, snaky_attrib_info *out_info)
{
	const char *end_pos = NULL;
	if(end_pos_fn)
		end_pos = end_pos_fn(value_start);
	else
	{
		const char *value_start_copy_origin = value_start;
		const char *value_start_copy = value_start;

		while(*value_start_copy && strncmp(value_start_copy, ATTRIB_STRING_CLOSING, ATTRIB_STRING_CLOSING_LEN) != 0 && *value_start_copy != ATTRIB_DELIM)
			// move end_pos pointer
			end_pos = value_start_copy++;

		// make sure to skip to the actual ending char (',' or '>')
		end_pos++;
		if(!*value_start_copy)
		{
			vl_log(context->logger, VL_ERROR, "Unexpected termination of string while parsing value: '%s'\n", value_start_copy_origin);
			return 0;
		}
	}

	if(out_info)
	{
		out_info->value_start_pos = value_start;
		out_info->value_end_pos = end_pos;

		// see if the value is an array
		if(end_pos_fn == snaky_find_end_of_array)
		{
			size_t dimensions[SNAKY_MAX_ARR_DIMENSIONS] = {0};
			size_t num_dimensions = 0;
			if(!parse_dimensions(context, str_origin, out_info->name_pos, out_info->name_len, dimensions, &num_dimensions, out_info))
				return 0;

			obtain_array_len(dimensions, num_dimensions, out_info);
		}
	}

	size_t i = 0;
	while(*value_start && value_start != end_pos)
	{
		if(sbuffer)
		{
			if(i + 1 >= sbuffer->size)
			{
				if(!snaky_realloc_str(context, sbuffer, sbuffer->size + STR_CAPACITY_INCREASE))
					return 0;
			}
		}
		else if(buffer && buffer_size > 0)
			if(i + 1 >= buffer_size)
				break;

		char next = *value_start++;

		if(sbuffer)
			sbuffer->data[i++] = next;
		else if(buffer && buffer_size > 0)
			buffer[i++] = next;
	}

	if(sbuffer)
		sbuffer->data[i] = '\0';
	else if(buffer && buffer_size > 0)
		buffer[i] = '\0';

	// see if trailing whitespace should be removed from value (example: "..., end_value = 827    >")
	trim_trailing_whitespace_from_value(sbuffer, buffer);

	// if next start pos queried, return it
	return_next_attrib_pos(value_start, out_info);

	// as long as the value returned is another attribute, re-parse it
	while(prepare_parse_target_attrib(context, str_origin, str_origin, sbuffer ? sbuffer->data : buffer, sbuffer, buffer, buffer_size, out_info));
	return 1;
}
static int find_array_element(const char *array_start, const char *array_end, const int *indices, size_t num_indices, size_t depth, const char **out_elem_start)
{
	// this function tracks depth levels between nested arrays and finds the desired element:

	if(depth >= num_indices)
		return 0;

	const char *p = array_start + 1;
	size_t curr_index = 0;

	while(p < array_end)
	{
		snaky_skip_whitespace(&p, NULL);

		if(p >= array_end)
			break;

		const char *elem_start = p;
		const char *elem_end = NULL;

		// when a new array is opened:
		if(*p == ARR_OPENING)
		{
			size_t depth = 0;

			do
			{
				// track nested arrays within that first array:
				if(*p == ARR_OPENING)
					depth++;
				else if(*p == ARR_CLOSING)
					depth--;

				p++;
			}
			while(p < array_end && depth > 0);

			// if the depth is mismatched, error out
			if(depth != 0)
				return 0;

			// new elem_end is end of that last parsed array
			elem_end = p - 1;
		}
		// when the current char is not the start of a new array:
		else
		{
			// go to the end of the next full element (counts nested arrays too)
			while(p < array_end && *p != ARR_ELEM_DELIM && *p != ARR_CLOSING)
				p++;

			elem_end = p - 1;

			// trim trailing whitespace on elem_end
			while(elem_end >= elem_start && isspace(*elem_end))
				elem_end--;
		}

		// do not allow negative indices
		if(indices[depth] < 0)
			return 0;

		// when the indices match:
		if(curr_index == (size_t) indices[depth])
		{
			// if depth matches the exact number of indices, a single element is being parsed
			if(depth + 1 == num_indices)
			{
				*out_elem_start = elem_start;
				return 1;
			}

			// otherwise, a nested array will be parsed:
			if(*elem_start != ARR_OPENING)
				return 0;

			// recursively locate the desired element or nested array:
			return find_array_element(elem_start, elem_end, indices, num_indices, depth + 1, out_elem_start);
		}

		curr_index++;

		p = elem_end + 1;

		snaky_skip_whitespace(&p, NULL);

		if(p < array_end && *p == ARR_ELEM_DELIM)
			p++;
	}

	return 0;
}
static int parse_array_element(snaky_context *context, const char *str_origin, const char *array_start, const char *array_end, const char *elem_start, snaky_string *sbuffer, char *buffer, size_t buffer_size, snaky_attrib_info *out_info)
{
	// save original pos of array
	const char *array_origin = array_start;

	// push array_end back until a non ']' char is found
	array_end--;
	while(*array_end && *array_end == ARR_CLOSING)
		array_end--;
	// push end pointer one slot forward so last element is fully parsed
	array_end++;

	// see if the array is empty (user declared like '[]' or with whitespace: '[   ]')
	array_start++;
	snaky_skip_whitespace(&array_start, NULL);
	if(array_start == array_end)
	{
		vl_log(context->logger, VL_ERROR, "An empty array was encountered, cannot parse elements! String: '%s'!\n", str_origin);
		return 0;
	}

	// current value start of an array is always the opening '['
	if(out_info)
		out_info->value_start_pos = array_start;

	// move array_start to the position of the element within the array
	array_start = elem_start;

	/*
	   if the beginning of the array is another array, see if the
	   parsed element should be a nested array
	*/
	if(*array_start == ARR_OPENING)
	{
		// copy the entire nested array into the chosen buffer
		const char *nested_array_end = snaky_find_end_of_array(array_start);
		if(!nested_array_end)
		{
			vl_log(context->logger, VL_ERROR, "No end of array found: '%s'!\n", array_start);
			return 0;
		}

		size_t i = 0;
		while(*array_start && array_start != nested_array_end)
		{
			if(sbuffer)
			{
				if(i + 1 >= sbuffer->size)
				{
					if(!snaky_realloc_str(context, sbuffer, sbuffer->size + STR_CAPACITY_INCREASE))
						return 0;
				}
			}
			else if(buffer && buffer_size > 0)
				if(i + 1 >= buffer_size)
					break;

			char next = *array_start++;

			if(sbuffer)
				sbuffer->data[i++] = next;
			else if(buffer && buffer_size > 0)
				buffer[i++] = next;
		}

		if(sbuffer)
			sbuffer->data[i] = '\0';
		else if(buffer && buffer_size > 0)
			buffer[i] = '\0';

		// obtain next attribute pos
		return_next_attrib_pos(array_origin, out_info);

		return 1;
	}

	// parse current value until the next array elem delimiter is found
	size_t i = 0;
	while(*array_start && array_start != array_end && *array_start != ARR_ELEM_DELIM && *array_start != ARR_CLOSING)
	{
		// copy all the contents in this subregion of the array
		if(sbuffer)
		{
			if(i + 1 >= sbuffer->size)
			{
				if(!snaky_realloc_str(context, sbuffer, sbuffer->size + STR_CAPACITY_INCREASE))
					return 0;
			}
		}
		else if(buffer && buffer_size > 0)
			if(i + 1 >= buffer_size)
				break;

		// get next char in original string
		char next = *array_start++;

		if(sbuffer)
			sbuffer->data[i++] = next;
		else if(buffer && buffer_size > 0)
			buffer[i++] = next;
	}

	if(sbuffer)
		sbuffer->data[i] = '\0';
	else if(buffer && buffer_size > 0)
		buffer[i] = '\0';

	// obtain next attribute pos (note that this is not the next element pos within the array, but the next attribute)
	return_next_attrib_pos(array_origin, out_info);

	return 1;
}

// either parse an array, string, object, or just any generic value
static int parse_arr_str_obj_value(snaky_context *context, const char *str_origin, const char *attribs_start, snaky_string *sbuffer, char *buffer, size_t buffer_size, snaky_attrib_info *out_info)
{
	// determine if a nested attribute or string is given
	if(*attribs_start == ARR_OPENING)
	{
		if(out_info)
			out_info->data_type = SNAKY_ARRAY;
		return parse_value(context, str_origin, attribs_start, sbuffer, buffer, buffer_size, snaky_find_end_of_array, out_info);
	}
	else if(*attribs_start == DOUBLE_QUOTE || *attribs_start == SINGLE_QUOTE)
	{
		if(out_info)
			out_info->data_type = SNAKY_STRING;
		return parse_value(context, str_origin, attribs_start, sbuffer, buffer, buffer_size, find_end_of_str, out_info);
	}
	else if(strncmp(attribs_start, ATTRIB_STRING_OPENING, ATTRIB_STRING_OPENING_LEN) == 0)
	{
		if(out_info)
			out_info->data_type = SNAKY_OBJECT;
		return parse_value(context, str_origin, attribs_start, sbuffer, buffer, buffer_size, snaky_find_end_of_attribs, out_info);
	}

	return parse_value(context, str_origin, attribs_start, sbuffer, buffer, buffer_size, NULL, out_info);
}
// determines if an attribute is undefined and if so, return 'UNDEF' as the value
static int parse_undef(snaky_context *context, const char *attribs_start, snaky_string *sbuffer, char *buffer, size_t buffer_size, snaky_attrib_info *out_info)
{
	// if no value found, use UNDEF for undefined
	if(*attribs_start == ATTRIB_DELIM)
	{
		if(sbuffer)
			snaky_strcpy(context, sbuffer, SNAKY_UNDEF);
		else if(buffer && buffer_size > 0)
			snprintf(buffer, buffer_size, SNAKY_UNDEF);
		return_next_attrib_pos(attribs_start, out_info);
		return 1;
	}

	return 0;
}
// if using a snaky_string, 'sbuffer' won't be NULL, but if using a normal stack-allocated buffer, it will be NULL
static int parse_target_attrib(snaky_context *context, const char *str_origin, const char *attribs_start, const char *attrib_name, size_t attrib_len, snaky_string *sbuffer, char *buffer, size_t buffer_size, snaky_attrib_info *out_info)
{
	// first of all, obtain any pre-value info
	obtain_pre_value_info(attribs_start, out_info);

	snaky_skip_whitespace(&attribs_start, NULL);

	while(*attribs_start && *attribs_start != '=' && *attribs_start != ATTRIB_DELIM)
		attribs_start++;

	if(!*attribs_start)
	{
		vl_log(context->logger, VL_ERROR, "Expected '=' or '%c' after attribute: '%s'!\n", ATTRIB_DELIM, attrib_name);
		return 0;
	}

	if(parse_undef(context, attribs_start, sbuffer, buffer, buffer_size, out_info))
		return 1;

	// go to the character after the '='
	attribs_start++;
	snaky_skip_whitespace(&attribs_start, NULL);

	if(!*attribs_start)
	{
		vl_log(context->logger, VL_ERROR, "Unexpected termination of attribute string: '%s'!\n", str_origin);
		return 0;
	}

	return parse_arr_str_obj_value(context, str_origin, attribs_start, sbuffer, buffer, buffer_size, out_info);
}
// turn a multidimensional index into a linear index
static int get_linear_index(snaky_context *context, const char *str_origin, const char **index_values, size_t num_indices, size_t *dimensions, size_t num_dimensions, size_t *out_index, char *out_error_msg_buf, size_t out_error_msg_buf_size)
{
	// default to index 0
	*out_index = 0;

	// make sure invalid array elements won't be read later
	if(num_indices == 0 || num_indices > num_dimensions)
	{
		snprintf(out_error_msg_buf, out_error_msg_buf_size, "invalid number of indices or dimensions");
		return 0;
	}

	// parse each individual index and add to final_index
	size_t final_index = 0;
	for(size_t i = 0; i < num_indices; ++i)
	{
		int idx = 0;
		if(!exprium_eval(context->parser, index_values[i], EXPRIUM_INT, &idx))
		{
			snprintf(out_error_msg_buf, out_error_msg_buf_size, "failed to convert '%s' to an integer", index_values[i]);
			return 0;
		}

		// TODO add a way to make sure 'idx' doesn't exceed the max index available (out of bounds error)
		if(idx < 0)
		{
			snprintf(out_error_msg_buf, out_error_msg_buf_size, "index '%s' is negative", index_values[i]);
			return 0;
		}

		if(dimensions[i] == 0)
		{
			snprintf(out_error_msg_buf, out_error_msg_buf_size, "invalid dimension count");
			return 0;
		}

		if(final_index > (SIZE_MAX - (size_t) idx) / dimensions[i])
		{
			snprintf(out_error_msg_buf, out_error_msg_buf_size, "resolved index exceeds SIZE_MAX");
			return 0;
		}

		final_index = final_index * dimensions[i] + (size_t) idx;
	}

	*out_index = final_index;
	return 1;
}
// turn a linear index into a multidimensional index
static int get_multidimensional_index(snaky_context *context, const char *str_origin, size_t index, size_t *dimensions, size_t num_dimensions, char *out_result, size_t out_result_size, char *out_error_msg_buf, size_t out_error_msg_buf_size)
{
	if(num_dimensions == 0 || !dimensions)
	{
		vl_log(context->logger, VL_ERROR, "Failed to parse linear index: invalid dimensions!\n");
		out_result[0] = '\0';
		return 0;
	}

	size_t indices[SNAKY_MAX_ARR_DIMENSIONS] = {0};
	size_t final_index = index;

	for(size_t d = num_dimensions; d > 0; --d)
	{
		size_t dim_size = dimensions[d - 1];
		if(dim_size == 0)
		{
			vl_log(context->logger, VL_ERROR, "Dimension size cannot be 0!\n");
			return 0;
		}

		indices[d - 1] = final_index % dim_size;
		final_index /= dim_size;
	}

	size_t pos = 0;
	out_result[0] = '\0';
	for(size_t d = 0; d < num_dimensions && pos < out_result_size; ++d)
		pos += (size_t) snprintf(out_result + pos, out_result_size - pos, "[%zu]", indices[d]);

	return 1;
}
static int parse_array_subscript(snaky_context *context, const char *const str_origin, const char *const array, snaky_string *sbuffer, char *buffer, size_t buffer_size, snaky_attrib_info *out_info)
{
	char index_values[SNAKY_MAX_ARR_DIMENSIONS][SNAKY_BUF_SIZE] = {0};
	size_t num_indices = 0;

	char index[SNAKY_BUF_SIZE] = {0};
	size_t index_iter = 0;
	for(const char *s = array; *s; ++s)
	{
		if(*s == ARR_OPENING)
		{
			s++;

			while(*s && *s != ARR_CLOSING)
			{
				if(index_iter + 1 >= sizeof(index))
					break;
				index[index_iter++] = *s++;
			}

			index[index_iter] = '\0';

			strcpy(index_values[num_indices++], index);

			index_iter = 0;
		}
	}

	if(num_indices > 0)
	{
		size_t actual_array_len = 0;
		for(const char *s = array; *s; ++s)
		{
			if(*s == ARR_OPENING)
				break;
			actual_array_len++;
		}

		const char *index_values_ptr[num_indices];
		for(size_t i = 0; i < num_indices; ++i)
			index_values_ptr[i] = index_values[i];

		size_t dimensions[SNAKY_MAX_ARR_DIMENSIONS] = {0};
		size_t num_dimensions = 0;
		if(!parse_dimensions(context, str_origin, array, actual_array_len, dimensions, &num_dimensions, out_info))
			return 0;

		// return array length
		if(out_info)
			obtain_array_len(dimensions, num_dimensions, out_info);

		char error_msg_buf[SNAKY_BUF_SIZE] = {0};
		size_t index = 0;
		if(!get_linear_index(context, str_origin, index_values_ptr, num_indices, dimensions, num_dimensions, &index, error_msg_buf, sizeof(error_msg_buf)))
		{
			vl_log(context->logger, VL_ERROR, "Failed to parse index: %s for array '%s'!\n", error_msg_buf, array);
			return 0;
		}

		// now find the array in the original string
		for(const char *a = str_origin; *a; ++a)
		{
			if(strncmp(a, array, actual_array_len) == 0)
			{
				while(*a && *a != ARR_OPENING && strncmp(a, ATTRIB_STRING_OPENING, ATTRIB_STRING_OPENING_LEN) != 0)
					a++;
				if(!*a)
				{
					vl_log(context->logger, VL_ERROR, "Unexpected termination of string: '%s'!\n", array);
					return 0;
				}
				if(strncmp(a, ATTRIB_STRING_OPENING, ATTRIB_STRING_OPENING_LEN) == 0)
				{
					vl_log(context->logger, VL_ERROR, "Array elements cannot be parsed yet, a nested attribute string was encountered: '%s'!\n", a);
					return 0;
				}

				const char *array_start = a;

				const char *array_end = snaky_find_end_of_array(array_start);
				if(!array_end)
				{
					vl_log(context->logger, VL_ERROR, "No end of array found: '%s'!\n", array_start);
					return 0;
				}

				int real_indices[num_indices];
				for(size_t i = 0; i < num_indices; ++i)
				{
					if(!exprium_eval(context->parser, index_values[i], EXPRIUM_INT, &real_indices[i]) || real_indices[i] < 0)
					{
						vl_log(context->logger, VL_ERROR, "Failed to parse index: '%s'!\n", index_values[i]);
						return 0;
					}
				}

				const char *elem_start = NULL;
				if(!find_array_element(array_start, array_end, real_indices, num_indices, 0, &elem_start))
				{
					vl_log(context->logger, VL_ERROR, "Failed to locate array element: '%s'!\n", array);
					return 0;
				}

				if(!parse_array_element(context, str_origin, array_start, array_end, elem_start, sbuffer, buffer, buffer_size, out_info))
				{
					vl_log(context->logger, VL_ERROR, "Failed to parse array '%s' in string: '%s'!\n", array, str_origin);
					return 0;
				}

				// as long as the element is another attribute, re-parse it
				while(prepare_parse_target_attrib(context, str_origin, str_origin, sbuffer ? sbuffer->data : buffer, sbuffer, buffer, buffer_size, out_info));
				return 1;
			}
		}
	}

	return 0;
}
static bool is_string(const char *str)
{
	if(!str)
		return false;

	// make sure string starts with '"'
	bool valid_start = *str && (*str == DOUBLE_QUOTE || *str == SINGLE_QUOTE);

	// find the matching '}'
	const char *end_pos = find_end_of_str(str);

	// if all those are true, then it's a string
	return valid_start && end_pos != NULL;
}
static int prepare_parse_target_attrib(snaky_context *context, const char *origin, const char *start, const char *attrib_name, snaky_string *sbuffer, char *buffer, size_t buffer_size, snaky_attrib_info *out_info)
{
	size_t attrib_len = attrib_name ? strlen(attrib_name) : 0;

	if(!origin || strlen(origin) == 0 || !start || strlen(start) == 0 || !attrib_name || attrib_len == 0)
		return 0;

	// see if resolved attrib name is invalid (starts with number of symbol)
	if(!isalpha(*attrib_name) && !is_string(attrib_name))
		return 0;

	// see if user is trying to find a nested attribute :
	char chained_attribs[SNAKY_MAX_CHAINED_ATTRIBS][SNAKY_BUF_SIZE] = {0};
	size_t num_chained_attribs = 0;

	char chained_attrib[SNAKY_BUF_SIZE] = {0};
	size_t chained_attrib_iter = 0;
	bool at_least_one_chained_attrib_found = false;
	for(const char *p = attrib_name; *p; ++p)
	{
		if(chained_attrib_iter + 1 >= sizeof(chained_attrib))
			break;

		// if a space is found, stop parsing chained attribs (chained attribs must be chained together with no whitespace)
		if(isspace(*p))
		{
			// reset all chained attrib data just in case some were already parsed
			at_least_one_chained_attrib_found = false;
			num_chained_attribs = 0;
			break;
		}

		// check for a '.' which means the current chained attrib has ended
		if(*p == CHAINED_ATTRIB_DELIM)
		{
			// if no more rows, error out
			if(num_chained_attribs >= SNAKY_MAX_CHAINED_ATTRIBS)
			{
				vl_log(context->logger, VL_ERROR, "Max number of chained attributes reached in targeted nested attribute string: '%s'\n", attrib_name);
				return 0;
			}

			// end the current chained attrib
			chained_attrib[chained_attrib_iter] = '\0';

			// otherwise, add the new chained attrib to the array
			strcpy(chained_attribs[num_chained_attribs++], chained_attrib);

			// reset data for next chained attrib
			chained_attrib_iter = 0;

			// signal that at least one period was found
			at_least_one_chained_attrib_found = true;

			continue;
		}

		// if not on a '.' yet, add the current char to the current chained attrib array
		chained_attrib[chained_attrib_iter++] = *p;

		// if the next char is the null terminator and at least one other field was found, end the last chained attrib
		if(*(p + 1) == '\0' && at_least_one_chained_attrib_found)
		{
			// same logic as for when the '.' is found:

			if(num_chained_attribs >= SNAKY_MAX_CHAINED_ATTRIBS)
			{
				vl_log(context->logger, VL_ERROR, "Max number of chained attributes reached in targeted nested attribute string: '%s'\n", attrib_name);
				return 0;
			}

			chained_attrib[chained_attrib_iter] = '\0';

			strcpy(chained_attribs[num_chained_attribs++], chained_attrib);

			chained_attrib_iter = 0;

			continue;
		}
	}

	// see if any chained attribs were parsed
	size_t curr_chained_attrib = 0;
	snaky_attrib_info cursor_info = {0};
	if(num_chained_attribs > 0)
	{
		// and if so, iterate over the string and find each chained attrib and parse until the final one is found
		for(const char *p = start; *p; ++p)
		{
			// when the number of chained attribs match, that means the last chained attrib was parsed successfully
			if(curr_chained_attrib >= num_chained_attribs)
				return 1;

			const char *chained_attrib = chained_attribs[curr_chained_attrib];
			size_t chained_attrib_len = strlen(chained_attrib);

			// if the chained attrib uses an array subscript operator, parse accordingly
			if(parse_array_subscript(context, origin, chained_attrib, sbuffer, buffer, buffer_size, out_info))
			{
				while(prepare_parse_target_attrib(context, origin, origin, sbuffer ? sbuffer->data : buffer, sbuffer, buffer, buffer_size, out_info));
				return 1;
			}

			// when the chained attrib is encountered:
			if(match_word(&p, chained_attrib, chained_attrib_len))
			{
				// see if the chained attrib is the self keyword
				if(strcmp(chained_attrib, SELF_KEYWORD) == 0)
				{
					// the self keyword must be the first chained attrib
					if(curr_chained_attrib != 0)
					{
						vl_log(context->logger, VL_ERROR, "The '%s' keyword must be the first attribute in an attribute chain: '%s'!\n", SELF_KEYWORD, attrib_name);
						return 0;
					}

					// reset chained_attrib_len to 0
					chained_attrib_len = 0;

					// when the self keyword is found, walk back to the very last object before the self keyword
					while(p != origin && strncmp(p, ATTRIB_STRING_OPENING, ATTRIB_STRING_OPENING_LEN) != 0)
						p--;

					// now p points to the first instance of '{<' before the self keyword was found

					// walk back until the '=' is found
					while(p != origin && *p != '=')
						p--;

					// skip '='
					p--;

					snaky_skip_whitespace_reverse(origin, &p, NULL);

					// now walk back until the first space character is found, and that is the new chained attrib replacing the self keyword
					while(p != origin && !isspace(*p))
					{
						// the new chained_attrib_len becomes the actual object's name
						chained_attrib_len++;
						p--;
					}
					// add one to go back to the first char in the attrib name
					p++;
				}
				else if(strcmp(chained_attrib, PARENT_KEYWORD) == 0)
				{
					// reset chained_attrib_len to 0
					chained_attrib_len = 0;

					// when the parent keyword is found, walk back to the 2nd last object before the parent keyword
					while(p != origin && strncmp(p, ATTRIB_STRING_OPENING, ATTRIB_STRING_OPENING_LEN) != 0)
						p--;
					if(p == origin)
					{
						vl_log(context->logger, VL_ERROR, "Cannot access a parent object in this string: '%s'!\n", origin);
						return 0;
					}
					p--;
					while(p != origin && strncmp(p, ATTRIB_STRING_OPENING, ATTRIB_STRING_OPENING_LEN) != 0)
						p--;

					// now p points to the 2nd last '{<' before the parent keyword was found

					// walk back until the '=' is found
					while(p != origin && *p != '=')
						p--;

					// skip '='
					p--;

					snaky_skip_whitespace_reverse(origin, &p, NULL);

					// now walk back until the first space character is found, and that is the new chained attrib replacing the parent keyword
					while(p != origin && !isspace(*p))
					{
						// the new chained_attrib_len becomes the parent's name
						chained_attrib_len++;
						p--;
					}
					// add one to go back to the first char in the parent name
					p++;
				}

				// obtain attrib info:
				obtain_pre_value_info(p, out_info);

				// move to next chained attrib in the list of chained attribs
				curr_chained_attrib++;

				// move p to end of the current chained attrib
				p += chained_attrib_len;

				// now go to the start of the chained attrib value
				snaky_skip_whitespace(&p, NULL);

				// if just ';' is found, then the value is UNDEF
				if(parse_undef(context, p, sbuffer, buffer, buffer_size, out_info))
					return 1;

				if(*p == '=')
				{
					p++;
					snaky_skip_whitespace(&p, NULL);

					if(!parse_arr_str_obj_value(context, origin, p, sbuffer, buffer, buffer_size, out_info ? out_info : &cursor_info))
					{
						vl_log(context->logger, VL_ERROR, "Failed to parse chained attribute: '%s' in string: '%s'!\n", chained_attrib, origin);
						return 0;
					}

					// when a value is successfully parsed, move 'p' to the value start pos in 'cursor_info'
					p = out_info ? out_info->value_start_pos : cursor_info.value_start_pos;
				}

				if(!*p)
				{
					vl_log(context->logger, VL_ERROR, "Unexpected termination of string! Failed to find chained attribute '%s' in string: '%s'!\n", chained_attrib, origin);
					return 0;
				}
			}
		}

		return 0;
	}

	// see if user searching for a value within an array (requires '[N]' in 'attrib_name')
	if(parse_array_subscript(context, origin, attrib_name, sbuffer, buffer, buffer_size, out_info))
	{
		while(prepare_parse_target_attrib(context, origin, origin, sbuffer ? sbuffer->data : buffer, sbuffer, buffer, buffer_size, out_info));
		return 1;
	}

	// track where the current attrib string ends
	const char *curr_attrib_string_end = NULL;

	for(const char *p = start; *p; ++p)
	{
		// get char
		char c = *p;

		// exit an attrib string when the matching '}>' is found
		if(p == curr_attrib_string_end)
		{
			curr_attrib_string_end = NULL;
			// skip the end of the attrib string
			p += ATTRIB_STRING_CLOSING_LEN;
			continue;
		}

		// if an attribute string is encountered:
		if(strncmp(p, ATTRIB_STRING_OPENING, ATTRIB_STRING_OPENING_LEN) == 0)
		{
			// if not currently in an attribute string, enter this one
			if(!curr_attrib_string_end)
			{
				// now the parser is in an attribute string
				curr_attrib_string_end = snaky_find_end_of_attribs(p);
				if(!curr_attrib_string_end)
				{
					vl_log(context->logger, VL_ERROR, "Expected end of attribute string: '%s'!\n", p);
					return 0;
				}
			}

			// compare the attribute with the target attribute
			const char *attribs_start = p + ATTRIB_STRING_OPENING_LEN;

			snaky_skip_whitespace(&attribs_start, NULL);

			if(!*attribs_start)
			{
				vl_log(context->logger, VL_ERROR, "Unexpected termination of attribute string: '%s'!\n", origin);
				return 0;
			}

			if(match_word(&attribs_start, attrib_name, attrib_len))
				return parse_target_attrib(context, origin, attribs_start, attrib_name, attrib_len, sbuffer, buffer, buffer_size, out_info);

			continue;
		}

		// parse all subsequent attributes in an attrib string
		if(c == ATTRIB_DELIM && curr_attrib_string_end)
		{
			// same logic as above
			const char *attribs_start = p + 1;

			// skip whitespace
			snaky_skip_whitespace(&attribs_start, NULL);

			if(!*attribs_start)
			{
				vl_log(context->logger, VL_ERROR, "Unexpected termination of attribute string: '%s'!\n", origin);
				return 0;
			}

			if(match_word(&attribs_start, attrib_name, attrib_len))
				return parse_target_attrib(context, origin, attribs_start, attrib_name, attrib_len, sbuffer, buffer, buffer_size, out_info);

			continue;
		}
	}

	return 0;
}
int snaky_read_target_attrib_buf(snaky_context *context, const char *origin, const char *start, const char *attrib_name, char *buffer, size_t buffer_size, snaky_attrib_info *out_info)
{
	return prepare_parse_target_attrib(context, origin, start, attrib_name, NULL, buffer, buffer_size, out_info);
}
int snaky_read_target_attrib_str(snaky_context *context, const char *origin, const char *start, const char *attrib_name, snaky_string *buffer, snaky_attrib_info *out_info)
{
	return prepare_parse_target_attrib(context, origin, start, attrib_name, buffer, NULL, 0, out_info);
}

static int parse_attrib(snaky_context *context, const char *str_origin, const char *attribs_start, snaky_string *name_str, snaky_string *value_str, char *name_buffer, size_t name_buffer_size, char *value_buffer, size_t value_buffer_size, snaky_attrib_info *out_info)
{
	obtain_pre_value_info(attribs_start, out_info);

	snaky_skip_whitespace(&attribs_start, NULL);

	// 'attribs_start' points to the first char in the attrib name
	size_t i = 0;
	bool data_type_resolved = false;
	while(*attribs_start && *attribs_start != '=' && *attribs_start != ATTRIB_DELIM && *attribs_start != DATA_TYPE_ASSIGNMENT && strncmp(attribs_start, ATTRIB_STRING_CLOSING, ATTRIB_STRING_CLOSING_LEN) != 0)
	{
		if(name_str)
		{
			if(i + 1 >= name_str->size)
			{
				if(!snaky_realloc_str(context, name_str, name_str->size + STR_CAPACITY_INCREASE))
					return 0;
			}
		}
		else if(name_buffer && name_buffer_size > 0)
		{
			if(i + 1 >= name_buffer_size)
			{
				vl_log(context->logger, VL_WARNING, "Name buffer isn't large enough: size = %zu!\n", name_buffer_size);
				break;
			}
		}

		char next = *attribs_start++;

		if(name_str)
			name_str->data[i++] = next;
		else if(name_buffer && name_buffer_size > 0)
			name_buffer[i++] = next;
	}

	if(name_str)
		name_str->data[i] = '\0';
	else if(name_buffer && name_buffer_size > 0)
		name_buffer[i] = '\0';

	// remove trailing whitespace from name string
	char *buf = name_str ? name_str->data : name_buffer;
	char *end_of_buf = buf + strlen(buf) - 1;

	while(end_of_buf != buf && isspace(*end_of_buf))
		end_of_buf--;

	// if whitespace was found, the pointers will not be equal
	if(end_of_buf != buf)
		*(end_of_buf + 1) = '\0';

	// if no value found, just ';', use UNDEF for undefined value
	if(parse_undef(context, attribs_start, value_str, value_buffer, value_buffer_size, out_info))
		return 1;

	if(!*attribs_start)
	{
		vl_log(context->logger, VL_ERROR, "Expected '=' after attribute: '%s'!\n", name_buffer ? name_buffer : name_str->data);
		return 0;
	}

	// find the '=' for this attrib name
	while(*attribs_start && *attribs_start != '=')
		attribs_start++;

	// if '=' was found, skip it
	attribs_start++;

	// skip all whitespace:
	snaky_skip_whitespace(&attribs_start, NULL);

	if(!*attribs_start)
	{
		vl_log(context->logger, VL_ERROR, "Unexpected termination of attribute string: '%s'!\n", str_origin);
		return 0;
	}

	return parse_arr_str_obj_value(context, str_origin, attribs_start, value_str, value_buffer, value_buffer_size, out_info);
}
static int prepare_parse_attrib(snaky_context *context, const char *origin, const char *start, snaky_string *name_str, snaky_string *value_str, char *name_buffer, size_t name_buffer_size, char *value_buffer, size_t value_buffer_size, snaky_attrib_info *out_info)
{
	if(!origin || strlen(origin) == 0 || !start || strlen(start) == 0)
		return 0;

	// track where the current attrib string ends
	const char *curr_attrib_string_end = NULL;

	for(const char *p = start; *p; ++p)
	{
		// get char
		char c = *p;

		// see if the first char in the string is just a letter
		if(isalpha(c))
			return parse_attrib(context, origin, p, name_str, value_str, name_buffer, name_buffer_size, value_buffer, value_buffer_size, out_info);

		// exit an attrib string when '}>' is found
		if(p == curr_attrib_string_end)
		{
			curr_attrib_string_end = NULL;
			// skip the end of the attrib string
			p += ATTRIB_STRING_CLOSING_LEN;
			continue;
		}

		// if an attribute string is encountered:
		if(strncmp(p, ATTRIB_STRING_OPENING, ATTRIB_STRING_OPENING_LEN) == 0)
		{
			// if not currently in an attribute string, enter this one
			if(!curr_attrib_string_end)
			{
				curr_attrib_string_end = snaky_find_end_of_attribs(p);
				if(!curr_attrib_string_end)
				{
					vl_log(context->logger, VL_ERROR, "Expected end of attribute string: '%s'!\n", p);
					return 0;
				}
			}

			const char *attribs_start = p + ATTRIB_STRING_OPENING_LEN;

			snaky_skip_whitespace(&attribs_start, NULL);

			if(!*attribs_start)
			{
				vl_log(context->logger, VL_ERROR, "Unexpected termination of attribute string: '%s'!\n", origin);
				return 0;
			}

			return parse_attrib(context, origin, attribs_start, name_str, value_str, name_buffer, name_buffer_size, value_buffer, value_buffer_size, out_info);
		}

		// parse the very next attrib found
		if(c == ATTRIB_DELIM && curr_attrib_string_end)
		{
			const char *attribs_start = p + 1;

			snaky_skip_whitespace(&attribs_start, NULL);

			if(*attribs_start)
			{
				vl_log(context->logger, VL_ERROR, "Unexpected termination of attribute string: '%s'!\n", origin);
				return 0;
			}

			return parse_attrib(context, origin, attribs_start, name_str, value_str, name_buffer, name_buffer_size, value_buffer, value_buffer_size, out_info);
		}
	}

	return 0;
}
int snaky_read_attrib_buf(snaky_context *context, const char *origin, const char *start, char *name_buffer, size_t name_buffer_size, char *value_buffer, size_t value_buffer_size, snaky_attrib_info *out_info)
{
	return prepare_parse_attrib(context, origin, start, NULL, NULL, name_buffer, name_buffer_size, value_buffer, value_buffer_size, out_info);
}
int snaky_read_attrib_str(snaky_context *context, const char *origin, const char *start, snaky_string *name_str, snaky_string *value_str, snaky_attrib_info *out_info)
{
	return prepare_parse_attrib(context, origin, start, name_str, value_str, NULL, 0, NULL, 0, out_info);
}

static void insert_char_buf(char *buffer, char c)
{
	// move all chars at pos one slot over to the right
	memmove(buffer + 1, buffer, strlen(buffer) + 1);
	*(buffer++) = c;
}
static const char *insert_str_buf(char *buffer, const char *str)
{
	size_t str_len = strlen(str);

	for(size_t i = 0; i < str_len; ++i)
		insert_char_buf(buffer + i, *(str + i));

	return buffer + str_len;
}
static int add_attrib(snaky_context *context, snaky_string *sbuffer, char *buffer, size_t buffer_size, const char *attrib_name, const char *attrib_value, const char *start_pos)
{
	if(!context || !context->logger)
		return 0;

	size_t str_len = sbuffer ? sbuffer->len : strlen(buffer);

	if(str_len == 0)
		return 0;

	if(snaky_read_target_attrib_buf(context, sbuffer ? sbuffer->data : buffer, sbuffer ? sbuffer->data : buffer, attrib_name, NULL, 0, NULL))
	{
		// the attribute already exists, cannot add it
		vl_log(context->logger, VL_WARNING, "The attribute '%s' already exists in this attribute string, cannot add it!\n", attrib_name);
		return 0;
	}

	// calculate how many chars are required for the new attribute:
	size_t chars_to_add = 13;
	size_t new_len = strlen(attrib_name) + strlen(attrib_value) + chars_to_add;
	size_t new_total_len = str_len + new_len;

	if(sbuffer)
	{
		if(new_total_len + 1 >= sbuffer->size && !snaky_realloc_str(context, sbuffer, new_total_len + 1))
			return 0;
	}
	else if(buffer && buffer_size > 0)
	{
		if(new_total_len + 1 >= buffer_size)
			return 0;
	}

	/*
	   now modify the chosen buffer:

	   NOTE: because the snaky_string has already
	   been reallocated if necessary, a single
	   buffer pointer can be used here:
	*/
	char *start = (char*) start_pos;
	bool empty = strlen(sbuffer ? sbuffer->data : buffer) == 0;

	/*
	   if string was empty, start new attrib string containing
	   the new attribute.

	   also create a new attrib string is the start pos is the end
	   of another attribute string.
	*/
	bool end_of_attrib_str = false;
	if(empty || (end_of_attrib_str = strncmp(start, ATTRIB_STRING_CLOSING, ATTRIB_STRING_CLOSING_LEN) == 0))
	{
		// now skip the ">};" if necessary
		if(end_of_attrib_str)
		{
			// first skip the '>}'
			start += 2;

			// make sure that attrib string ends with a ';'
			if(!*start)
				insert_char_buf(start++, ATTRIB_DELIM);
			else if(*start == ATTRIB_DELIM)
				start++;
			insert_char_buf(start++, ' ');
		}

		// start a new attrib string
		start = (char*) insert_str_buf(start++, ATTRIB_STRING_OPENING);

		insert_char_buf(start++, ' ');
		start = (char*) insert_str_buf(start++, attrib_name);
		start = (char*) insert_str_buf(start++, " = ");
		start = (char*) insert_str_buf(start++, attrib_value);
		insert_char_buf(start++, ATTRIB_DELIM);
		insert_char_buf(start++, ' ');

		start = (char*) insert_str_buf(start++, ATTRIB_STRING_CLOSING);
		insert_char_buf(start++, ATTRIB_DELIM);

		return 1;
	}

	// for any other start positions, add the attrib like normal:
	insert_char_buf(start++, ' ');
	start = (char*) insert_str_buf(start++, attrib_name);
	start = (char*) insert_str_buf(start++, " = ");
	start = (char*) insert_str_buf(start++, attrib_value);
	insert_char_buf(start++, ATTRIB_DELIM);

	return 1;
}
int snaky_add_attrib_buf(snaky_context *context, char *buffer, size_t buffer_size, const char *attrib_name, const char *attrib_value, const char *start_pos)
{
	return add_attrib(context, NULL, buffer, buffer_size, attrib_name, attrib_value, start_pos);
}
int snaky_add_attrib_str(snaky_context *context, snaky_string *str, const char *attrib_name, const char *attrib_value, const char *start_pos)
{
	return add_attrib(context, str, NULL, 0, attrib_name, attrib_value, NULL);
}

int snaky_remove_attrib_buf(snaky_context *context, char *str, const char *attrib_name)
{
	size_t attrib_name_len = attrib_name ? strlen(attrib_name) : 0;

	if(!context || !context->logger || !str || strlen(str) == 0 || !attrib_name || attrib_name_len == 0)
		return 0;

	// see if the attrib is found
	snaky_attrib_info info = {0};
	char attrib_value[SNAKY_BUF_SIZE];
	if(!snaky_read_target_attrib_buf(context, str, str, attrib_name, attrib_value, sizeof(attrib_value), &info))
	{
		vl_log(context->logger, VL_ERROR, "The '%s' attribute was not found in this string, unable to remove: '%s'!\n", attrib_name, str);
		return 0;
	}

	// the attrib is present in the string so it can be removed:
	size_t sub_str_len = info.total_len;

	// now sub_str_len represents the total amount of characters that need to be removed

	// now get a pointer to the first character separating this attribute
	char *sub_str_start_pos = (char*) info.name_pos;

	memmove(sub_str_start_pos, sub_str_start_pos + sub_str_len, strlen(sub_str_start_pos + sub_str_len) + 1);

	// see if that was the last attribute in the string, and if so, remove trailing ';' and replace with '}>'
	size_t len = strlen(str);

	return 1;
}
int snaky_remove_attrib_str(snaky_context *context, snaky_string *str, const char *attrib_name)
{
	int s = snaky_remove_attrib_buf(context, str->data, attrib_name);
	if(!s)
		return s;
	str->len = strlen(str->data);
	return s;
}
int snaky_remove_attribs_buf(snaky_context *context, char *str, const char *attribs)
{
	size_t attribs_len = attribs ? strlen(attribs) : 0;

	if(!context || !context->logger || !str || strlen(str) == 0 || !attribs || attribs_len == 0)
		return 0;

	// generate an attrib map (remember the values of these attributes shoud be 'UNDEF')
	snaky_attrib_map map = {0};
	dynmaps_init(&map);
	if(map.alloc_failure)
	{
		vl_log(context->logger, VL_ERROR, "Failed to allocate memory for attribute map!\n");
		return 0;
	}

	if(snaky_generate_attrib_map(context, attribs, &map))
	{
		// go through map and remove each individual entry
		for(size_t i = 0; i < map.size; ++i)
		{
			const char *name = map.keys[i];

			// remove it
			if(!snaky_remove_attrib_buf(context, str, name))
			{
				dynmaps_free_strkeyval(&map);
				return 0;
			}
		}

		dynmaps_free_strkeyval(&map);
		return 1;
	}

	vl_log(context->logger, VL_ERROR, "Failed to remove attributes: original string: '%s', target attributes string: '%s'!\n", str, attribs);
	return 0;
}
int snaky_remove_attribs_str(snaky_context *context, snaky_string *str, const char *attribs)
{
	return snaky_remove_attribs_buf(context, str->data, attribs);
}

static int set_attrib(snaky_context *context, snaky_string *sbuffer, char *buffer, size_t buffer_size, const char *attrib_name, const char *new_attrib_value)
{
	if(!context || !context->logger)
		return 0;

	size_t str_len = sbuffer ? sbuffer->len : strlen(buffer);

	if(str_len == 0)
		return 0;

	char *edit_pos = NULL;
	size_t curr_len = 0;

	// see if the attrib to modify exists in the attribute string
	snaky_attrib_info info = {0};
	char attrib_value[SNAKY_BUF_SIZE];
	if(snaky_read_target_attrib_buf(context, sbuffer ? sbuffer->data : buffer, sbuffer ? sbuffer->data : buffer, attrib_name, attrib_value, sizeof(attrib_value), &info))
	{
		edit_pos = (char*) info.value_start_pos;
		curr_len = strlen(attrib_value);

		// see if current value is a bool and user passed "OPPOSITE"
		if(strcmp(new_attrib_value, "OPPOSITE") == 0)
		{
			if(strcmp(attrib_value, "TRUE") == 0)
				new_attrib_value = "FALSE";
			else if(strcmp(attrib_value, "ON") == 0)
				new_attrib_value = "OFF";
			else if(strcmp(attrib_value, "FALSE") == 0)
				new_attrib_value = "TRUE";
			else if(strcmp(attrib_value, "OFF") == 0)
				new_attrib_value = "ON";
			else
			{
				vl_log(context->logger, VL_ERROR, "The 'OPPOSITE' attrib value can only be used on boolean attributes!\n");
				return 0;
			}
		}

		// if the attrib was found, see how many chars need to be replaced
		size_t new_len = strlen(new_attrib_value);

		// if more characters are required than the current amount:
		if(new_len > curr_len)
		{
			// see if the new amount would overflow the buffer
			size_t new_total_len = str_len + (new_len - curr_len);
			if(sbuffer)
			{
				// increase snaky_string size by (new_len - curr_len)
				if(new_total_len + 1 >= sbuffer->size && !snaky_realloc_str(context, sbuffer, sbuffer->size + (new_len - curr_len)))
					return 0;
			}
			else if(buffer && buffer_size > 0)
			{
				if(new_total_len + 1 >= buffer_size)
					return 0;
			}
		}

		// shift all the chars that need replacing to the right
		memmove(edit_pos + new_len, edit_pos + curr_len, strlen(edit_pos + curr_len) + 1);

		// now copy the new attrib value in that same space
		memcpy(edit_pos, new_attrib_value, new_len);

		return 1;
	}

	vl_log(context->logger, VL_ERROR, "Failed to find the attribute '%s', cannot set it!\n", attrib_name);
	return 0;
}
int snaky_set_attrib_buf(snaky_context *context, char *buffer, size_t buffer_size, const char *attrib_name, const char *new_attrib_value)
{
	return set_attrib(context, NULL, buffer, buffer_size, attrib_name, new_attrib_value);
}
int snaky_set_attrib_str(snaky_context *context, snaky_string *str, const char *attrib_name, const char *new_attrib_value)
{
	return set_attrib(context, str, NULL, 0, attrib_name, new_attrib_value);
}
static int set_attribs(snaky_context *context, snaky_string *sbuffer, char *buffer, size_t buffer_size, const char *attribs)
{
	if(!context || !context->logger)
		return 0;

	size_t str_len = sbuffer ? sbuffer->len : strlen(buffer);

	if(str_len == 0)
		return 0;

	snaky_attrib_map map = {0};
	dynmaps_init(&map);
	if(map.alloc_failure)
	{
		vl_log(context->logger, VL_ERROR, "Failed to allocate memory for snaky_attrib_map!\n");
		return 0;
	}

	if(snaky_generate_attrib_map(context, attribs, &map))
	{
		for(size_t i = 0; i < map.size; ++i)
		{
			const char *name = map.keys[i];
			const char *val = map.values[i];

			if(!set_attrib(context, sbuffer, buffer, buffer_size, name, val))
			{
				dynmaps_free_strkeyval(&map);
				return 0;
			}
		}

		dynmaps_free_strkeyval(&map);
		return 1;
	}

	vl_log(context->logger, VL_ERROR, "Failed to set attributes: original string: '%s', target attributes string: '%s'!\n", sbuffer ? sbuffer->data : buffer, attribs);
	return 0;
}
int snaky_set_attribs_buf(snaky_context *context, char *str, size_t buffer_size, const char *attribs)
{
	return set_attribs(context, NULL, str, buffer_size, attribs);
}
int snaky_set_attribs_str(snaky_context *context, snaky_string *str, const char *attribs)
{
	return set_attribs(context, str, NULL, 0, attribs);
}

size_t snaky_count_attribs(snaky_context *context, const char *str)
{
	if(!str || strlen(str) == 0)
		return 0;

	snaky_attrib_map map = {0};
	dynmaps_init(&map);
	if(map.alloc_failure)
		return 0;

	snaky_generate_attrib_map(context, str, &map);
	size_t count = map.size;
	dynmaps_free_strkeyval(&map);

	return count;
}

void snaky_goto_attrib(snaky_context *context, const char *str, const char *attrib_name, const char **out_attrib_pos, snaky_goto_pos pos)
{
	if(!context || !context->logger || !out_attrib_pos)
		return;

	*out_attrib_pos = NULL;

	size_t attrib_name_len = attrib_name ? strlen(attrib_name) : 0;

	if(!str || strlen(str) == 0 || !attrib_name || attrib_name_len == 0)
		return;

	const char *origin = str;

	// parse the target attribute:
	snaky_attrib_info info = {0};
	if(snaky_read_target_attrib_buf(context, origin, str, attrib_name, NULL, 0, &info))
	{
		switch(pos)
		{
			case SNAKY_GOTO_START:
				// go one character before the start of the matched attrib name
				str = info.name_pos - 1;
				break;
			case SNAKY_GOTO_END:
				// go to the end of the current attribute
				str = (info.name_pos - 1) + info.total_len;
				break;
			case SNAKY_GOTO_STR_END:
				// start at end of the attribute
				str = (info.name_pos - 1) + info.total_len;

				// now go to the first instance of '>}'
				while(*str && strncmp(str, ATTRIB_STRING_CLOSING, ATTRIB_STRING_CLOSING_LEN) != 0)
					str++;

				// make sure string wasn't terminated
				if(!*str)
				{
					vl_log(context->logger, VL_ERROR, "Cannot goto attribute '%s' because the string was terminated: '%s'!\n", attrib_name, origin);
					return;
				}
				break;
			default:
				vl_log(context->logger, VL_ERROR, "Unknown snaky_goto_pos in snaky_goto_attrib(...): %d!\n", pos);
				break;
		}
		*out_attrib_pos = str;
		return;
	}
}
void snaky_goto_label(snaky_context *context, const char *str, const char *label_name, const char **out_pos)
{
	if(!context || !context->logger || !out_pos)
		return;

	*out_pos = NULL;

	size_t label_name_len = label_name ? strlen(label_name) : 0;

	if(!str || strlen(str) == 0 || !label_name || label_name_len == 0)
		return;

	while(*str)
	{
		// first, find the "/[" characters
		if(strncmp(str, LABEL_OPENING, LABEL_OPENING_LEN) == 0)
		{
			const char *label_origin = str;

			// move past the "/["
			str += LABEL_OPENING_LEN;

			snaky_skip_whitespace(&str, NULL);

			// now see if the name matches
			if(match_word(&str, label_name, label_name_len) == 0)
			{
				// if the names match, now move to the first valid char after the closing "]/" characters
				while(*str)
				{
					if(strncmp(str, LABEL_CLOSING, LABEL_CLOSING_LEN) == 0)
					{
						// move past the "]/"
						str += LABEL_CLOSING_LEN;

						// skip all whitespace again
						snaky_skip_whitespace(&str, NULL);

						// see if a valid char exists there
						if(!*str)
						{
							vl_log(context->logger, VL_ERROR, "No valid characters found after label: '%s'!\n", label_origin);
						}

						// now return the pos
						*out_pos = str;
						return;
					}

					str++;
				}
			}
		}

		str++;
	}

	vl_log(context->logger, VL_ERROR, "No label with this name '%s' found!\n", label_name);
}

int snaky_generate_attrib_map(snaky_context *context, const char *str, snaky_attrib_map *map)
{
	if(!context || !context->logger || !str || strlen(str) == 0 || !map || !map->keys || !map->values)
		return 0;

	snaky_string name = {0};
	if(!snaky_prepare_str(context, &name, SNAKY_BUF_SIZE))
		return 0;

	snaky_string value = {0};
	if(!snaky_prepare_str(context, &value, SNAKY_BUF_SIZE))
	{
		snaky_free_str(&name);
		return 0;
	}

	snaky_attrib_info info = {0};
	info.next_attrib_pos = str;
	while(info.next_attrib_pos && *info.next_attrib_pos && snaky_read_attrib_str(context, str, info.next_attrib_pos, &name, &value, &info))
	{
		if(!info.next_attrib_pos || !*info.next_attrib_pos)
		{
			snaky_free_str(&name);
			snaky_free_str(&value);

			// IMPORTANT: 1 is returned here because a NULL next start pos just means there are no more attributes to parse
			return 1;
		}
		else
			snaky_skip_whitespace(&info.next_attrib_pos, NULL);

		dynmaps_set_strkeyval(map, name.data, value.data);
		if(map->alloc_failure)
		{
			snaky_free_str(&name);
			snaky_free_str(&value);
			return 0;
		}
	}
	snaky_free_str(&name);
	snaky_free_str(&value);

	if(map->size == 0)
	{
		vl_log(context->logger, VL_WARNING, "No attribute entries found in string: '%s'!\n", str);
		return 0;
	}

	return 1;
}
int snaky_generate_attrib_list(snaky_context *context, const char *str, snaky_attrib_list *list)
{
	if(!context || !context->logger || !str || strlen(str) == 0 || !list || !list->data)
		return 0;

	snaky_string name = {0};
	if(!snaky_prepare_str(context, &name, SNAKY_BUF_SIZE))
		return 0;

	snaky_string value = {0};
	if(!snaky_prepare_str(context, &value, SNAKY_BUF_SIZE))
	{
		snaky_free_str(&name);
		return 0;
	}

	snaky_attrib_info info = {0};
	info.next_attrib_pos = str;
	while(info.next_attrib_pos && snaky_read_attrib_str(context, str, info.next_attrib_pos, &name, &value, &info))
	{
		snaky_attrib_entry entry = {0};
		if(!snaky_prepare_str(context, &entry.name, SNAKY_BUF_SIZE))
		{
			snaky_free_str(&name);
			snaky_free_str(&value);
			return 0;
		}
		if(!snaky_prepare_str(context, &entry.value, SNAKY_BUF_SIZE))
		{
			snaky_free_str(&name);
			snaky_free_str(&value);
			snaky_free_str(&entry.name);
			return 0;
		}

		if(!snaky_strcpy(context, &entry.name, name.data))
		{
			snaky_free_str(&name);
			snaky_free_str(&value);
			return 0;
		}
		if(!snaky_strcpy(context, &entry.value, value.data))
		{
			snaky_free_str(&name);
			snaky_free_str(&value);
			return 0;
		}

		entry.data_type = info.data_type;
		snaky_parse_data_type(context, info.data_type, entry.data_type_str, sizeof(entry.data_type_str));

		dynas_add(list, entry);
		if(list->alloc_failure)
		{
			snaky_free_str(&name);
			snaky_free_str(&value);
			return 0;
		}
	}
	snaky_free_str(&name);
	snaky_free_str(&value);

	if(list->size == 0)
	{
		vl_log(context->logger, VL_WARNING, "No attribute entries found in string: '%s'!\n", str);
		return 0;
	}

	return 1;
}
int snaky_destroy_attrib_list(snaky_attrib_list *list)
{
	if(!list || !list->data)
		return 0;

	for(size_t i = 0; i < list->size; ++i)
	{
		// get entry
		snaky_attrib_entry *entry = &list->data[i];
		snaky_free_str(&entry->name);
		snaky_free_str(&entry->value);
		entry->data_type = SNAKY_INVALID;
	}

	dynas_free(list);

	return 1;
}

int snaky_export_attribs(snaky_context *context, const char *str)
{
	if(!context)
		return 0;

	// create a map of all attribs in the string:
	snaky_attrib_list list = {0};
	dynas_init(&list);
	if(list.alloc_failure)
	{
		vl_log(context->logger, VL_ERROR, "Allocation error!\n");
		return 0;
	}

	/*
	   as long as the user has the attribute string setup correctly,
	   this logic should always work, since it moves through all
	   numerical attributes in order.

	   for example, in this snippet:

	   '
	   {<
			x = 3;
			y = x;
			z = y * 2;
	   >};
	   '

	   first, 'x' is defined as 3, then 'y' is defined as 'x', and 'z' is defined as 'y * 2'

	   that means that Exprium will know what 'x' is, which means all subsequent attributes
	   that reference 'x' will also be defined and properly evaluated
	*/

	if(snaky_generate_attrib_list(context, str, &list))
	{
		// once the map is generated: define all numerical values in Exprium
		for(size_t i = 0; i < list.size; ++i)
		{
			snaky_attrib_entry *entry = &list.data[i];

			// EXPRIUM_DOUBLE is the last numerical data type
			if(entry->data_type <= EXPRIUM_DOUBLE)
			{
				// get value of the attrib:
				double value = 0.0;
				if(!exprium_eval(context->parser, entry->value.data, EXPRIUM_DOUBLE, &value))
				{
					snaky_destroy_attrib_list(&list);
					return 0;
				}

				// define the variable in Exprium:
				if(!exprium_define_variable(context->parser, entry->name.data, value))
				{
					snaky_destroy_attrib_list(&list);
					return 0;
				}
			}
		}

		snaky_destroy_attrib_list(&list);
		return 1;
	}

	return 0;
}
int snaky_parse_target_attrib_value(snaky_context *context, const char *origin, const char *start, const char *attrib_name, unsigned int data_type, size_t num_elems, size_t elem_size, void *out_value, snaky_attrib_info *out_info)
{
	if(!context || !context->logger)
		return 0;

	char target_attrib_buf[SNAKY_BUF_SIZE * 2] = {0};
	char buf[SNAKY_BUF_SIZE] = {0};

	for(size_t i = 0; i < num_elems; ++i)
	{
		// the query starts out as the attribute name the user gave
		const char *query = attrib_name;

		// if the value is an array (more than one element):
		if(num_elems > 1)
		{
			// change the query to obtain each value in the array:
			char result_index[SNAKY_BUF_SIZE] = {0};
			size_t dimensions[SNAKY_MAX_ARR_DIMENSIONS] = {0};
			size_t num_dimensions = 0;

			/*
			   the 'query' pointer needs to be converted to a pointer pos within the original attribute string.

			   to do so, a snaky_attrib_info struct needs to be populated so the 'name_pos' field can be read.
			*/
			snaky_attrib_info alt_info = {0};
			snaky_read_target_attrib_buf(context, origin, start, attrib_name, NULL, 0, out_info ? out_info : &alt_info);

			if(!parse_dimensions(context, origin, out_info ? out_info->name_pos : alt_info.name_pos, out_info ? out_info->name_len : alt_info.name_len, dimensions, &num_dimensions, out_info))
				return 0;
			if(!get_multidimensional_index(context, origin, i, dimensions, num_dimensions, result_index, sizeof(result_index), NULL, 0))
				return 0;

			// return array length
			if(out_info)
				obtain_array_len(dimensions, num_dimensions, out_info);

			// append the subscript operator to the query
			snprintf(target_attrib_buf, sizeof(target_attrib_buf), "%s%s", attrib_name, result_index);
			query = target_attrib_buf;
		}

		if(snaky_read_target_attrib_buf(context, origin, start, query, buf, sizeof(buf), out_info))
		{
			void *value = ((char*) out_value) + (i * elem_size);
			int success = 0;

			/*
			   special case for SNAKY_STRING because exprium_eval(...) does
			   not work for the SNAKY_STRING data type
			*/
			if(data_type == SNAKY_STRING)
			{
				strncpy((char*) value, buf, elem_size - 1);
				((char*) value)[elem_size - 1] = '\0';
				success = 1;
			}
			else
				success = exprium_eval(context->parser, buf, data_type, value);

			if(!success)
			{
				vl_log(context->logger, VL_ERROR, "Failed to parse value: '%s'!\n", attrib_name);
				return 0;
			}
		}
	}

	return 1;
}
int snaky_parse_data_type(snaky_context *context, unsigned int data_type, char *buffer, size_t buffer_size)
{
	if(!buffer || buffer_size == 0)
		return 0;

	switch(data_type)
	{
		case EXPRIUM_CHAR:
			snprintf(buffer, buffer_size, "char");
			break;
		case EXPRIUM_BOOL:
			snprintf(buffer, buffer_size, "bool");
			break;
		case EXPRIUM_INT:
			snprintf(buffer, buffer_size, "int");
			break;
		case EXPRIUM_UINT:
			snprintf(buffer, buffer_size, "uint");
			break;
		case EXPRIUM_FLOAT:
			snprintf(buffer, buffer_size, "float");
			break;
		case EXPRIUM_DOUBLE:
			snprintf(buffer, buffer_size, "double");
			break;
		case SNAKY_ARRAY:
			snprintf(buffer, buffer_size, "array");
			break;
		case SNAKY_STRING:
			snprintf(buffer, buffer_size, "string");
			break;
		case SNAKY_OBJECT:
			snprintf(buffer, buffer_size, "obj");
			break;
		default:
			vl_log(context->logger, VL_ERROR, "Unknown data type: %d!\n", data_type);
			snprintf(buffer, buffer_size, SNAKY_UNDEF);
			return 0;
	}

	return 1;
}

int snaky_read_object(snaky_context *context, const char *origin, const char *start, void *target_struct, snaky_obj_field *fields, size_t num_fields, snaky_attrib_info *out_info)
{
	if(!context || !context->logger || !origin || strlen(origin) == 0 || !start || strlen(start) == 0 || !target_struct || !fields || num_fields == 0)
		return 0;

	char target_attrib_buf[SNAKY_BUF_SIZE * 2] = {0};
	char buf[SNAKY_BUF_SIZE] = {0};

	// iterate over list of fields:
	for(size_t num_field = 0; num_field < num_fields; ++num_field)
	{
		snaky_obj_field *field = &fields[num_field];

		if(field->size == 0)
		{
			vl_log(context->logger, VL_ERROR, "The 'size' value on a snaky_obj_field struct cannot be 0!\n");
			return 0;
		}

		// if the field's count is 0, set to 1 as default
		if(field->count == 0)
			field->count = 1;

		if(!snaky_parse_target_attrib_value(context, origin, start, field->name, field->data_type, field->count, field->size, target_struct + field->offset, out_info))
			return 0;
	}

	return 1;
}

bool snaky_file_exists(const char *file_path)
{
	FILE *f = fopen(file_path, "rb");

	bool e = f != NULL;

	if(f)
		fclose(f);

	return e;
}
long snaky_get_file_size(snaky_context *context, const char *file_path)
{
	if(!context || !context->logger || !file_path || strlen(file_path) == 0)
		return 0;

	FILE *f = fopen(file_path, "rb");
	if(!f)
	{
		vl_log(context->logger, VL_ERROR, "Failed to open file at '%s'!\n", file_path);
		return 0;
	}

	fseek(f, 0, SEEK_END);

	long bytes = ftell(f);

	fclose(f);

	return bytes;
}
int snaky_read_file_buf(snaky_context *context, const char *file_path, char *buffer, size_t buffer_size, snaky_fwrite_mode mode)
{
	if(!context || !context->logger || !file_path || strlen(file_path) == 0 || !buffer || buffer_size == 0)
		return 0;

	FILE *f = fopen(file_path, "rb");
	if(!f)
	{
		vl_log(context->logger, VL_ERROR, "Failed to open file at path: '%s'!\n", file_path);
		return 0;
	}

	if(mode == SNAKY_FWRITE_TEXT)
	{
		char read[SNAKY_MAX_LINE_LEN];
		size_t total_size = 0;
		while(fgets(read, sizeof(read), f))
		{
			total_size += strlen(read);

			if(total_size + 1 >= buffer_size)
				break;

			// append contents to user's buffer
			strcat(buffer, read);
		}
	}
	else if(mode == SNAKY_FWRITE_BINARY)
	{
		snaky_attrib_map map = {0};
		dynmaps_init(&map);
		if(map.alloc_failure)
		{
			vl_log(context->logger, VL_ERROR, "Allocation error!\n");
			return 0;
		}

		if(snaky_read_file_map(context, file_path, &map, mode))
		{
			for(size_t i = 0; i < map.size; ++i)
			{
				// set attrib in original buffer
				if(!snaky_set_attrib_buf(context, buffer, buffer_size, map.keys[i], map.values[i]))
				{
					dynmaps_free_strkeyval(&map);
					goto snaky_read_file_err;
				}
			}

			dynmaps_free_strkeyval(&map);
		}
		else
		{
			dynmaps_free_strkeyval(&map);
			goto snaky_read_file_err;
		}
	}
	else if(mode == SNAKY_FWRITE_ENCRYPT)
	{
		snaky_attrib_map map = {0};
		dynmaps_init(&map);
		if(map.alloc_failure)
		{
			vl_log(context->logger, VL_ERROR, "Allocation error!\n");
			return 0;
		}

		if(snaky_read_file_map(context, file_path, &map, mode))
		{
			for(size_t i = 0; i < map.size; ++i)
			{
				// set attrib in original buffer
				if(!snaky_set_attrib_buf(context, buffer, buffer_size, map.keys[i], map.values[i]))
				{
					dynmaps_free_strkeyval(&map);
					goto snaky_read_file_err;
				}
			}

			dynmaps_free_strkeyval(&map);
		}
		else
		{
			dynmaps_free_strkeyval(&map);
			goto snaky_read_file_err;
		}
	}else
		goto snaky_read_file_err;

	goto snaky_read_file_success;

	snaky_read_file_err:
	vl_log(context->logger, VL_ERROR, "Failed to read attribute data from file: '%s'!\n", file_path);
	fclose(f);
	return 0;

	snaky_read_file_success:
	vl_log(context->logger, VL_SUCCESS, "Attribute data read from file: '%s'!\n", file_path);
	fclose(f);
	return 1;
}
int snaky_read_file_str(snaky_context *context, const char *file_path, snaky_string *str, snaky_fwrite_mode mode)
{
	if(!context || !context->logger || !file_path || !str || !str->data)
		return 0;

	FILE *f = fopen(file_path, "rb");
	if(!f)
	{
		vl_log(context->logger, VL_ERROR, "Failed to open file at path: '%s'!\n", file_path);
		return 0;
	}

	if(mode == SNAKY_FWRITE_TEXT)
	{
		char read[SNAKY_MAX_LINE_LEN];
		size_t total_size = 0;
		while(fgets(read, sizeof(read), f))
		{
			total_size += strlen(read);

			// use strlen(read) * 2 to decrease number of reallocations
			if(total_size + 1 >= str->size && !snaky_realloc_str(context, str, str->size + (strlen(read) * 2)))
				return 0;

			// append contents to string
			snaky_strcat(context, str, read);
		}
	}
	else if(mode == SNAKY_FWRITE_BINARY)
	{
		snaky_attrib_map map = {0};
		dynmaps_init(&map);
		if(map.alloc_failure)
		{
			vl_log(context->logger, VL_ERROR, "Allocation error!\n");
			return 0;
		}

		if(snaky_read_file_map(context, file_path, &map, mode))
		{
			for(size_t i = 0; i < map.size; ++i)
			{
				// set attrib in original buffer
				if(!snaky_set_attrib_buf(context, str->data, str->size, map.keys[i], map.values[i]))
				{
					dynmaps_free_strkeyval(&map);
					goto snaky_read_file_err;
				}
			}

			dynmaps_free_strkeyval(&map);
		}
		else
			goto snaky_read_file_err;
	}
	else if(mode == SNAKY_FWRITE_ENCRYPT)
	{
		snaky_attrib_map map = {0};
		dynmaps_init(&map);
		if(map.alloc_failure)
		{
			vl_log(context->logger, VL_ERROR, "Allocation error!\n");
			return 0;
		}

		if(snaky_read_file_map(context, file_path, &map, mode))
		{
			for(size_t i = 0; i < map.size; ++i)
			{
				// set attrib in original buffer
				if(!snaky_set_attrib_buf(context, str->data, str->size, map.keys[i], map.values[i]))
				{
					dynmaps_free_strkeyval(&map);
					goto snaky_read_file_err;
				}
			}

			dynmaps_free_strkeyval(&map);
		}
		else
			goto snaky_read_file_err;
	}
	else
		goto snaky_read_file_err;

	goto snaky_read_file_success;

	snaky_read_file_err:
	vl_log(context->logger, VL_ERROR, "Failed to read attribute data from file: '%s'!\n", file_path);
	fclose(f);
	return 0;

	snaky_read_file_success:
	vl_log(context->logger, VL_SUCCESS, "Attribute data read from file: '%s'!\n", file_path);
	fclose(f);
	return 1;	
}

// encrypt and decrypt a string:
static void encrypt_str(char *data, size_t len, int key)
{
	for(size_t i = 0; i < len; ++i)
	{
		char c = data[i];

		if(isupper(c))
			data[i] = (c - 'A' + key) % 26 + 'A';
		else if(islower(c))
			data[i] = (c - 'a' + key) % 26 + 'a';
		else if(isdigit(c))
			data[i] = (c - '0' + key) % 10 + '0';
	}
}
static void decrypt_str(char *data, size_t len, int key)
{
	for(size_t i = 0; i < len; ++i)
	{
		char c = data[i];

		if(isupper(c))
			data[i] = (c - 'A' - key + 26) % 26 + 'A';
		else if(islower(c))
			data[i] = (c - 'a' - key + 26) % 26 + 'a';
		else if(isdigit(c))
			data[i] = (c - '0' - key + 10) % 10 + '0';
	}
}
int snaky_read_file_map(snaky_context *context, const char *file_path, snaky_attrib_map *map, snaky_fwrite_mode mode)
{
	if(!context || !context->logger || !map || !map->keys || !map->values)
		return 0;

	FILE *f = fopen(file_path, "rb");
	if(!f)
	{
		vl_log(context->logger, VL_ERROR, "Failed to open file at path: '%s'!\n", file_path);
		return 0;
	}

	// determine how the map should be read:
	if(mode == SNAKY_FWRITE_TEXT)
	{
		/*
		   because text mode writes plain text, binary map like
		   the map's size or the lengths of keys and values
		   are not present in the file. Therefore, the entirety
		   of the file needs to be read into a string buffer
		   and the arg map needs to be collected from that instead
		*/
		snaky_string file_contents = {0};
		if(!snaky_prepare_str(context, &file_contents, 1024))
			goto snaky_read_file_err;
		// read file contents into a single snaky_string
		if(!snaky_read_file_str(context, file_path, &file_contents, mode))
		{
			snaky_free_str(&file_contents);
			goto snaky_read_file_err;
		}

		// collect attrib map from that string
		int success = snaky_generate_attrib_map(context, file_contents.data, map);

		// free allocated string buffer
		snaky_free_str(&file_contents);

		goto snaky_read_file_success;
	}
	else if(mode == SNAKY_FWRITE_BINARY)
	{
		// first read the number of entries in the file:
		size_t size = 0;
		if(fread(&size, sizeof(size_t), 1, f) != 1)
			goto snaky_read_file_err;

		// now read each entry in the file:
		for(size_t i = 0; i < size; ++i)
		{
			size_t key_len = 0;
			if(fread(&key_len, sizeof(size_t), 1, f) != 1)
				goto snaky_read_file_err;

			char key[key_len + 1];
			if(fread(key, sizeof(char), key_len, f) != key_len)
				goto snaky_read_file_err;

			// insert '\0' into k
			key[key_len] = '\0';

			size_t val_len = 0;
			if(fread(&val_len, sizeof(size_t), 1, f) != 1)
				goto snaky_read_file_err;

			char val[val_len + 1];
			if(fread(val, sizeof(char), val_len, f) != val_len)
				goto snaky_read_file_err;

			// insert '\0' into v
			val[val_len] = '\0';

			// copy string into map
			dynmaps_set_strkeyval(map, key, val);
			if(map->alloc_failure)
			{
				vl_log(context->logger, VL_ERROR, "Allocation error!\n");
				return 0;
			}
		}
	}
	else if(mode == SNAKY_FWRITE_ENCRYPT)
	{
		// same as BINARY mode but decrypt strings:

		size_t size = 0;
		if(fread(&size, sizeof(size_t), 1, f) != 1)
			goto snaky_read_file_err;

		for(size_t i = 0; i < size; ++i)
		{
			size_t key_len = 0;
			if(fread(&key_len, sizeof(size_t), 1, f) != 1)
				goto snaky_read_file_err;

			char key[key_len + 1];
			if(fread(key, sizeof(char), key_len, f) != key_len)
				goto snaky_read_file_err;

			key[key_len] = '\0';

			decrypt_str(key, key_len, context->encrypt_key);

			size_t val_len = 0;
			if(fread(&val_len, sizeof(size_t), 1, f) != 1)
				goto snaky_read_file_err;

			char val[val_len + 1];
			if(fread(val, sizeof(char), val_len, f) != val_len)
				goto snaky_read_file_err;

			val[val_len] = '\0';

			decrypt_str(val, val_len, context->encrypt_key);

			dynmaps_set_strkeyval(map, key, val);
			if(map->alloc_failure)
			{
				vl_log(context->logger, VL_ERROR, "Allocation error!\n");
				return 0;
			}
		}
	}
	else
		goto snaky_read_file_err;

	// if no errors, skip to success:
	goto snaky_read_file_success;

	snaky_read_file_err:
	vl_log(context->logger, VL_ERROR, "Failed to read attribute map from file: '%s'!\n", file_path);
	fclose(f);
	return 0;

	snaky_read_file_success:
	vl_log(context->logger, VL_SUCCESS, "Attribute map read from file: '%s'!\n", file_path);
	fclose(f);
	return 1;
}
int snaky_write_file_map(snaky_context *context, const char *file_path, snaky_attrib_map *map, snaky_fwrite_mode mode)
{
	if(!context || !context->logger || !file_path || !map || map->size == 0 || map->alloc_failure)
		return 0;

	FILE *f = fopen(file_path, "wb");
	if(!f)
	{
		vl_log(context->logger, VL_ERROR, "Failed to open file at path: '%s'!\n", file_path);
		return 0;
	}

	// write each part of the map to the file:

	// determine how the map should be written:
	if(mode == SNAKY_FWRITE_TEXT)
	{
		// write each entry in the map:
		for(size_t i = 0; i < map->size; ++i)
		{
			size_t key_len = strlen(map->keys[i]);
			size_t val_len = strlen(map->values[i]);

			if(fwrite("<", sizeof(char), 1, f) != 1)
				goto snaky_write_file_err;
			if(fwrite(map->keys[i], sizeof(char), key_len, f) != key_len)
				goto snaky_write_file_err;
			if(fwrite("=", sizeof(char), 1, f) != 1)
				goto snaky_write_file_err;
			if(fwrite(map->values[i], sizeof(char), val_len, f) != val_len)
				goto snaky_write_file_err;
			if(fwrite(">\n", sizeof(char), 2, f) != 2)
				goto snaky_write_file_err;
		}
	}
	else if(mode == SNAKY_FWRITE_BINARY)
	{
		// first, the number of entries in the map:
		if(fwrite(&map->size, sizeof(map->size), 1, f) != 1)
			goto snaky_write_file_err;

		// now write each entry in the map:
		for(size_t i = 0; i < map->size; ++i)
		{
			size_t key_len = strlen(map->keys[i]);
			size_t val_len = strlen(map->values[i]);

			// write length of key
			if(fwrite(&key_len, sizeof(size_t), 1, f) != 1)
				goto snaky_write_file_err;

			// write key contents
			if(fwrite(map->keys[i], sizeof(char), key_len, f) != key_len)
				goto snaky_write_file_err;

			// write length of value
			if(fwrite(&val_len, sizeof(size_t), 1, f) != 1)
				goto snaky_write_file_err;

			// write value contents
			if(fwrite(map->values[i], sizeof(char), val_len, f) != val_len)
				goto snaky_write_file_err;
		}
	}
	else if(mode == SNAKY_FWRITE_ENCRYPT)
	{
		// same as BINARY mode but encrypt strings:

		if(fwrite(&map->size, sizeof(map->size), 1, f) != 1)
			goto snaky_write_file_err;

		for(size_t i = 0; i < map->size; ++i)
		{
			size_t key_len = strlen(map->keys[i]);
			size_t val_len = strlen(map->values[i]);

			if(fwrite(&key_len, sizeof(size_t), 1, f) != 1)
				goto snaky_write_file_err;

			char *encrypted_key = calloc(key_len + 1, sizeof(char));
			if(!encrypted_key)
				goto snaky_write_file_err;
			// copy key into encrypted key buffer
			strcpy(encrypted_key, map->keys[i]);

			encrypt_str(encrypted_key, key_len, context->encrypt_key);
			if(fwrite(encrypted_key, sizeof(char), key_len, f) != key_len)
			{
				free(encrypted_key);
				goto snaky_write_file_err;
			}

			free(encrypted_key);

			if(fwrite(&val_len, sizeof(size_t), 1, f) != 1)
				goto snaky_write_file_err;

			char *encrypted_value = calloc(val_len + 1, sizeof(char));
			if(!encrypted_value)
				goto snaky_write_file_err;
			// copy value into encrypted value buffer
			strcpy(encrypted_value, map->values[i]);

			encrypt_str(encrypted_value, val_len, context->encrypt_key);
			if(fwrite(encrypted_value, sizeof(char), val_len, f) != val_len)
			{
				free(encrypted_value);
				goto snaky_write_file_err;
			}

			free(encrypted_value);
		}
	}
	else
		goto snaky_write_file_err;

	// if no errors, skip to success:
	goto snaky_write_file_success;

	snaky_write_file_err:
	vl_log(context->logger, VL_ERROR, "Failed to write attribute map to file: '%s'!\n", file_path);
	fclose(f);
	return 0;

	snaky_write_file_success:
	vl_log(context->logger, VL_SUCCESS, "Attribute map written to file: '%s'!\n", file_path);
	fclose(f);
	return 1;
}
int snaky_write_file_buf(snaky_context *context, const char *file_path, const char *buffer, snaky_fwrite_mode mode)
{
	size_t buffer_len = buffer ? strlen(buffer) : 0;

	if(!file_path || !buffer || buffer_len == 0)
		return 0;

	if(mode == SNAKY_FWRITE_TEXT)
	{
		FILE *f = fopen(file_path, "wb");
		if(!f)
		{
			vl_log(context->logger, VL_ERROR, "Failed to open file at path: '%s'!\n", file_path);
			return 0;
		}

		// just write the buffer normally
		if(fwrite(buffer, sizeof(char), buffer_len, f) != buffer_len)
			goto snaky_write_file_err;
		else
			fclose(f);
	}
	else if(mode == SNAKY_FWRITE_BINARY)
	{
		// convert buffer to attrib_data and write that instead
		snaky_attrib_map map = {0};
		dynmaps_init(&map);
		if(map.alloc_failure)
		{
			vl_log(context->logger, VL_ERROR, "Allocation error!\n");
			return 0;
		}

		if(snaky_generate_attrib_map(context, buffer, &map))
		{
			snaky_write_file_map(context, file_path, &map, mode);
			dynmaps_free_strkeyval(&map);
		}
		else
			goto snaky_write_file_err;
	}
	else if(mode == SNAKY_FWRITE_ENCRYPT)
	{
		snaky_attrib_map map = {0};
		dynmaps_init(&map);
		if(map.alloc_failure)
		{
			vl_log(context->logger, VL_ERROR, "Allocation error!\n");
			return 0;
		}

		if(snaky_generate_attrib_map(context, buffer, &map))
		{
			snaky_write_file_map(context, file_path, &map, mode);
			dynmaps_free_strkeyval(&map);
		}
		else
			goto snaky_write_file_err;
	}
	else
		goto snaky_write_file_err;

	goto snaky_write_file_success;

	snaky_write_file_err:
	vl_log(context->logger, VL_ERROR, "Failed to write attribute data to file: '%s'!\n", file_path);
	return 0;

	snaky_write_file_success:
	vl_log(context->logger, VL_SUCCESS, "Attribute data written to file: '%s'!\n", file_path);
	return 1;
}
int snaky_get_next_line(char **cursor, char *buffer, size_t buffer_size)
{
	if(!cursor || !*cursor || strlen(*cursor) == 0 || !buffer || buffer_size == 0)
		return 0;

	// walk until a '\n' is found
	size_t i = 0;
	while(**cursor && **cursor != '\n' && i + 1 < buffer_size)
		buffer[i++] = *(*cursor)++;

	buffer[i] = '\0';

	if(**cursor == '\n')
		(*cursor)++;

	return 1;
}
