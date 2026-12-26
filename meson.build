project('streambar', ['cpp', 'c'], version: '0.1.0', license: 'GPL-3.0-or-later', default_options: ['cpp_std=c++20'])
wayland_client = dependency('wayland-client')
cairo = dependency('cairo')
pangocairo = dependency('pangocairo')

subdir('protocols')

executable('streambar', 
  ['streambar.cpp', 'data_sourcer.cpp', 'formatter.cpp'] + wayland_sources,
  dependencies: [wayland_client, cairo, pangocairo], 
  install: true)
