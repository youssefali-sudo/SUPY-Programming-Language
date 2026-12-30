# SUPY frontend interoperability design

> Status: the C++ standard-library branch contains small output-safety helpers. SUPY source-level HTML, CSS, JavaScript modules, DOM bindings, and a browser runtime are not implemented.

## Implemented C++ helpers

- `supy::stdlib::html`: escapes text-node content and emits a basic text-only element after validating its tag name.
- `supy::stdlib::css`: validates a CSS property token and rejects common declaration-breaking characters and URL/expression constructs in basic values.
- `supy::stdlib::javascript`: emits JavaScript string literals using the shared JSON string escaper and can emit a constant string binding after validating the binding name.

These helpers intentionally do not parse or compile HTML, CSS, or JavaScript. They are not a sanitizer for arbitrary markup, CSS, or scripts, and they do not make untrusted source safe to execute. Attribute construction, URL policy, DOM access, CSP integration, and complete language parsers remain future work.

## Planned language-level direction

The long-term goal is for SUPY to orchestrate frontend assets without silently changing the semantics of the three established web languages:

1. HTML remains the document/markup format.
2. CSS remains the styling language.
3. JavaScript remains the browser scripting and interoperability language.
4. SUPY modules provide typed data, build orchestration, safe templating, and explicit bridges to browser APIs.

A possible future project layout:

```text
site/
  supy.toml
  src/
    main.supy
  web/
    index.html
    styles.css
    app.js
```

A future build command may validate the SUPY entry point and assemble declared assets. It must not claim to transpile the full HTML/CSS/JavaScript standards until parsers, diagnostics, source maps, and conformance suites exist.

## Required design and security gates

- Context-specific escaping: HTML text, HTML attributes, URL components, CSS values, and JavaScript strings are different contexts.
- Do not concatenate untrusted input into executable JavaScript or CSS.
- Keep script and style generation opt-in and auditable.
- Validate URLs against an explicit scheme policy before inserting them into attributes.
- Preserve source maps and useful diagnostics across generated assets.
- Test malformed Unicode, quotes, control characters, and injection-shaped inputs.
- DOM bindings require an explicit browser capability model; the native VM must not gain ambient browser or network access.

## Milestones

1. Complete safe text/identifier primitives and regression tests.
2. Add typed HTML node and attribute models with context-aware URL validation.
3. Add CSS token/value model rather than attempting to sanitize arbitrary CSS strings.
4. Add JavaScript AST or use an established parser; do not write a regex-based JavaScript parser.
5. Add the SUPY project manifest and asset pipeline.
6. Add opt-in DOM bindings, source maps, and browser integration tests.
