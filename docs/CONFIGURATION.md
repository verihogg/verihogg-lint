# Linter Configuration

The linter uses a YAML-based configuration file (`.verihogg-lint.yaml` or `.verihogg-lint.yml`).

## File Discovery

The linter searches for the configuration file in the following order:

1. Path provided via `--config-file=<path>`.
2. Upward directory traversal starting from the target source file's directory.
3. Upward traversal starting from the current working directory (CWD).
4. If no file is found, default settings are used.

## Schema

### 1. `profile`

Sets a predefined baseline for rule severities.

* `default`: All rules enabled, severity `warning`.
* `strict`: All rules enabled, severity `error`.
* `relaxed`: Only critical rules enabled (e.g., `DUPLICATE_*`).

### 2. `defaults`

Global settings applied to all rules.

* `severity`: (`error`, `warning`, `info`) - Global fallback severity.
* `exclude`: List of glob patterns. Files matching these patterns are ignored by the linter (e.g., `build/**`).

### 3. `checks`

Per-rule overrides. The key is the rule's `idName` (e.g., `DUPLICATE_CLASS`).
*(You can get a full list of rules by running `verihogg-lint --list-rules`)*.

* `enabled`: (`true`, `false`) - Enable or disable the rule.
* `severity`: (`error`, `warning`, `info`) - Override the severity for this rule.

### 4. Custom Parameters

Rules can accept arbitrary parameters. The linter parses them into `int`, `bool`, `string`, or `list of strings`.

Example:

```yaml
checks:
  LONG_IF_ELSE:
    maxChainSize: 10
  FORK_VARIABLE_ACCESS:
    elementKind: [variable, ref_argument]
```

## Severity and Exit Codes

The linter overrides the default Surelog output tags based on the configured severity level. This directly affects the process exit code, making it safe for CI/CD pipelines:

| Severity | Output Tag | Affects Error Count | Process Exit Code |
| :--- | :--- | :--- | :--- |
| `error` | `[ERR:LNxxxx]` | Yes | `2` (Failure) |
| `warning` | `[WARN:LNxxxx]`| No | `0` (Success) |
| `info` | `[INFO:LNxxxx]`| No | `0` (Success) |

*Note: If no errors are found, the exit code is `0` regardless of warnings or info messages.*

## Full Example

```yaml
# Set a baseline for all rules
profile: strict

# Global settings that apply to everything
defaults:
  severity: warning       # Default severity for all rules
  exclude:                # Ignore generated code and third-party libraries
    - "build/**"
    - "third_party/*"

# Per-rule overrides
checks:
  DUPLICATE_CLASS:
    severity: error       # Escalate this specific rule to a blocking error
  
  LONG_IF_ELSE:
    enabled: false        # Completely disable this rule
    maxChainSize: 10      # Pass a custom parameter (if supported by the rule)
```
