## Implemented rules

- `FATAL_SYSTEM_TASK_FIRST_ARGUMENT`
  Expecting 0, 1 or 2 as first argument to '$fatal' system task

- `CLASS_VARIABLE_LIFETIME`
  'automatic' lifetime for class variable not allowed

- `IMPLICIT_DATA_TYPE_IN_DECLARATION`
  Expecting net type (e.g. wire) or 'var' keyword before implicit data type

- `PARAMETER_DYNAMIC_ARRAY`
  Fixed size required for parameter dimension

- `HIERARCHICAL_INTERFACE_IDENTIFIER`
  Hierarchical interface identifier not allowed

- `PROTOTYPE_RETURN_DATA_TYPE`
  Expecting return data type or void for function prototype

- `DPI_DECLARATION_STRING`
  Expecting "DPI" or "DPI-C"

- `REPETITION_IN_SEQUENCE`
  Goto repeat '[->' and non-consecutive repeat '[=' operators not allowed

- `COVERPOINT_EXPRESSION_TYPE`
  Coverpoint expression should be of an integral data type

- `COVERGROUP_EXPRESSION`
  Expecting constant expression or non-ref covergroup argument

- `CONCATENATION_MULTIPLIER`
  Expecting constant expression as concatenation multiplier

- `PARAMETER_OVERRIDE`
  Expecting parentheses around parameter override

- `MULTIPLE_DOT_STAR_CONNECTIONS`
  Dot start port connection '.*' cannot appear more than once in the port list

- `SELECT_IN_EVENT_CONTROL`
  Select in event control not allowed

- `EMPTY_ASSIGNMENT_PATTERN`
  Empty assignment pattern ‘{} not allowed

- `MISSING_FOR_LOOP_INITIALIZATION`
  ‘for’ loop variable initialization required

- `MISSING_FOR_LOOP_CONDITION`
  ‘for’ loop conditional expression required

- `MISSING_FOR_LOOP_STEP`
  ‘for’ loop step required

- `FOREACH_LOOP_CONDITION`
  Multidimensional array select not allowed in foreach loop condition

- `SELECT_IN_WEIGHT`
  Select in weight specification not allowed

- `ASSIGNMENT_PATTERN`
  Expecting assignment pattern '{…} instead of concatenation

- `ASSIGNMENT_PATTERN_CONTEXT`
  Assignment pattern not allowed outside assignment-like context (could not determine data type)

- `SCALAR_ASSIGNMENT_PATTERN`
  Variable of 1-bit scalar type # not allowed as target of assignment pattern

- `TARGET_UNPACKED_ARRAY_CONCATENATION`
  Unpacked array concatenation not allowed as target expression

- `INSIDE_OPERATOR`
  'inside' operator in constant expression not allowed

- `INSIDE_OPERATOR_RANGE`
  Expecting curly braces {} around 'inside' operator range

- `TYPE_CASTING`
  Expecting tick before type casting expression

- `CIRCULAR_INHERITANCE`
  Class # extends itself

- `DUPLICATE_CLASS`
  Duplicate class #, already declared

- `DUPLICATE_CONSTRUCTOR`
  Duplicate constructor #, already declared

- `EXTEND_CLASS`
  Extending non existing class #

- `EXTERN_CONSTRAINT_UNDECLARED`
  Outer class constraint # was not declared extern inside class #

- `EXTERN_FUNCTION_UNDECLARED`
  Outer class function # was not declared extern inside class #

- `EXTERN_TASK_UNDECLARED`
  Outer class task # was not declared extern inside class #

- `EXTEND_INTERFACE_CLASS`
  Extending interface class # by non-interface class not allowed

- `IMPLEMENT_CLASS`
  Implementing non-interface class # by class not allowed

- `IMPLEMENT_INTERFACE_CLASS`
  Implementing non existing interface class #

- `TIME_VALUE`
  Unexpected white space between number and time value

- `MULTIPLE_BINS`
  Specification of multiple bins dimension not allowed

- `SYSTEM_FUNCTION_ARGUMENTS`
  Maximum number of arguments for # system function is #

- `WILDCARD_EQUALITY_OPERATOR`
  Expecting wildcard operator '==?' instead of '=?='

- `WILDCARD_INEQUALITY_OPERATOR`
  Expecting wildcard operator '!=?' instead of '!?='

- `EXPONENT_FORMAT_TIME_VALUE`
  Unexpected exponent format for time value

- `NOF_PARAMETER_OVERRIDES`
  Expected # parameter overrides, found #module; endmodule

- `MISSING_FUNCTION_IMPLEMENTATION`
  extern function is not implemented

- `MISSING_TASK_IMPLEMENTATION`
  extern task is not implemented

