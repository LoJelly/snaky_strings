#ifndef SNAKY_STRINGS_H
#define SNAKY_STRINGS_H

#ifdef _WIN32
	#ifdef SNAKY_DLL
		#ifdef SNAKY_EXPORTS
			#define SNAKY_API __declspec(dllexport)
		#else
			#define SNAKY_API __declspec(dllimport)
		#endif
	#else
		#define SNAKY_API
	#endif
#else
	#define SNAKY_API
#endif

#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include "vibrant_logs.h"

/**
  Define SNAKY_CUSTOM_BUF_SIZE to change the default
  buffer size in snaky_strings.

  The default buffer size is 256.
*/
#ifdef SNAKY_CUSTOM_BUF_SIZE
	#define SNAKY_BUF_SIZE SNAKY_CUSTOM_BUF_SIZE
#else
	/**
	  The default size of char buffers in snaky_strings.

	  To override this value, define SNAKY_CUSTOM_BUF_SIZE
	  and set it equal to your custom buffer size.
	*/
	#define SNAKY_BUF_SIZE 256
#endif

/**
  Define SNAKY_CUSTOM_MAX_LINE_LEN to change the
  default maximum line length of snaky_strings files.

  The default max line length is 256.
*/
#ifdef SNAKY_CUSTOM_MAX_LINE_LEN
	#define SNAKY_MAX_LINE_LEN SNAKY_CUSTOM_MAX_LINE_LEN
#else
	/**
	  The default maximum line length in a snaky_strings file.
	*/
	#define SNAKY_MAX_LINE_LEN 256
#endif

/**
  Represents any kind of invalid value within snaky_strings.
*/
#define SNAKY_INVALID -1

/**
  When trying to parse a target attribute using nested attributes,
  such as "obj.a.b", the max number of chained
  attributes allowed is equal to this value.
*/
#define SNAKY_MAX_CHAINED_ATTRIBS 32
/**
  The max amount of dimensions a single array can have.
*/
#define SNAKY_MAX_ARR_DIMENSIONS 8
/**
  When defining custom functions using snaky_func functions,
  this value represents the maximum value of arguments that
  can be passed into a single snaky_func function.
*/
#define SNAKY_MAX_ARGS 16

/**
  Indicates an attribute has no value assigned
  to it when parsed.
*/
#define SNAKY_UNDEF "UNDEF"

/**
  Contains string data.

  snaky_strings are primarily
  used for automatic-memory-allocation
  functions within snaky_strings.
  Automatic-memory-allocation functions
  use snaky_strings to automatically
  resize char arrays when necessary.
  These functions are suffixed with 'str.'
*/
typedef struct snaky_string
{
	/**
	  The char array.
	*/
	char *data;
	/**
	  The current amount of bytes
	  allocated for the string.
	*/
	size_t size;
	/**
	  The actual length of the string.
	*/
	size_t len;
} snaky_string;

/**
  Represents a map with attribute names as the keys
  and attribute values as the values.
*/
typedef struct snaky_attrib_map
{
	/**
	  The keys of the map are the attribute names in the string.
	*/
	char **keys;
	/**
	  The values of the map are the attribute values in the string.
	*/
	char **values;
	/**
	  The current size of the map.
	*/
	size_t size;
	/**
	  The capacity of the map.
	*/
	size_t capacity;
	/**
	  Whether or not any allocations failed for this map.
	*/
	bool alloc_failure;
} snaky_attrib_map;

/**
  The different data types in snaky_strings.

  @note snaky_strings does not use pointers or strings
  as data types. This means that custom expression
  functions should always return a numerical, character,
  or boolean result.
*/
typedef enum snaky_data_type
{
	/**
	  Represents the character type.
	*/
	SNAKY_CHAR,
	/**
	  Represents the boolean type.
	*/
	SNAKY_BOOL,
	/**
	  Represents the signed integer type.
	*/
	SNAKY_INT,
	/**
	  Represents the unsigned integer type.
	*/
	SNAKY_UINT,
	/**
	  Represents the float type.
	*/
	SNAKY_FLOAT,
	/**
	  Represents the double type.
	*/
	SNAKY_DOUBLE,
	/**
	  Represents the array type.
	*/
	SNAKY_ARRAY,
	/**
	  Represents the string type.

	  @important When parsing attributes,
	  this becomes the default data type.
	*/
	SNAKY_STRING,
	/**
	  Represents the attribute string type.
	*/
	SNAKY_OBJECT
} snaky_data_type;

/**
  Represents a single attribute entry
  within an attribute entry list.

  @see snaky_attrib_list
*/
typedef struct snaky_attrib_entry
{
	/**
	  The name of the attribute.
	*/
	snaky_string name;
	/**
	  The value of the attribute.
	*/
	snaky_string value;
	/**
	  The data type of the attribute in string form.
	*/
	char data_type_str[7];
	/**
	  The data type of the attribute.
	*/
	snaky_data_type data_type;
} snaky_attrib_entry;

