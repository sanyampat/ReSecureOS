# Contributing

Before contributing, contact the maintainers to confirm contribution and redistribution terms; no repository license has been selected.

- Work on a separate branch and keep changes focused.
- Add a non-destructive regression test for each behavior change; use synthetic regular files and mocked device data.
- Run the native and sanitized CTest configurations in the README. Do not disable sanitizer checks to obtain a passing result.
- Keep build output, evidence files, credentials, device serials and private datasets out of Git.
- Document assumptions, failure modes, test scope and actual measurements. Never claim hardware safety or compliance based solely on synthetic tests.
- Open a pull request describing the change, tests, known limitations and individual contributions.

Never run destructive hardware tests as part of CI or routine development.
