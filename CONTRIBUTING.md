# Rules for this repository

## Commits: Conventional Commits

```
<type>(<optional scope>): <short description in the imperative>
```

Types: `feat`, `fix`, `docs`, `refactor`, `test`, `style`, `chore`. One commit is one logical
change; avoid catch-all commits such as `update` or `wip`.

## Code

- C++17, indentation with 4 spaces (see `.editorconfig`).
- C++ sources are formatted with `clang-format` (see `.clang-format`).
- Every file, class and public method gets a Doxygen comment, written in English.
- Comments explain the why and name restrictions.
- Documentation, console messages and on-screen text are written in English.
- `tinyxml2` is third-party code and is not modified.
- If behaviour changes, [`docs/ALGORITHMS.md`](docs/ALGORITHMS.md) and the list of known limitations
  are updated along with it.

## What does not belong in the repository

- Videos and recordings of people
- Object files and the built program
- Credentials
- Third-party material (images, audio, fonts) without a clarified license

## Before pushing

The [CI workflow](.github/workflows/ci.yml) builds the program on Ubuntu for every push to `main` and
every pull request. It does not start it, so the modes still have to be tried by hand.

- [ ] `make clean && make` runs through
- [ ] the affected modes have been tried with a camera
- [ ] the documentation matches the code
- [ ] `data/output/video2.avi` has not been changed by accident