/**
  Represents a list of attributes
  collected from an attribute string.

  @note Similar to snaky_attrib_maps,
  snaky_attrib_lists contain info
  about the attributes in a string. However,
  entry lists do not contain key:value pairs,
  and instead all the entries collected
  are stored in a sequential order. They also
  contain more information, such as the data
  type of the attribute.
*/
typedef struct snaky_attrib_list
{
	/**
	  The list contains attribute entries.
	*/
	snaky_attrib_entry *data;
	/**
	  The size of the list.
	*/
	size_t size;
	/**
	  The capacity of the list.
	*/
	size_t capacity;
	/**
	  Whether or not any allocations failed for this list.
	*/
	bool alloc_failure;
} snaky_attrib_list;

/**
  Contains information about an attribute
  within an attribute string.
*/
typedef struct snaky_attrib_info
{
	/**
	  The total length of the attribute
	  in the original string.

	  This includes any whitespace,
	  the length of the name and value,
	  and any other required characters
	  like the ';' or '='.
	*/
	size_t total_len;
	/**
	  The length of the attribute's name.
	*/
	size_t name_len;
	/**
	  If the attribute is an array,
	  this value will be equal to
	  the number of elements in the array.
	*/
	size_t array_len;

	/**
	  The position of this attribute's
	  name within the original string.
	*/
	const char *name_pos;
	/**
	  The starting position of this attribute's
	  value within its original string.
	*/
	const char *value_start_pos;
	/**
	  The ending position of this attribute's
	  value within its original string.
	*/
	const char *value_end_pos;
	/**
	  The position of the next attribute
	  in this attribute's original string.
	*/
	const char *next_attrib_pos;
	/**
	  The position of the next nested
	  attribute string (also referred to
	  as objects in snaky_strings) in the original
	  attribute string.
	*/
	const char *next_object_pos;

	/**
	  The attribute's data type.
	*/
	snaky_data_type data_type;
} snaky_attrib_info;

/**
  Represents a single field within a struct/object.

  The values in the snaky_obj_field are in the order of:
  name, data type, offset, size, count.
*/
typedef struct snaky_obj_field
{
	/**
	  The attribute in the original attribute string to target.
	*/
	const char *name;
	/**
	  The data type of the attribute and value.

	  @important Do not use SNAKY_ARRAY, even
	  if the object's field is an array. The
	  data type should always reflect the underlying
	  type; so if it's an integer array, it should
	  be SNAKY_INT.
	*/
	snaky_data_type data_type;
	/**
	  The offset in the struct where the
	  matching value is found.
	*/
	size_t offset;
	/**
	  The size of a single element within the
	  field.
	*/
	size_t size;
	/**
	  The number of elements within the field.
	  If the field is a single value, then this
	  should be 1. If the field is an array, then
	  this should be equal to the total number of
	  elements within that array excluding nested
	  arrays.

	  @important If this value is 0 when the snaky_read_object(...)
	  function is called, it is automatically set to 1 by default.
	*/
	size_t count;
} snaky_obj_field;

/**
  When using snaky_goto_attrib(...) this value determines
  where the returned position pointer should point to in the original
  attribute string.
*/
typedef enum snaky_goto_pos
{
	/**
	  The default goto pos for snaky_goto_attrib(...).

	  When using this value, the returned position pointer
	  points to the first character in the attribute's name
	  in the original attribute string.
	*/
	SNAKY_GOTO_START,
	/**
	  When using this value, the returned position pointer
	  points to the ';' after the last character in the attribute's
	  value in the original attribute string.
	*/
	SNAKY_GOTO_END,
	/**
	  When using this value, the returned position pointer
	  points to the '>' in the ending of the current attribute
	  string.

	  For example, in this attribute string:

	  '{< x = 32; >};'

	  using SNAKY_GOTO_STR_END would return the position
	  of the '>' after '32; .' This is because the snaky_add_attrib...(...)
	  functions rely on the character at the starting position to determine
	  how to add the new attribute. In this case, SNAKY_GOTO_STR_END results
	  in a new attribute string being created and appended to the end of the
	  current attribute string.

	  @see snaky_add_attrib_buf()
	*/
	SNAKY_GOTO_STR_END
} snaky_goto_pos;

/**
  Determines how data should be written to a file.
*/
typedef enum snaky_fwrite_mode
{
	/**
	  The default write mode.

	  Results in plain text being
	  written to the file.

	  @important When using snaky_write_file_data(...)
	  with SNAKY_FWRITE_TEXT,
	  each entry in the map is
	  written in its own attribute
	  string. For example,
	  if the map contains 2 entries,
	  they are written as 2 individual
	  attribute strings even if they
	  may be in the same string originally.
	  This is because snaky_attrib_maps
	  only know about the entries, and nothing
	  about the starting and ending positions
	  in attribute strings. If you want to
	  preserve the actual attribute strings,
	  use snaky_write_file_str(...) instead.
	*/
	SNAKY_FWRITE_TEXT,
	/**
	  This results in all data being
	  written in binary format.
	*/
	SNAKY_FWRITE_BINARY,
	/**
	  Results in non-string values
	  being written in binary format,
	  and strings will be encrypted.
	*/
	SNAKY_FWRITE_ENCRYPT
} snaky_fwrite_mode;

