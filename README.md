# External Tests for [Dyninst](https://github.com/dyninst/dyninst)

These are tests for Dyninst which do not fit within the framework of the [test suite](https://github.com/dyninst/testsuite).

## Building

Before building any of these examples, you need an existing build of Dyninst (see the Dyninst [wiki](https://github.com/dyninst/dyninst/wiki/Building-Dyninst) for details).

To configure the build, you can use

    cmake . -DDyninst_DIR=path/to/Dyninst/install/lib/cmake/Dyninst
    cmake --build .

## Running

Most of the tests are designed to examine some aspect of compiling or linking Dyninst. There are, however, a few tests that have a runtime aspect. These tests can be run using CTest like so:

    ctest .

A test that cannot run in this configuration, or on this host, is still
listed, and ctest reports it as Skipped. `ctest -V` shows the reason.

## Adding a test

Every test is added with `dyninst_add_test`, from
`cmake/common/ctest/DyninstAddTest.cmake`. It always creates the test: if
the test cannot be built or run in this configuration, ctest reports it
as skipped and says why. Tests are written in C++.

    dyninst_add_test(e_parser
      SOURCE_FILES parser.cpp
      DEPS Dyninst::symtabAPI
    )

`cmake/common` is a copy of Dyninst's, kept unchanged so that a test is
written the same way in both repositories; a change to it is made in
Dyninst and copied here, and the Shared CMake files workflow checks that
it still matches Dyninst's. [`cmake/common/README.md`](cmake/common/README.md)
describes the functions in full: their keywords, defining a requirement,
skipping, and where a test's output goes. There are no test types here,
so tests have no `TYPE`.

### Requirements

Most requirements come from Dyninst, in
`cmake/common/ctest/DyninstCommonTestRequirements.cmake`, so they mean the
same in both repositories; `cmake/DyninstTestRequirements.cmake` adds this
repository's own.  Each has the reason a test prints when it is not met:

| Requirement      | Met when                                  |
| :--------------- | :---------------------------------------- |
| `test_binaries`  | a test_binaries checkout is found         |
| `dynamic`        | `DYNINST_ENABLE_DYNAMIC_TESTS`            |
| `static_exe`     | the toolchain links static executables    |
| `codegen:<arch>` | Dyninst generates code for `<arch>`       |
| `host:<arch>`    | Dyninst was built on `<arch>`             |
| `native`         | Dyninst generates code for the host       |
| `static_rewrite` | Dyninst does not generate code for aarch64 |

[`cmake/common/README.md`](cmake/common/README.md) describes the shared
ones, and how `DYNINST_TEST_BINARIES_DIR` finds test_binaries.  No test
here uses it yet.

## Formatting the CMake files

The CMake files are formatted with [gersemi](https://github.com/BlankSpruce/gersemi),
at the version in `cmake/dependencies.versions` and with the settings in
`.gersemirc`. After configuring, `cmake --build . --target cmake-check`
lists the files that are not formatted, and `--target cmake-reformat`
formats them. The targets come from `cmake/common`;
[`cmake/common/README.md`](cmake/common/README.md) describes them.
