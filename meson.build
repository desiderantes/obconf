project(
    'obconf',
    'c',
    version: '2.0.4',
    license: 'GPL-2.0-or-later',
    meson_version: '>= 1.10.0',
    default_options: [
        'c_std=gnu23',
        'warning_level=2',
        'b_ndebug=if-release',
    ],
)

gnome = import('gnome')
i18n = import('i18n')
fs = import('fs')
cc = meson.get_compiler('c')

obconf_version = meson.project_version()
obconf_bugreport = 'http://bugzilla.icculus.org'

# Resolved paths for C macros
prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
localedir = prefix / get_option('localedir')
themedir = datadir / 'openbox' / 'themes'

# Installation directories (relative to prefix unless overridden as absolute)
install_icondir = get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
install_desktopdir = get_option('datadir') / 'applications'
install_mimepkgdir = get_option('datadir') / 'mime' / 'packages'
install_kdemimedir = get_option('datadir') / 'mimelnk' / 'application'

# Compiler flags and global defines
add_project_arguments(
    cc.get_supported_arguments(['-fno-strict-aliasing', '-Wno-unused-parameter']),
    language: 'c',
)

if get_option('buildtype') == 'debug'
    add_project_arguments('-DDEBUG=1', language: 'c')
elif get_option('buildtype') in ['release', 'minsize']
    add_project_arguments('-DG_DISABLE_ASSERT', language: 'c')
endif

project_name = meson.project_name()
add_project_arguments(
    f'-DPACKAGE_NAME="@project_name@"',
    f'-DPACKAGE_VERSION="@obconf_version@"',
    f'-DPACKAGE_BUGREPORT="@obconf_bugreport@"',
    language: 'c',
)

# Minimum dependency versions (single source of truth for meson.build, fedora/, and debian/)
min_versions = {
    'meson': '1.10.0',
    'openbox': '3.7',
    'glib': '2.88.0',
    'gtk': '3.24.0',
    'gdk_pixbuf': '2.44.0',
    'cairo': '1.18.0',
    'xml': '2.12.0',
    'x11': '1.8.0',
    'xrandr': '1.5.0',
}

# Dependencies (uses Openbox 3.7's obrender-3.7 and obt-3.7 libraries)
obrender_dep = dependency(
    'obrender-' + min_versions['openbox'],
    fallback: ['openbox', 'obrender_dep'],
)
obt_dep = dependency(
    'obt-' + min_versions['openbox'],
    fallback: ['openbox', 'obt_dep'],
)
glib_dep = dependency('glib-2.0', version: '>= ' + min_versions['glib'])
gio_dep = dependency('gio-2.0', version: '>= ' + min_versions['glib'])
add_project_arguments(
    '-DGLIB_VERSION_MIN_REQUIRED=GLIB_VERSION_2_88',
    '-DGLIB_VERSION_MAX_ALLOWED=GLIB_VERSION_2_88',
    language: 'c',
)
gtk_dep = dependency('gtk+-3.0', version: '>= ' + min_versions['gtk'])
add_project_arguments(
    '-DGDK_VERSION_MIN_REQUIRED=GDK_VERSION_3_24',
    '-DGDK_VERSION_MAX_ALLOWED=GDK_VERSION_3_24',
    language: 'c',
)
gdk_pixbuf_dep = dependency(
    'gdk-pixbuf-2.0',
    version: '>= ' + min_versions['gdk_pixbuf'],
)
add_project_arguments(
    '-DGDK_PIXBUF_VERSION_MIN_REQUIRED=GDK_PIXBUF_VERSION_2_44',
    '-DGDK_PIXBUF_VERSION_MAX_ALLOWED=GDK_PIXBUF_VERSION_2_44',
    language: 'c',
)
cairo_dep = dependency('cairo', version: '>= ' + min_versions['cairo'])
xml_dep = dependency('libxml-2.0', version: '>= ' + min_versions['xml'])
x11_dep = dependency('x11', version: '>= ' + min_versions['x11'])
xrandr_dep = dependency('xrandr', version: '>= ' + min_versions['xrandr'])

# Runtime archive tools required by src/archive.c
find_program('tar')
find_program('gzip')
find_program('gunzip')

nls_opt = get_option('nls')
intl_dep = dependency('intl', required: nls_opt)
msgfmt_prog = find_program('msgfmt', required: nls_opt)
use_nls = intl_dep.found() and msgfmt_prog.found()
if use_nls
    add_project_arguments('-DENABLE_NLS=1', language: 'c')
endif

# Packaging metadata shared between fedora/ and debian/ templates
deb_date = run_command('env', 'LC_ALL=C', 'date', '-R', check: true).stdout().strip()
rpm_date = run_command('env', 'LC_ALL=C', 'date', '+%a %b %d %Y', check: true).stdout().strip()

pkg_conf = configuration_data()
pkg_conf.set('OBCONF_VERSION', obconf_version)
pkg_conf.set(
    'PKG_MAINTAINER',
    'Mario Daniel Ruiz Saavedra <desiderantes93@gmail.com>',
)
pkg_conf.set('DEB_DATE', deb_date)
pkg_conf.set('RPM_DATE', rpm_date)
foreach key, ver : min_versions
    pkg_conf.set('MIN_' + key.to_upper() + '_VERSION', ver)
endforeach

subdir('data')
subdir('src')
if fs.exists('fedora/meson.build')
    subdir('fedora')
endif
if fs.exists('debian/meson.build')
    subdir('debian')
endif
if use_nls
    subdir('po')
endif

meson.add_dist_script('scripts/dist-packaging.sh')

gnome.post_install(
    gtk_update_icon_cache: true,
    update_desktop_database: true,
    update_mime_database: true,
)

summary(
    {
        'Prefix': prefix,
        'Binaries': bindir,
        'Themes': themedir,
        'Locale dir': localedir,
    },
    section: 'Directories',
)

summary(
    {
        'NLS (gettext)': use_nls,
    },
    section: 'Features',
    bool_yn: true,
)