/**
  A map of registered constants.
*/
typedef struct snaky_constants_map
{
	/**
	  The keys are the names of the constants.

	  For example, a constant name could be "PI."
	*/
	char **keys;
	/**
	  The values are the constants evaluations.

	  For example, the PI constant's value can
	  be defined as 3.14.
	*/
	double *values;
	/**
	  The number of constants currently in the map.
	*/
	size_t size;
	/**
	  The number of bytes currently allocated
	  in the map.
	*/
	size_t capacity;
	/**
	  Whether or not any allocation errors have
	  occurred for this map.
	*/
	bool alloc_failure;
} snaky_constants_map;

/**
  Single-argument functions that are evaluated in attribute
  strings.

  They should take in a single double value, and return a
  single double value.
*/
typedef double (*snaky_eval_func) (double);

/**
  A map of simple evaluation functions.

  @see snaky_eval_func
*/
typedef struct snaky_eval_funcs_map
{
	/**
	  The keys are the names of the functions.
	*/
	char **keys;
	/**
	  The values are the function pointers.
	*/
	snaky_eval_func *values;
	/**
	  The current number of functions in the map.
	*/
	size_t size;
	/**
	  The current number of bytes allocated in
	  this map.
	*/
	size_t capacity;
	/**
	  Whether or not any allocation errors have
	  occurred for this map.
	*/
	bool alloc_failure;
} snaky_eval_funcs_map;

/**
  A snaky_function is like an evaluation function
  but can have multiple arguments and a custom
  return type.

  @see snaky_funcs_map
*/
typedef struct snaky_func
{
	/**
	  The function pointer.
	*/
	void *fn_ptr;
	/**
	  The number of arguments expected in the function.
	*/
	size_t num_args;
	/**
	  The function's return type.
	*/
	snaky_data_type return_type;
} snaky_func;
/**
  A map of generic functions.

  These functions are more flexible than
  the simple evaluation functions, as they
  can have multiple arguments and they
  also have a customizable return type.

  @see snaky_func
*/
typedef struct snaky_funcs_map
{
	/**
	  The keys are the names of the functions.
	*/
	char **keys;
	/**
	  The values are the actual functions.
	*/
	snaky_func *values;
	/**
	  The current number of functions in the map.
	*/
	size_t size;
	/**
	  The current number of bytes allocated in
	  the map.
	*/
	size_t capacity;
	/**
	  Whether or not any allocation errors have
	  occurred for this map.
	*/
	bool alloc_failure;
} snaky_funcs_map;

/**
  The snaky_context struct holds data and state information
  necessary for an instance of snaky_strings to function properly.

  @see snaky_create()
*/
typedef struct snaky_context
{
	/**
	  A map of registered constants.
	*/
	snaky_constants_map constants;
	/**
	  A map of evaluation functions.
	*/
	snaky_eval_funcs_map eval_functions;
	/**
	  A map of generic functions.
	*/
	snaky_funcs_map functions;
	/**
	  A VibrantLogs context pointer.
	*/
	vl_context *logger;
	/**
	  The key used in the snaky_strings
	  encryption algorithm.

	  @see snaky_fwrite_mode
	  @see SNAKY_FWRITE_ENCRYPT
	*/
	int encrypt_key;
} snaky_context;

/**
  Initializes the snaky_strings library.

  @important Make sure you call snaky_shutdown()
  later!

  @return 1 on success, 0 on failure.
*/
SNAKY_API snaky_context *snaky_create(void);
/**
  Same as snaky_create() but uses a custom
  vl_config.

  @see vl_config
  @see vl_create()
  @see snaky_create()
*/
SNAKY_API snaky_context *snaky_create_custom_config(vl_config *config);
/**
  Destroys an instance of snaky_strings and frees any
  memory associated with the given snaky_context.
*/
SNAKY_API void snaky_destroy(snaky_context *context);

