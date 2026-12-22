project('ExBlend', 'cpp',
  default_options : ['buildtype=release', 'b_ndebug=if-release', 'cpp_std=c++17'],
  meson_version : '>=0.64.0',
  version : '2.2.0'
)

core_sources = ['src/core/exblend.cpp', 'src/core/anim_deblend.cpp', 'src/core/cpu.cpp', 'src/core/kernels_c.cpp']

# Vendored AviSynth+ (3.7.5) and VapourSynth (API 4) headers.
incs = include_directories('include/avisynth', 'include/vapoursynth', 'src')

cxx = meson.get_compiler('cpp')
if cxx.get_argument_syntax() == 'msvc'
  # compat=1 reproduces the float sums of ExBlend v1.04 bit-exactly: strict single precision.
  add_project_arguments('/fp:precise', '/D_CRT_SECURE_NO_WARNINGS', language : 'cpp')
else
  add_project_arguments('-Wall', '-Wextra', '-ffp-contract=off', language : 'cpp')
  if host_machine.cpu_family() in ['x86', 'x86_64']
    add_project_arguments('-mfpmath=sse', '-msse2', language : 'cpp')
  endif
endif

# SIMD kernels, selected at runtime (cpu.cpp); the AVX2 file needs its own compiler flags.
simd_libs = []
cpu = host_machine.cpu_family()
if cpu in ['x86', 'x86_64']
  add_project_arguments('-DEXBLEND_X86', language : 'cpp')
  core_sources += 'src/core/kernels_sse2.cpp'
  simd_libs += static_library('kernels_avx2', 'src/core/kernels_avx2.cpp',
    include_directories : incs,
    cpp_args : cxx.get_id() == 'msvc' ? ['/arch:AVX2'] : ['-mavx2'],
    gnu_symbol_visibility : 'hidden',
    pic : true
  )
elif cpu == 'aarch64'
  add_project_arguments('-DEXBLEND_NEON', language : 'cpp')
  core_sources += 'src/core/kernels_neon.cpp'
endif

sources = core_sources + ['src/avs_plugin.cpp', 'src/vs_plugin.cpp', 'src/vs_anim_deblend.cpp']

threads = dependency('threads')

# VapourSynth only autoloads *.dylib on macOS, while Meson defaults to *.so for modules.
module_kwargs = {}
if host_machine.system() == 'darwin'
  module_kwargs += {'name_suffix' : 'dylib'}
endif

if get_option('python_package')
  # Same layout as the VapourSynth PyPI package autoloads from: site-packages/vapoursynth/plugins
  py = import('python').find_installation(pure : false)
  install_dir = join_paths(py.get_install_dir(), 'vapoursynth', 'plugins')
else
  install_dir = join_paths(get_option('prefix'), get_option('libdir'), 'vapoursynth')
endif

shared_module('ExBlend', sources,
  include_directories : incs,
  dependencies : threads,
  link_with : simd_libs,
  install : true,
  install_dir : install_dir,
  gnu_symbol_visibility : 'hidden',
  kwargs : module_kwargs
)

# Pair metrics against the 7-frame window of ExBlend v1.04, SIMD against C++: meson test -C build
core_test = executable('core_test', ['test/core_test.cpp'] + core_sources,
  include_directories : incs,
  link_with : simd_libs,
  build_by_default : false
)
test('core', core_test)
