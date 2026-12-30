# Index

- [Introduction](#introduction)
- [Contributing Guidelines](#contributing-guidelines)
- [Code guidelines](#code-guidelines)
- [Must-know](#must-know)

# Introduction

Hello, dear contributor.

This is the Lavi programming language.
It is designed to be lightweight and easy to use.

Please, read the contributing guidelines carefully.

Thank you.

# Contributing Guidelines

## Help with English
As the writer of this language is not a native English speaker, please write in clear and simple English. Fix all misspellings and grammatical errors you find.

## Patches

When writing a bug fix in a patch, please make it with as few modifications as possible

## Where to send your changes

The stable version is the most recent branch which ends with `x`, such as
`1.10.x`. The beta version is in `master`.

- **New feature, which the language never had:** open a pull request to
  `master`.
- **Fix of a feature which already exists in the stable version:** open a pull
  request to the stable branch, such as `1.10.x`. Then merge the stable branch
  into `master`.
- **Fix of a feature which is only in the beta:** commit directly to `master`.

## Release a new stable version

These are the steps to make the beta the new stable version. The examples
release `1.10.0`, when `master` is `1.10.0-beta` and the stable branch is
`1.9.x`.

1. Merge the old stable branch into `master`, and check that the CI passes.
   Keep the `VERSION` of `master`.
2. Create the branch `1.10.x` from `master`. Remove the `-beta` suffix from
   `VERSION`, commit only this change and push the branch:

   ```sh
   git switch -c 1.10.x
   echo "1.10.0" > VERSION
   git commit -am "Bump version from 1.10.0-beta to 1.10.0"
   git push -u origin 1.10.x
   ```

   `VERSION` must change in the last commit of the push. If not, the CI does
   not create the release.
3. In `master`, change `VERSION` to the next beta:

   ```sh
   git switch master
   echo "1.11.0-beta" > VERSION
   git commit -am "Bump version from 1.10.0-beta to 1.11.0-beta"
   git push
   ```

4. Wait for the CI of `1.10.x`. It creates the tag and the release, and uploads
   the files.
5. Review the release notes created by the CI. It lists the commits since
   the last stable release (for example, `1.9.19...1.10.0`) under `Features`,
   `Fixes` and `Other changes`. Add a `Breaking changes` section if needed.
   To update the release, save the edited notes in `notes.md` and run the
   following command.

   ```sh
   gh release edit 1.10.0 --notes-file notes.md
   ```

6. Delete the old stable branch. First, check that `master` has all its commits
   and that no open pull request uses it. The tags are kept:

   ```sh
   git fetch
   git log origin/master..origin/1.9.x  # must be empty
   gh pr list --base 1.9.x              # must be empty
   git push origin --delete 1.9.x
   git branch -d 1.9.x
   ```

7. Change the name of the stable branch in this file and in
   `utility/lvperfcmp/src/main.lv`, which compares with the last stable release.

## Issue labels

- **`next-beta`:** the issue will be worked on only in the next beta, and not in
  the current beta, which is in `master`.
- **`beta-regression`:** the bug was introduced in the current beta, and does not
  happen in the stable version.

## Test your changes

Every change in behavior must have specs. Write them in Lavi, inside the
`spec/` folder:

- `spec/high-level/` for language features, such as classes and loops.
- `spec/std/` for the built-in classes, such as `String` and `File`.
- `spec/system/` for system tests, such as the examples of the website.

To test C++ code which can't be tested from Lavi, such as the lexer, write
the specs in C++, inside `spec/cpp/`. CMake builds one executable for each
file, and `lvspec` runs them before the Lavi specs.
It builds them first when something changed.

Make sure that the new specs fail without your change and pass with it.

The specs must always run with the `lavi` and the `lvspec` installed in the
system, and never with the ones in the build folder. System tests must
represent exactly the state of the end user's machine, so install a release
build, which is what the users have.

Before you commit, build and install the project, and run all the specs from
the root of the repository:

```sh
cmake -DCMAKE_BUILD_TYPE=Release -B build .
cmake --build build --parallel
sudo cmake --install build
lvspec
```

To run a single file, pass its name:

```sh
lvspec class_spec.lv
```

## Optimizations

When you resolve an optimization issue, compare the performance with
`lvperfcmp`. Run it from the root of the repository:

```sh
lvperfcmp <script>
```

# Code guidelines

## Code style

### General Code Style
- Use 2 spaces for indentation.
- Keep lines under 80 characters when possible.
- Use descriptive names for variables and functions.

### Code style in Lavi
- Use snake_case for variable and function names.
- Use PascalCase for class names.

### Code style in C++
- Use snake_case for variable, function and class names.

## Must-know

### Converting C++ values to Lavi objects

To convert a C++ value to a Lavi object, you can use the `lavi::lang::api::to_object` function. For example:

```cpp
auto lavi_false = lavi::lang::api::to_object(interpreter, false);
auto lavi_true = lavi::lang::api::to_object(interpreter, true);
auto lavi_number = lavi::lang::api::to_object(interpreter, 42);
auto lavi_string = lavi::lang::api::to_object(interpreter, "hello");
```