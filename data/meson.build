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

    i18n.merge_file(
        input: 'obconf-mime.xml.in',
        output: 'obconf-mime.xml',
        type: 'xml',
        po_dir: meson.project_source_root() / 'po',
        install: true,
        install_dir: install_mimepkgdir,
    )

    i18n.merge_file(
        input: 'x-openbox-theme.desktop.in',
        output: 'x-openbox-theme.desktop',
        type: 'desktop',
        po_dir: meson.project_source_root() / 'po',
        install: true,
        install_dir: install_kdemimedir,
    )

else
    desktop_file = configure_file(
        input: 'obconf.desktop.in',
        output: 'obconf.desktop',
        copy: true,
        install: true,
        install_dir: install_desktopdir,
    )

    configure_file(
        input: 'obconf-mime.xml.in',
        output: 'obconf-mime.xml',
        copy: true,
        install: true,
        install_dir: install_mimepkgdir,
    )

    configure_file(
        input: 'x-openbox-theme.desktop.in',
        output: 'x-openbox-theme.desktop',
        copy: true,
        install: true,
        install_dir: install_kdemimedir,
    )
endif

desktop_utils = find_program('desktop-file-validate', required: false)
if desktop_utils.found()
    test('Validate desktop file', desktop_utils, args: [desktop_file])
endif

install_data(
    'obconf.svg',
    install_dir: install_icondir,
)
