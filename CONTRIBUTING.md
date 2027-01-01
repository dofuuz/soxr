# Contributing

This repository primarily maintains **bug fixes and build fixes** for `libsoxr`.

- Large changes and new features are not accepted.
- Non-substantive changes (e.g., silencing warnings, fixing bugs with no observable impact) are also not accepted.

## Pull Requests

- Keep changes minimal relative to upstream `libsoxr` **0.1.3** (`945b592`).
- Keep PRs small, focused, and easy to review.
- Newly added C code may use **C99**.
- Avoid changing public APIs or existing behavior unless required to fix a critical bug.
- Verify that the build and tests pass (see [INSTALL](INSTALL) for build instructions).

## AI Usage

- AI-assisted contributions are okay. Just make sure you have reviewed and understood the changes.
- Disclose the AI tool/model in commit message trailer such as `Assisted-by:` or `Co-Authored-By:`:

  ```text
  Assisted-by: Antigravity (Gemini 4 Neon)
  ```

- Automated agents should include `🤖` in PR/issue titles, descriptions, and comments, and state their agent/model.