/**
  Creates and initializes a snaky_string
  using a string literal or char buffer.

  @important This function duplicates
  the 'data' string given and uses
  that for the snaky_string's 'data'
  field. Because of this, you must
  free the string later with
  snaky_free_str(...).

  @return 1 on success, 0 on failure.

  @see snaky_free_str()
*/
SNAKY_API int snaky_create_str(snaky_context *context, snaky_string *str, char *data);
/**
  Creates and initializes a snaky_string
  using a specified amount of bytes to allocate.

  @important You must free the string with snaky_free_str(...)
  later!

  @note Use snaky_strcpy(...) to populate the char array on the
  snaky_string!

  @return 1 on success, 0 on failure.

  @see snaky_free_str()
  @see snaky_strcpy()
*/
SNAKY_API int snaky_prepare_str(snaky_context *context, snaky_string *str, size_t bytes);
/**
  Frees all memory associated with the given snaky_string.
*/
SNAKY_API void snaky_free_str(snaky_string *str);
/**
  Copies a char array's data into a snaky_string's 'data' field.

  @note This function automatically allocates more memory
  if it is necessary. You will still have to use snaky_free_str(...)
  later on the snaky_string.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_strcpy(snaky_context *context, snaky_string *dest, const char *src);
/**
  Appends a string to a snaky_string.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_strcat(snaky_context *context, snaky_string *str, const char *s);
/**
  Determines if two strings are equal.

  @return 1 if the strings are equal, and 0
  if they are not.
*/
SNAKY_API int snaky_strequals(const snaky_string *str1, const snaky_string *str2);
/**
  Reallocates memory for a snaky_string based on a new size in bytes.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_realloc_str(snaky_context *context, snaky_string *str, size_t bytes);

/**
  Finds the end of an array.

  @note The 'start' value should point to the
  opening '[' character.

  @return A valid pointer on success, NULL on failure.
*/
SNAKY_API const char *snaky_find_end_of_array(const char *start);
/**
  Finds the end of an attribute string.

  @note The 'start' value should point to the
  opening '{<' characters.

  @return A valid pointer on success, NULL on failure.
*/
SNAKY_API const char *snaky_find_end_of_attribs(const char *start);

/**
  Skips all whitespace in the given string.

  @note You should not use any malloc-ed pointers here
  because the function moves the pointer forward.

  To obtain the number of spaces skipped, pass a valid
  pointer to 'out_num_spaces.'
*/
SNAKY_API void snaky_skip_whitespace(const char **iter, size_t *out_num_spaces);
/**
  Skips all whitespace while moving backwards in a string.

  @note This function requires a 3rd argument: 'origin.'
  This pointer should point to the beginning of the string
  in memory so that the function does not move beyond the
  start of the string.

  @see snaky_skip_whitespace()
*/
SNAKY_API void snaky_skip_whitespace_reverse(const char *origin, const char **iter, size_t *out_num_spaces);

/**
  Searches the given string for a specific attribute and tries to parse its value.

  Examples:

  The attribute string is: '<id=obj4,x=20,y=300>'

  The attribute list will consist of 'id,' 'x,' and 'y.'

  The value list will consist of 'obj4,' '20,' and '300.'

  Attributes must be separated by the ',' character,
  and they must be assigned using the '=' character.

  @note Whitespace is allowed in attribute strings. These
  two strings are equal when parsed: '<id=obj4,x=20,y=300>'
  and '< id = obj4, x = 20, y = 300 >'

  When attempting to place a nested attribute string inside
  of another attribute string, the nested attribute string
  MUST be surrounded by '\"' characters. So the proper way
  to write it would look like this:

  '<attrib_string="<...>">'

  Also, any attributes surrounded by the '\"' character are
  treated as string literals and are copied exactly as they are typed.
  If any strings in the attribute list contain nested attribute
  lists, they are not parsed. Strings are skipped during the
  parsing stage. There is an exception to this rule however:
  if you are specifically attempting to find a nested attribute,
  you can chain together the outer names to piece the path together.
  For example, in this string:

  '<player="<name=PLAYER1>">'

  The 'name' attribute can be accessed using 'player.name' as the
  target name. Note that this only works for nested attribute strings.
  Additionally, if multiple strings are nested, the names can
  be chained, like this 'v1.v2.v3...'

  @param context The snaky_context.
  @param origin The origin of the string to search.
  @param start Where in the original string the searching should start. Note
  that in most cases this may be equal to 'origin.' This should
  differ if you are using destination pointers like 'next_attrib_pos'
  in the snaky_attrib_info struct.
  @param attrib_name The name of the attribute to search for.
  @param buffer Where to place the value of the found attribute.
  If this is NULL, then the function will only return
  whether or not the attribute was found.
  @param buffer_size The size of 'buffer' in bytes.
  @param out_info A pointer to a snaky_attrib_info struct. If
  a valid pointer is given, the function outputs data into the
  given snaky_attrib_info struct.

  @return 1 if the attribute was successfully parsed, 0 if the
  function fails in any way.

  @see snaky_attrib_info
*/
SNAKY_API int snaky_read_target_attrib_buf(snaky_context *context, const char *origin, const char *start, const char *attrib_name, char *buffer, size_t buffer_size, snaky_attrib_info *out_info);
/**
  Same as snaky_read_target_attrib(...) but uses a snaky_string instead
  of a char buffer.

  @return 1 on success, 0 on failure.

  @see snaky_read_target_attrib_buf()
*/
SNAKY_API int snaky_read_target_attrib_str(snaky_context *context, const char *origin, const char *start, const char *attrib_name, snaky_string *buffer, snaky_attrib_info *out_info);
/**
  Searches the given string for the very next attribute and tries to parse its value.

  @note Because this function parses the next attribute found, two buffers are required;
  one for the name of the attribute parsed, as well as one for its value.

  To automatically walk a string and its attributes, pass a pointer into 'out_info'
  and then on the next call use 'out_info.next_attrib_pos' as the 'start' argument.

  @important When data types are parsed within a string, it can go 2 routes. The first route
  is the explicit route: this means the user directly placed a ':DATA_TYPE' part into
  the name of the attribute. The second route is the implicit route. The function will try
  to determine the type of the value. Because of this, it will never assume the SNAKY_DOUBLE
  or SNAKY_CHAR types. It can only ever assume SNAKY_BOOL, SNAKY_INT, or SNAKY_FLOAT.

  @see snaky_read_target_attrib_buf()
*/
SNAKY_API int snaky_read_attrib_buf(snaky_context *context, const char *origin, const char *start, char *name_buffer, size_t name_buffer_size, char *value_buffer, size_t value_buffer_size, snaky_attrib_info *out_info);
/**
  Same as snaky_read_attrib(...) but uses snaky_strings for the name and value
  char buffers.

  @see snaky_read_attrib_str()
*/
SNAKY_API int snaky_read_attrib_str(snaky_context *context, const char *origin, const char *start, snaky_string *name_str, snaky_string *value_str, snaky_attrib_info *out_info);

