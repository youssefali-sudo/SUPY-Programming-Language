# SUPY SQL and Database Integration Design

> Status: design only. SQL execution and database connectors are not implemented in Bootstrap 0.1.

## Principles

1. SQL values are always passed through bound parameters.
2. Query structure and data values are distinct.
3. Database access is an explicit capability granted to a program.
4. Connections, statements, cursors and transactions have deterministic lifetimes.
5. Errors are structured and must not leak credentials or full connection secrets.
6. The language core does not depend on one database vendor.

## Proposed API direction

The exact syntax is not frozen. A future API may look like:

```supy
let db = database.open("app.db")
let rows = db.query(
    "SELECT id, name FROM students WHERE age >= ?",
    [18]
)
```

This is illustrative syntax only. It is not accepted by the current compiler.

## Planned layers

- Query value model: SQL text plus a typed parameter list.
- Prepared statement interface: prepare, bind, execute, fetch and close.
- Transaction interface: begin, commit, rollback and scoped cleanup.
- Driver interface: common operations with backend-specific implementations.
- Migration tooling: versioned schema changes with checksums and rollback policy.
- Capability layer: explicit permission to open a database and perform operations.

## Initial backend order

1. SQLite for embedded development and automated tests.
2. PostgreSQL after the driver interface and transaction semantics stabilize.

## Security requirements

- Never construct SQL by concatenating untrusted values.
- Bind parameters using the database driver's native parameter API.
- Identifiers such as table and column names cannot be treated as ordinary value parameters; dynamic identifiers require strict allowlists or a safe query-builder API.
- Apply configurable query timeouts, result-size limits and connection limits.
- Keep credentials out of source code, logs, error messages and crash reports.
- Use transactions for multi-step changes and test rollback behavior.
- Do not claim SQL injection prevention until adversarial tests cover every query API.

## Required tests

- Parameter binding for strings, integers, nulls and binary values.
- Quotes, Unicode and unusual input values.
- Invalid SQL and missing parameters.
- Transaction commit and rollback.
- Connection interruption and resource cleanup.
- Query/result limits and timeout behavior.
- Driver conformance tests shared by SQLite and future backends.

## Release gate

The SQL layer must remain unavailable in the language until parameter binding, capability permissions, resource limits and integration tests are implemented.
