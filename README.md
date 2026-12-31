# snaky_strings

**snaky_strings** is a simple C library used to create attribute lists that describe objects or collections of data.

An example of a snaky_string looks like this:

```
{< x:int = 20; y:int = 50; >};
{< z:int = y - x; >};

/[ This is a Label! ]/
{< key = value; >};

/* functions like cos and rads can be used! */
{< degs:float = 60.0; angle:float = cos(to_rads(degs)); >};

/* attribute strings can be nested to create object-like structures */
{< obj = {< x_pos:int = 30; y_pos:int = 45; color = white >}; >};

/* those values above can also be referenced like so: */
{< value1:float = angle; value2:int = obj.x_pos; >};
```

## Features

- Creating attribute strings holding 'key = value' pairs
- Works with Exprium to define custom mathematical expressions, functions, and variables
- Functions for parsing certain types (bool, int, float, etc.)
- Functions for moving within a file or string
- Functions for bundling up snaky_strings into a map or list
- Dynamically and directly modifying attribute strings (adding, setting, and removing attributes)
- Reading and writing to files using differing modes (text, binary, encrypt)
- Using objects (nested attribute strings) to hold collections of data
- Creating comments and labels within a file holding snaky_string data
- Creating and saving object templates to quickly parse attribute data and insert it into memory

## Documentation and Information

Please refer to the snaky_strings documentation <a href="docs/html">here</a>.