/**
  Adds an attribute to an attribute string.

  @note The function does nothing if the attribute
  already exists in the attribute string.

  @param context The snaky_context.
  @param buffer The original attribute string.
  @param buffer_size How large the attribute string is in bytes.
  @param attrib_name The name of the attribute.
  @param attrib_value The value of the attribute.
  @param start_pos Where the attribute should be added.
  If the start pos is the end of another attribute (the ';'),
  the new attribute is added directly after that other attribute.
  If the start pos is the end of an attribute string, another
  attribute string is created containing the new attribute.
  If the start pos is the start of an attribute string, it is
  added at the start of that attribute string. If the
  string is empty, a new attribute string is always created containing
  the new attribute. If the string is empty, then 'start_pos' can be
  NULL or it can point to the start of the string.

  @note The 'start_pos' argument can be obtained using the snaky_goto_attrib(...)
  function.

  @see snaky_goto_attrib()

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_add_attrib_buf(snaky_context *context, char *buffer, size_t buffer_size, const char *attrib_name, const char *attrib_value, const char *start_pos);
/**
  Same as snaky_add_attrib_buf(...) but uses a snaky_string instead.

  @see snaky_add_attrib_buf()
*/
SNAKY_API int snaky_add_attrib_str(snaky_context *context, snaky_string *str, const char *attrib_name, const char *attrib_value, const char *start_pos);

/**
  Searches the given string for a specific attribute and removes it entirely.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_remove_attrib_buf(snaky_context *context, char *str, const char *attrib_name);
/**
  Same as snaky_remove_attrib(...) but uses a snaky_string instead.

  @see snaky_remove_attrib()
*/
SNAKY_API int snaky_remove_attrib_str(snaky_context *context, snaky_string *str, const char *attrib_name);
/**
  Removes multiple attributes from an attribute string.

  When removing multiple attributes, the 'attribs' string
  must be its own attribute string.

  For example, if the target attribute string is:

  "{< x = 100, y = 200, z = 300 >}"

  To remove both the 'x' and 'z' attributes, you would use this
  function like so:

  'snaky_remove_attribs_buf(str, sizeof(str), "{< x; z; >}");'

  @note The attributes in the 'attribs' string are not defined.
  That is because they are only being removed, not set.
*/
SNAKY_API int snaky_remove_attribs_buf(snaky_context *context, char *str, const char *attribs);
/**
  Same as snaky_remove_attribs_buf(...) but uses a snaky_string instead.

  @see snaky_remove_attribs_buf()
*/
SNAKY_API int snaky_remove_attribs_str(snaky_context *context, snaky_string *str, const char *attribs);

/**
  Modifies an attribute value directly in a string.

  @note This function will not add the attribute to the
  string if it is not found.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_set_attrib_buf(snaky_context *context, char *buffer, size_t buffer_size, const char *attrib_name, const char *new_attrib_value);
/**
  Same as snaky_set_attrib(...) but uses a snaky_string instead.

  If the attribute is not found, it is automatically
  appended to the string, if possible.

  @see snaky_set_attrib_buf()
*/
SNAKY_API int snaky_set_attrib_str(snaky_context *context, snaky_string *str, const char *attrib_name, const char *new_attrib_value);
/**
  Modifies multiple attribute values directly in a string.

  To set multiple attributes, the 'attribs' string must be formatted
  like this:

  "<attrib_name=new_attrib_value,attrib_name2=new_attrib_value,...>"

  For example, using this attribute string:

  "<x=100,y=200>"

  To set both the 'x' and 'y' attributes at the same time, the function
  would be called like this:

  'snaky_set_attribs_buf(ctx, str, sizeof(str), "<x=300,y=150>");'

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_set_attribs_buf(snaky_context *context, char *str, size_t buffer_size, const char *attribs);
/**
  Same as snaky_set_attribs(...) but uses a snaky_string instead.

  @return 1 on success, 0 on failure.

  @see snaky_set_attribs_buf()
*/
SNAKY_API int snaky_set_attribs_str(snaky_context *context, snaky_string *str, const char *attribs);

