@echo off
rem Local MSVC build: ExBlend.dll for AviSynth+ and VapourSynth (x64) in build\
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist build mkdir build
set FLAGS=/nologo /O2 /EHsc /std:c++17 /fp:precise /W4 /MT /DNDEBUG /DEXBLEND_X86 /D_CRT_SECURE_NO_WARNINGS /Iinclude\avisynth /Iinclude\vapoursynth /Isrc
set CORE=src\core\exblend.cpp src\core\anim_deblend.cpp src\core\cpu.cpp src\core\kernels_c.cpp src\core\kernels_sse2.cpp build\kernels_avx2.obj
cl %FLAGS% /arch:AVX2 /c src\core\kernels_avx2.cpp /Fobuild\ /Fdbuild\ || exit /b 1
cl %FLAGS% /LD %CORE% src\avs_plugin.cpp src\vs_plugin.cpp src\vs_anim_deblend.cpp ^
  /Fobuild\ /Fdbuild\ /Febuild\ExBlend.dll /link /NOLOGO || exit /b 1
cl %FLAGS% test\core_test.cpp %CORE% /Fobuild\ /Fdbuild\ /Febuild\core_test.exe /link /NOLOGO || exit /b 1
