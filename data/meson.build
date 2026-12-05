obconf_resources = gnome.compile_resources(
    'obconf-resources',
    'obconf.gresource.xml',
    c_name: 'obconf',
)

if use_nls
    desktop_file = i18n.merge_file(
        input: 'obconf.desktop.in',
        output: 'obconf.desktop',
        type: 'desktop',
        po_dir: '../po',
        install: true,
        install_dir: install_desktopdir,
    )
else
    desktop_file = configure_file(
        input: 'obconf.desktop.in',
        output: 'obconf.desktop',
        copy: true,
        install: true,
        install_dir: install_desktopdir,
    )
endif

desktop_utils = find_program('desktop-file-validate', required: false)
if desktop_utils.found()
    test('Validate desktop file', desktop_utils, args: [desktop_file])
endif

install_data(
    'obconf.xml',
    install_dir: install_mimepkgdir,
)

install_data(
    'x-openbox-theme.desktop',
    install_dir: install_kdemimedir,
)

install_data(
    'obconf.svg',
    install_dir: install_icondir,
)
