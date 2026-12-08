if fs.exists('control.in')
    configure_file(
        input: 'control.in',
        output: 'control',
        configuration: pkg_conf,
    )
    configure_file(
        input: 'changelog.in',
        output: 'changelog',
        configuration: pkg_conf,
    )
endif
