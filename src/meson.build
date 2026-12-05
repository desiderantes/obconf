obconf_sources = [
    obconf_resources,
    files(
        'about.c',
        'appearance.c',
        'archive.c',
        'desktops.c',
        'dock.c',
        'main.c',
        'margins.c',
        'mouse.c',
        'moveresize.c',
        'preview.c',
        'preview_update.c',
        'theme.c',
        'tree.c',
        'windows.c',
    ),
]

obconf_deps = [
    obrender_dep,
    obt_dep,
    glib_dep,
    gio_dep,
    libsn_dep,
    gtk_dep,
    gdk_pixbuf_dep,
    cairo_dep,
    xml_dep,
    x11_dep,
]
if use_nls
    obconf_deps += intl_dep
endif

executable(
    'obconf',
    obconf_sources,
    dependencies: obconf_deps,
    c_args: [
        f'-DLOCALEDIR="@localedir@"',
        f'-DTHEMEDIR="@themedir@"',
        '-DG_LOG_DOMAIN="Obconf"',
    ],
    export_dynamic: true,
    install: true,
)
