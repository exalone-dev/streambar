wl_scanner = find_program('wayland-scanner')
wl_protos_dep = dependency('wayland-protocols', version: '>=1.40')
wl_protocol_dir = wl_protos_dep.get_variable(pkgconfig: 'pkgdatadir')

wl_scanner_code = generator(
  wl_scanner,
  output: '@BASENAME@-protocol.c',
  arguments: ['private-code', '@INPUT@', '@OUTPUT@'])

wl_scanner_header = generator(
  wl_scanner,
  output: '@BASENAME@-protocol.h',
  arguments: ['client-header', '@INPUT@', '@OUTPUT@'])

wl_xmls = [
  wl_protocol_dir + '/stable/xdg-shell/xdg-shell.xml',
  wl_protocol_dir + '/staging/ext-workspace/ext-workspace-v1.xml',
  wl_protocol_dir + '/staging/fractional-scale/fractional-scale-v1.xml',
  wl_protocol_dir + '/stable/viewporter/viewporter.xml',
]

raw_layer_shell_header = wl_scanner_header.process('wlr-layer-shell-unstable-v1.xml')

header_patch = custom_target(
  'patch_layer_shell_header',
  input: raw_layer_shell_header,
  output: 'wlr-layer-shell-unstable-v1-protocol.h',
  command: ['python3', files('patch_header.py'), '@INPUT@', '@OUTPUT@'])

wayland_sources = [
  wl_scanner_code.process(wl_xmls),
  wl_scanner_header.process(wl_xmls),

  wl_scanner_code.process('wlr-layer-shell-unstable-v1.xml'),
  header_patch,
]