- `FUNCTION_IMPLEMENTATION_SCOPE`
  extern function implemented outside of its class scoped

- `TASK_IMPLEMENTATION_SCOPE`
  extern task implemented outside of its class scope

- `CONSTRAINT_IMPLEMENTATION_SCOPE`
  extern conxtraint implemented outside of its class scope

- `MODPORT_IMPORT_EXPORT_PORT`
  еxpected method name instead of interface signal name

- `EVENT_CONTROL_EXPRESSION`
  еxpected singular data type for event control expression instead of type

- `METHOD_OVERRIDE_ARGUMENT_NAME`
  argument name of method does not match of override

- `FUNCTION_IMPLEMENTATION_RETURN_TYPE`
  return type of function must be the same as prototype return type

- `FUNCTION_IMPLEMENTATION_INTERNAL_RETURN_TYPE`
  Internal return type for the implementation of extern method requires scope resolution

- `METHOD_IMPLEMENTATION_ARGUMENT_TYPE`
  Argument type of method must be the same as prototype argument type (non-standard use of type alias)

- `VOID_CAST_OF_VOID_FUNCTION`
  Void cast of void function not allowed

- `LOGICAL_NEGATION`
  Operand of type not allowed with logical negation

- `UNDECLARED_CELL`
  Cell must be declared

- `UNDECLARED_CONFIGURATION`
  Configuration must be declared

- `UNDECLARED_DESIGN`
  Design must be declared

- `INVALID_LIBLIST`
  Liblist must have at least one entry

- `DUPLICATE_EVENT`
   Duplicate event #, already declared at line # file #

- `ILLEGAL_EVENT`
   The following events must be of a singular data type:#

- `DUPLICATE_ENUM_LITERAL`
     Duplicate enumeration literal #, already declared at line # file #

- `DUPLICATE_COVER_CROSS`
    Duplicate cover cross #, already declared at line # file #

- `DUPLICATE_COVERGROUP`
    Duplicate covergroup #, already declared at line # file #

- `DUPLICATE_COVERPOINT`
   Duplicate coverpoint #, already declared at line # file #
   
- `DUPLICATE_CHECKER`
   Duplicate checker #, already declared at line # file #

- `UNDECLARED_CHECKER`
   Checker # is not declared
   
- `ILLEGAL_CHECKER_INSTANCE`
   Instance # of checker # not allowed in procedural code of checker

- `NAMED_PORT_CONNECTIONS`
  Use named connections when an instantiated module, interface, or program
  declares at least three ports. Empty connection lists are allowed.
  Under `CheckOptions.NAMED_PORT_CONNECTIONS`, set
  `checkIffNofPortsGreaterThan` to override the inclusive minimum, or set
  `elementKind` to a comma-separated list of `module`, `interface`, and
  `program`. All three kinds are enabled by default.
  An invalid value for either option produces a warning and uses the default
  for that option.
  For ordinary instantiations, the rule prefers an unambiguous nested module in
  the enclosing scopes. Otherwise it uses Surelog's binding before elaboration.
  When Surelog cannot resolve a nested module instantiated by `bind`, the
  rule can still check module-type targets, simple instance names in scope,
  and type-qualified instance lists accepted by Surelog if it can identify
  the added module unambiguously. Unresolved hierarchical targets may be missed.
  Surelog can resolve a nested module instantiated by `bind` to a same-named
  global module, causing the rule to check the global module's ports.
  When a SystemVerilog `config` selects a different declaration with a different
  port count, the rule may miss a violation or report one incorrectly.

- `SAME_FILE_BIND`
  Place a `bind` directive in a separate source file from the module it
  instantiates and from the target module declaration. The rule checks module
  targets, type-qualified instance lists accepted by Surelog, and simple
  instance names resolved in the enclosing source scopes. Hierarchical targets
  that Surelog cannot parse or resolve in its current mode are outside this
  check's scope.
  A `bind` that selects a `checker` made visible by `import pkg::*` in the
  target scope may be flagged if a module with the same name is declared
  in the file containing the `bind`.
  If the target and the bound nested module have the same enclosing module,
  a variable or net declared directly in the target can disambiguate a
  same-named `checker` from `import pkg::*`. Other shadowing cases may
  still cause missed violations.

- `MODULE_DECLARATION_STYLE`
  Use the same ANSI or non-ANSI port declaration style for modules with ports.
  By default, the style used by most project modules is expected. A tie produces
  no diagnostics. Under `CheckOptions.MODULE_DECLARATION_STYLE`, set `styleName`
  to `ANSI` or `non-ANSI` to enforce that style. An empty value selects the
  majority, and an invalid value produces a warning and selects the majority.
  Library files and the configured UVM source set do not count toward the
  majority and are skipped by the check.
