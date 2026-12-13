# kenken
A C++ built Kenken generator engine

## Running the tests

Use Python 3 and a C++20 compiler with support for `<format>`. From the repository
root, run the following once to install CxxTest locally.

```sh
git clone --depth 1 https://github.com/CxxTest/cxxtest.git tests/.build/cxxtest
```

If you already have a CxxTest checkout, you can set `CXXTEST_ROOT` to its root
directory and skip the clone.

Run all suites or select one by name.

```sh
python tests/run.py
python tests/run.py GridComparisonTest
```

The script generates a runner from `tests/*Test.hpp`, compiles it with `g++`
(override with `CXX`), and runs it. Generated files stay in `tests/.build/`.
