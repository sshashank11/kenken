"""Generate, compile and run the KenKen CxxTest suites."""

import os
from pathlib import Path
import subprocess
import sys

tests = Path(__file__).resolve().parent
build = tests / ".build"
build.mkdir(exist_ok=True)
cxxtest = Path(os.environ.get("CXXTEST_ROOT", build / "cxxtest")).resolve()
generator = cxxtest / "bin" / "cxxtestgen"
if not generator.is_file():
    sys.exit("Set CXXTEST_ROOT to the directory containing bin/cxxtestgen "
             "or install CxxTest in tests/.build/cxxtest.")

runner = build / "runner.cpp"
binary = build / ("runner.exe" if os.name == "nt" else "runner")
suites = sorted(tests.glob("*Test.hpp"))
subprocess.run([sys.executable, generator, "--error-printer", "--have-eh",
                "-o", runner, *suites], check=True)
deps = tests.parent / ".deps" / ("windows" if os.name == "nt" else "linux")
extra = (["-I", deps, deps / "sqlite3.o"] if os.name == "nt" else
         ["-I", deps / "include", "-L", deps / "lib", "-lsqlite3", "-ldl"])
subprocess.run([os.environ.get("CXX", "g++"), "-std=c++20", "-pthread", "-isystem", cxxtest,
                runner, tests.parent / "play" / "BoardNavigation.cpp", "-o", binary, *extra], check=True)
sys.exit(subprocess.call([binary, *sys.argv[1:]]))
