project('streambar', 'cpp', default_options: ['cpp_std=c++20'])
wayland_client = dependency('wayland-client')
cairo = dependency('cairo')
pangocairo = dependency('pangocairo')
executable('streambar', 
  ['streambar.cpp', 'data_sourcer.cpp'],
  dependencies: [wayland_client, cairo, pangocairo])