/**
  Counts the number of attributes within an attribute string.
*/
SNAKY_API size_t snaky_count_attribs(snaky_context *context, const char *str);

/**
  Finds the next instance of an attribute within
  a string and returns a pointer to the start of
  the attribute name in the original string.

  If 'out_attrib_pos' is NULL, the function will not
  do anything. Otherwise, it will be equal to
  the character matching the snaky_goto_pos given.

  @see snaky_goto_pos
*/
SNAKY_API void snaky_goto_attrib(snaky_context *context, const char *str, const char *attrib_name, const char **out_attrib_pos, snaky_goto_pos pos);
/**
  Finds the given label within an attribute string
  and returns the position of it.

  Labels are used to organize and navigate large
  files more easily.

  Labels are expected to be on a single line, with no
  characters before or after the label's name.
  A label is created like this:

  "/[ LABEL NAME ]/"

  A full example of a label looks like this:

  "
  /[ Generic Options ]/
  <x = y>
  "

  @note For the 'label_name' parameter, you do not have to include
  the "/[" or "]/" characters, just the name of the label. In the
  example above, the label name string would just be "Generic Options."

  When using this function to go to the 'Generic Options' label,
  the returned character is the '<.'

  If 'out_pos' is NULL, the function will not do anything.
  Othwerise, it will be equal to the pointer to the
  first character after the label,
  or NULL if the label was not found.
*/
SNAKY_API void snaky_goto_label(snaky_context *context, const char *str, const char *label_name, const char **out_pos);

/**
  Obtains all the data within an attribute string.

  @note This function will not automatically initialize
  the map for you.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_generate_attrib_map(snaky_context *context, const char *str, snaky_attrib_map *map);
/**
  Obtains all the data within an attribute string,
  and generates a list of the entries.

  @note This function will not automatically initialize
  the list for you.

  @important When you are done with the attribute list later, use
  snaky_destroy_attrib_list(...).

  @return 1 on success, 0 on failure.

  @see snaky_destroy_attrib_list()
*/
SNAKY_API int snaky_generate_attrib_list(snaky_context *context, const char *str, snaky_attrib_list *list);
/**
  Destroys and frees any memory associated with the given
  attribute list.

  @see snaky_generate_attrib_list()
  @see snaky_attrib_list
*/
SNAKY_API int snaky_destroy_attrib_list(snaky_attrib_list *list);

