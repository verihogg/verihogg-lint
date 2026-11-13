# LN0813: scope and remaining limits

LN0813 obtains key locations from the Surelog AST and uses UHDM links to find
assignment targets. It compares immediate keys independently in each pattern.
Ordinary and explicitly typed patterns share the same checking path.

Numeric comparison requires a proven index context. Integral literals and
supported constant expressions retain their width and signedness. Array typedef
dimensions are consumed before the packed dimensions of the element type.

Non-overridable value and type parameters can be resolved in modules, packages
and supported procedural blocks, including declarations in the same source
compilation unit (which remain invisible to packages). Package constants are resolved on demand,
including qualified dependencies and unambiguous direct imports. Declaration
cycles do not justify substituting a value: only proven values are retained.

Remaining limitations:

- With elaboration disabled, replaceable instance value/type parameters have no
  single proven value/type. Their defaults are not substituted. Structural
  duplicate checks remain available.
- Class members, function/task scopes, generate scopes, complex user-defined
  types and transitive import/export namespaces do not have complete semantic
  resolution. Ambiguous or unsupported bindings remain unknown.
- The evaluator supports its existing arithmetic, shifts, binary bitwise
  operations and integral power. Unary bitwise negation, conditional expressions,
  general slices and other unsupported expressions use structural comparison.
- Unknown bits are not fully modelled, including conversion to two-state index
  types. Equivalent string escape spellings are not canonicalized.
- Generated enum ranges are omitted by this Surelog AST/UHDM. Potentially
  shadowed numbered names are conservatively left unresolved.
- Different type-key aliases are not equated solely because their underlying
  types match. This style policy requires a separate specification.
- Width and arithmetic-work limits intentionally bound numeric evaluation.
- Source columns are inherited from Surelog. Its first-line include indentation
  offset is not corrected by a local whitespace heuristic.
- Some otherwise valid forms are rejected by Surelog before this rule, including
  the tested procedural-block imports, explicit package lifetimes, typed
  replication example and forward package-import cycle.

These limits are separate from the corrected classification of type parameters,
ordinary array typedef/initializer/typed-pattern contexts, implicit localparam
types, unrelated declarations and resolvable package dependencies.
