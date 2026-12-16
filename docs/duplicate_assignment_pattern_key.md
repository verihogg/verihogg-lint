# LN0813: scope and remaining limits

LN0813 obtains key locations and assignment targets from the Surelog AST.
It runs once on the filtered source-file set supplied by the dispatcher;
that same set is used for declaration lookup. It does not traverse UHDM.
It compares immediate keys independently in each pattern.
Ordinary and explicitly typed patterns share the same checking path. Procedural
and continuous assignments resolve plain target identifiers and supported array
element selections. ANSI and non-ANSI module ports use the same type/index
analysis as ordinary declarations, including inherited ANSI port types and
non-ANSI ports completed by a separate variable/net declaration.

Numeric comparison requires a proven index context. Integral literals and
supported constant expressions retain their width and signedness. Parameter
type inference retains fill semantics: an implicitly typed parameter without a
declared range uses at least 32 bits for a bare '0/'1 initializer (including
parentheses). Operator results such as +'1 retain their self-determined size
during inference; explicit parameter types still provide their declared width.
References to these parameters use the resulting stored width and signedness.
Array typedef dimensions are consumed before the packed dimensions of the
element type.

Non-overridable value and type parameters can be resolved in modules, packages
and supported procedural blocks, including declarations in the same source
compilation unit (which remain invisible to packages). Package constants are
resolved on demand, including qualified dependencies and unambiguous direct
imports. Name lookup uses the reference point in the expanded AST, including
references in parameter/port headers and in constant/type declarations. A later
declaration or import cannot change an earlier dependency. Proven constant
values are cached by declaration identity, and each initializer is evaluated
with the names visible at that initializer. Includes and macros retain their
logical occurrence order without comparing physical line numbers. Assignment
targets are resolved by lexical lookup at the lvalue, so a late shadowing
variable cannot replace an earlier visible target. Intra-assignment delays,
event controls and repeat event controls retain the same target lookup.

Explicit imports take precedence over wildcard candidates already visible in
their lexical scope, regardless of the order of those imports or comma-separated
import syntax. Imported value
constants can specify fixed array dimensions without being mistaken for index
types. Declaration cycles do not justify substituting a value: only proven
values are retained.

Remaining limitations:

- With elaboration disabled, replaceable instance value/type parameters have no
  single proven value/type. Their defaults are not substituted. Structural
  duplicate checks remain available.
- Class members, function/task scopes, generate scopes, complex user-defined
  types and transitive import/export namespaces do not have complete semantic
  resolution. Additional packed dimensions on an aliased type are not fully
  resolved. Hierarchical/member/concatenated assignment targets are not
  semantically matched. Ambiguous or unsupported bindings remain unknown.
- Arithmetic, shifts, binary bitwise operations and integral powers are
  evaluated at widths up to 64 bits. Keys that require a wider operation use
  structural comparison. Wide integral literals can still be compared
  numerically within the literal width limit. Unary bitwise negation,
  conditional expressions and general slices also use structural comparison.
- Unknown bits are not fully modelled, including conversion to two-state index
  types. Equivalent string escape spellings are not canonicalized.
- Generated enum ranges are omitted by this Surelog AST. Potentially
  shadowed numbered names are conservatively left unresolved.
- Different type-key aliases are not equated solely because their underlying
  types match. This style policy requires a separate specification.
- Source columns are inherited from Surelog. Its first-line include indentation
  offset is not corrected by a local whitespace heuristic.
- Some otherwise valid forms are rejected by Surelog before this rule, including
  the tested procedural-block imports, explicit package lifetimes, typed
  replication example, implicit range-only var port types and forward
  package-import cycle.

These limits are separate from the corrected classification of type parameters,
ordinary array typedef/initializer/typed-pattern contexts, implicit localparam
types, unrelated declarations and resolvable package dependencies.
