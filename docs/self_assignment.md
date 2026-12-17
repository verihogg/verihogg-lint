# LN0812: structural self-assignment

LN0812 compares direct references on the two sides of ordinary blocking,
non-blocking and unmodified continuous assignments. It preserves member paths,
index boundaries and the distinction between fixed, ascending indexed and
descending indexed slices. Parenthesized references are accepted. For supported
binary literals, the case of the base marker (`b` or `B`) is ignored.

Simple selector names must resolve to the same value declaration. Supported
declarations include variables, nets, module/interface ports, function/task
arguments and locals, value parameters, localparams, enum members, for/foreach
indices and generate-loop indices. Lookup follows the nearest lexical scope,
including sequential/parallel blocks and generate blocks. A function or type
name cannot be substituted with an outer value of the same name. No constant
values or type widths are evaluated.

Calls and side effects in selectors are excluded. The rule does not prove
equivalence of computed indices, different qualifications, aliases or casts.
Class member/inheritance and imported namespace lookup are not implemented;
unresolved selector names remain unchecked. Plain references and locally bound
selectors do not require those mechanisms.

Assignments inside expressions, compound assignments, procedural assign/force,
intra-assignment delays and continuous assignments with delay/drive-strength
modifiers are outside this check. Such constructs can have effects beyond
assigning the current value back to the same reference.
