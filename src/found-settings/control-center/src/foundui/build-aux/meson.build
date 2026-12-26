add_languages('cpp', native: true)
post_install = executable('found-post-install', 'meson/post-install.cpp',
  native: true, install: false, override_options: ['cpp_std=c++17'])
meson.add_install_script(post_install, control_center_datadir)