/**
  Reads a character attribute value and obtains the actual
  char equivalent of it.

  @param str The string holding the character attribute value. This is
  not an attribute string.
  @param out_value A pointer to a char where the parsed value should
  be placed.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_parse_char(const char *str, char *out_value);
/**
  Reads a boolean attribute value and obtains
  the actual bool equivalent of it.

  @note The "OPPOSITE" attribute value is not accepted
  here.

  @note Valid boolean attribute include: 'TRUE,' 'ON,' 'FALSE,' and 'OFF.'

  @param str The string holding the boolean attribute value. This is not
  an attribute string.
  @param out_value A pointer to a bool where the parsed value should
  be placed.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_parse_bool(const char *str, bool *out_value);
/**
  Reads an integer attribute value and obtains the
  actual int equivalent of it.

  @param origin The start of the whole attribute string.
  @param str The string holding the integer attribute value. This is not
  an attribute string.
  @param out_value A pointer to an int where the parsed value should
  be placed.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_parse_int(snaky_context *context, const char *origin, const char *str, int *out_value);
/**
  Reads an unsigned integer attribute value and obtains
  the actual int equivalent of it.

  @see snaky_parse_int()
*/
SNAKY_API int snaky_parse_uint(snaky_context *context, const char *origin, const char *str, unsigned int *out_value);
/**
  Reads a float attribute value and obtains the
  actual float equivalent of it.

  @param origin The start of the whole attribute string.
  @param str The string holding the float attribute value. This is not
  an attribute string.
  @param out_value A pointer to a float where the parsed value should
  be placed.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_parse_float(snaky_context *context, const char *origin, const char *str, float *out_value);
/**
  Reads a double attribute value and obtains the
  actual double equivalent of it.

  @param origin The start of the whole attribute string.
  @param str The string holding the double attribute value. This is not
  an attribute string.
  @param out_value A pointer to a double where the parsed value should
  be placed.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_parse_double(snaky_context *context, const char *origin, const char *str, double *out_value);
/**
  Parses a value into a specified type.

  @param origin The start of the whole attribute string.
  @param str The string containing the value to parse.
  @param target_type The data type to parse the value into.
  @param out_value Where the parsed value should be placed.

  @important The SNAKY_ARRAY, SNAKY_STRING, and SNAKY_OBJECT
  data types do not work in this function.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_parse_value(snaky_context *context, const char *origin, const char *str, snaky_data_type target_type, void *out_value);
/**
  Reads an attribute value and inserts the read value
  into a block of memory.

  @param origin The origin of the whole attribute string.
  @param start Where the parsing should begin in the attribute
  string. In most cases, this may be equal to 'origin' unless
  you are using destination pointers like those in the
  snaky_attrib_info struct.
  @param attrib_name The name of the attribute to parse
  the value of.
  @param data_type The type of the element(s) being parsed.
  @param out_value The block of memory where the parsed
  values should be placed.
  @param num_elems The number of total elements
  that should be parsed. For arrays, it should be equal
  to the total number of elements in the array excluding any
  nested arrays. For example, for this array: '[2, 4, 6],'
  the 'num_elems' value should be 3. But for this array:
  '[[2, 4, 6], [11, 13, 15]],' the 'num_elems' value should
  be 6, since there are 6 integers in the entire array.
  @param elem_size The size of each element being parsed.
  @param out_info A pointer to a snaky_attrib_info struct.

  @return 1 on success, 0 on failure.

  @see snaky_attrib_info
*/
SNAKY_API int snaky_parse_target_attrib_value(snaky_context * context, const char *origin, const char *start, const char *attrib_name, snaky_data_type data_type, void *out_value, size_t num_elems, size_t elem_size, snaky_attrib_info *out_info);
/**
  Parses a data type into a string.

  For example, if SNAKY_CHAR is used,
  the buffer given will be equal to
  "char." This also means the maximum
  required buffer size is only 7, since
  "double" is the longest possible data
  type parsed.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_parse_data_type(snaky_context *context, snaky_data_type data_type, char *buffer, size_t buffer_size);

/**
  Uses snaky_obj_field objects alongside an attribute string
  to quickly parse values and assign them to a given struct.

  An example of how this works:

  Imagine you have a struct holding 2 integer values:

  @code
  struct Vector2
  {
	int x;
	int y;
  };
  @endcode

  Before parsing an attribute string holding the desired values,
  prepare some snaky_obj_field objects like so:

  @code
  snaky_obj_field fields[] = {
	{
		.name = "vec2.x",
		.data_type = SNAKY_INT,
		.offset = offsetof(Vector2, x),
		.size = sizeof(int)
		.count = 1
	},
	{
		.name = "vec2.y",
		.data_type = SNAKY_INT,
		.offset = offsetof(Vector2, y),
		.size = sizeof(int),
		.count = 1
	}
  };
  @endcode

  OR it could look like this:

  @code
  snaky_obj_field fields[] = {
	{
		"vec2.x",
		SNAKY_INT,
		offsetof(Vector2, x),
		sizeof(int)
	},
	{
		"vec2.y",
		SNAKY_INT,
		offsetof(Vector2, y),
		sizeof(int)
	},
  };
  @encode

  Now call this function like so:

  @code
  const char *attribs = "...";
  Vector2 my_vec2 = {0};
  snaky_read_object(attribs, &my_vec2, fields, 2);
  @endcode

  @note If the field being parsed is an array, the only
  thing you have to add is '.count = NUM_ELEMENTS_IN_ARRAY'
  in the respective snaky_obj_field struct. For example,
  for this array: '[2, 4, 6],' the '.count' value
  should be 3. But for this array: '[[2, 4, 6], [11, 13, 15]],'
  the '.count' value should be 6, since there are 6 integers
  in the entire array.

  @note If initializing the snaky_obj_field structs using the '.value'
  notation, the 'count' value does not need to be initialized to 1 because
  this function automatically defaults to 1 even if it is 0.
  It makes it explicit it is only 1 value, but it is not
  necessary. However, if you are not using the '.value' notation,
  then it will become necessary to set it to 1.

  @param origin The start of the originalattribute string.
  @param start Where the object to parse begins in the attribute string.
  In most cases, this may be equal to 'origin' unless you are using destination
  pointers like those in the snaky_attrib_info struct.
  @param target_struct A pointer to the struct where the parsed values should be assigned.
  @param fields An array of snaky_obj_field structs.
  @param num_fields The number of snaky_obj_field structs in the array given.
  @param out_info A pointer to a snaky_attrib_info struct.

  @return 1 on success, 0 on failure.

  @see snaky_attrib_info
*/
SNAKY_API int snaky_read_object(snaky_context *context, const char *origin, const char *start, void *target_struct, snaky_obj_field *fields, size_t num_fields, snaky_attrib_info *out_info);

