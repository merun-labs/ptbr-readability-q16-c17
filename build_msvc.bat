@echo off
cl /nologo /O2 /std:c17 /W4 /WX /fp:precise /c src/readability_q16_tu.c /Fo:tu.obj
if errorlevel 1 exit /b 1
cl /nologo /O2 /std:c17 /W4 /WX /fp:precise src/bench_readability.c tu.obj /Fe:bench_readability.exe
if errorlevel 1 exit /b 1
python verify_readability_z3.py
if errorlevel 1 exit /b 1
bench_readability.exe