/**
  Determines if a file exists.
*/
SNAKY_API bool snaky_file_exists(const char *file_path);
/**
  Obtains the size of a file in bytes.
*/
SNAKY_API long snaky_get_file_size(snaky_context *context, const char *file_path);
/**
  Opens a file for reading attribute lists from.

  @param file_path The file path.
  @param buffer Where the file's contents should be placed.
  @param buffer_size The size of 'buffer' in bytes.
  @param mode The file write mode to use.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_read_file_buf(snaky_context *context, const char *file_path, char *buffer, size_t buffer_size, snaky_fwrite_mode mode);
/**
  Same as snaky_read_file(...)
  but uses a snaky_string instead.

  @see snaky_read_file()
*/
SNAKY_API int snaky_read_file_str(snaky_context *context, const char *file_path, snaky_string *str, snaky_fwrite_mode mode);
/**
  Reads a file's contents and inserts it all into
  a snaky_attrib_map.

  @note This function will not automatically initialize
  the map for you.

  @return 1 on success, 0 on failure.

  @see snaky_attrib_maps
*/
SNAKY_API int snaky_read_file_map(snaky_context *context, const char *file_path, snaky_attrib_map *map, snaky_fwrite_mode mode);
/**
  Opens a file and writes an attribute list to it.

  @note If using SNAKY_FWRITE_TEXT, the entries in the map
  are automatically written to the file in their own
  attribute strings.

  @param file_path The file path.
  @param data The attribute data to write.

  @return 1 on success, 0 on failure.

  @see SNAKY_FWRITE_TEXT
*/
SNAKY_API int snaky_write_file_map(snaky_context *context, const char *file_path, snaky_attrib_map *map, snaky_fwrite_mode mode);
/**
  Opens a file and writes attribute strings to it.

  @note If using SNAKY_FWRITE_BINARY or SNAKY_FWRITE_ENCRYPT
  the function behaves the same as snaky_write_file_data(...).
  However, SNAKY_FWRITE_TEXT behaves differently, as it will
  write the string exactly as it is presented.

  @param file_path The file path.
  @param buffer The attribute string to write.
  @param mode The file write mode to use.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_write_file_buf(snaky_context *context, const char *file_path, const char *buffer, snaky_fwrite_mode mode);
/**
  Obtains the next line in a buffer that contains the lines from
  a read file.

  @param cursor A pointer to the string containing ALL of the file's lines.
  This is called the 'cursor' because as the file is read, this pointer
  is moved forward. Because of this, if you are using malloc() to create
  the char*, do not use that pointer here. Instead create another pointer and
  use that. Moving the malloc()-ed pointer forward will lead to undefined
  behavior.
  @param buffer Where the next line should be placed.
  @param buffer_size The size of 'buffer' in bytes.

  @return 1 on success, 0 on failure.

  @see snaky_read_file()
*/
SNAKY_API int snaky_get_next_line(char **cursor, char *buffer, size_t buffer_size);

/**
  Registers a constant that can be used in attribute strings later.

  Constants are single string values, such as 'PI' and should
  be equal to a single value.

  @note It is recommended to make all constants uppercase
  to keep them clearly separated from other values or functions.

  @param str The constant to define.
  @param value The value of the constant.

  @return 1 on success, 0 on failure.
*/
SNAKY_API int snaky_define_constant(snaky_context *context, const char *str, double value);
/**
  Registers an evaluation function that can be used in mathematical
  expressions in attribute strings later.

  Evaluation functions are single string values, such as 'sin' or 'round' and should
  take in a single value, and return a single result.

  When using functions in attribute strings, you must use the
  function name, then an opening '(' followed by the value, and then a closing
  ').'

  @param str The name of the function that will be used in the attribute string.
  @param func A pointer to the function to use.

  @return 1 on success, 0 on failure.

  @see snaky_eval_func
*/
SNAKY_API int snaky_define_eval_function(snaky_context *context, const char *str, snaky_eval_func func);
/**
  Registers a normal function that can be used in attribute strings later.

  A normal function can be customized more than an evaluation
  function. The return type, as well as a generic pointer to a list
  or structure of arguments is required.

  @note The internal function should take in a const char*, which will be equal
  to the string value of the attribute parsed inside of the function call.

  @important A mismatch in return type or argument type may result
  in undefined behavior.

  @param str The name of the function that will be used in the attribute string.
  @param return_type The data type that is returned by the function.
  @param func A pointer to the function to use. The function should return the same
  type as 'return_type,' and it should have 2 parameters: a float* representing
  the generic array of arguments represented as float values, and a size_t representing the
  number of arguments in the array.
  @param num_args The expected number of arguments the function will take in.

  @see snaky_define_eval_function()
*/
SNAKY_API int snaky_define_function(snaky_context *context, const char *str, snaky_data_type return_type, void *func, size_t num_args);

#endif // SNAKY_STRINGS_H
