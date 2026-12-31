#!/bin/sh
# build.sh SOURCES OUT: puts the three styles together as they lie on the finished system, under OUT. SOURCES holds the free themes they use:
#   themes/Fluent-round-Light, -Dark and icons/.Fluent-*, Fluent-light, -dark    made by the install.sh of vinceliuice/Fluent-gtk-theme (--tweaks solid round square) and Fluent-icon-theme, GPL-3.0
#   G4/gtk-3.0, icons-mac/{G4,G4-Dark,G4-Set,G4-Own,G4-Accent-blue,WhiteSur,WhiteSur-dark}    G4 Linux's theme and icons (with vinceliuice/WhiteSur-icon-theme), GPL
#   wp/*.jpg    the wallpapers, from wallpapers.py
#   saver/xmatrix, saver/copyright    from saver/build.sh, and out of Debian's xscreensaver-data-extra (usr/share/doc)
# The Linux style uses Debian's greybird-gtk-theme and elementary-xfce-icon-theme. CC, GTKFLAGS, GTKLIBS, LIBDIR: for a PowerPC build.
set -e; S=$(readlink -f $1); mkdir -p $2; O=$(readlink -f $2); cd $(dirname $(readlink -f $0)); D=$O/usr/share/ppc-styles; T=$O/usr/share/themes; I=$O/usr/share/icons; L=$O/usr/lib/${LIBDIR:-x86_64-linux-gnu}/gtk-3.0/modules
rm -rf $O/usr $O/etc; mkdir -p $D/marks $D/wallpapers $T $I $L $O/usr/bin $O/usr/share/xfce4/panel/plugins $O/usr/share/applications
cp *.css pinned programs mac.menu ppc-generation ../installer/tips $D/; cp -r mac.menu.d $D/; cp marks/*.svg $D/marks/; cp $S/wp/*.jpg $D/wallpapers/; python3 -I panels.py $D; install -m 755 ppc-style ppc-generation ppc-evening $O/usr/bin/; cp ppc-dock.desktop $O/usr/share/xfce4/panel/plugins/; cp ppc-about.desktop ppc-appearance.desktop ppc-energy.desktop ppc-starting.desktop ppc-bluetooth.desktop $O/usr/share/applications/
mkdir -p $O/etc/xdg/autostart $O/usr/local/share/applications; cp ppc-evening.desktop ppc-starting-ask.desktop ppc-saver.desktop $O/etc/xdg/autostart/; for f in xfce-ui-settings xfce4-appearance-settings; do printf '[Desktop Entry]\nType=Application\nName=XFCE themes\nExec=xfce4-appearance-settings\nNoDisplay=true\n' > $O/usr/local/share/applications/$f.desktop; done	# (XFCE's own page would be a second "Appearance", and undone by the next change of style)
python3 -I xfwm4.py $T > /dev/null; for m in "" -dark; do cp -r $S/G4/gtk-3.0 $T/PPC-Mac$m/; done; cp $T/PPC-Mac-dark/gtk-3.0/gtk-dark.css $T/PPC-Mac-dark/gtk-3.0/gtk.css
for m in ":Light" "-dark:Dark"; do t=$T/PPC-Fluent${m%:*}; mkdir -p $t; cp -r $S/themes/Fluent-round-${m#*:}/gtk-3.0 $S/themes/Fluent-round-${m#*:}/xfwm4 $t/; python3 -I xfwm4.py round $t/xfwm4; done
for i in G4-Accent-blue G4-Set G4-Own WhiteSur WhiteSur-dark; do cp -r $S/icons-mac/$i $I/; done; for i in .Fluent-base .Fluent-dark-base .Fluent-light-base; do cp -r $S/icons/$i $I/; done
for m in ":G4" "-dark:G4-Dark"; do mkdir -p $I/PPC-Mac${m%:*}; sed "s/^Name=.*/Name=PPC-Mac${m%:*}/; s/^Comment=.*/Comment=The Mac style's icons/; s/G4-Mac,//" $S/icons-mac/${m#*:}/index.theme > $I/PPC-Mac${m%:*}/index.theme; done
for m in ":light" "-dark:dark"; do cp -r $S/icons/Fluent-${m#*:} $I/PPC-Fluent${m%:*}; sed -i "s/^Name=.*/Name=PPC-Fluent${m%:*}/" $I/PPC-Fluent${m%:*}/index.theme; done
find $I -name icon-theme.cache -delete; sh icons.sh $I
C="${CC:-cc} -O2 -Wall -Wno-unused-parameter ${GTKFLAGS:-$(pkg-config --cflags gtk+-3.0 gio-unix-2.0)}"; B=${GTKLIBS:-$(pkg-config --libs gtk+-3.0 gio-unix-2.0 gmodule-2.0)}
$C -o $O/usr/bin/ppc-start ppc-start.c $B; $C -o $O/usr/bin/ppc-appearance ppc-appearance.c $B; $C -o $O/usr/bin/ppc-energy ppc-energy.c $B; $C -o $O/usr/bin/ppc-starting ppc-starting.c $B; $C -o $O/usr/bin/ppc-bluetooth ppc-bluetooth.c $B; $C -o $O/usr/bin/ppc-set ppc-set.c $B; N=$(mktemp -d); python3 -I ../installer/world.py $N/world.h; $C -I$N -o $O/usr/bin/ppc-installer ../installer/ppc-installer.c $B -lm; rm -r $N
$C -o $O/usr/bin/ppc-saver ppc-saver.c $B -lXss -lX11; mkdir -p $O/usr/libexec/ppc $O/usr/share/doc/ppc-styles; install -m 755 $S/saver/xmatrix $O/usr/libexec/ppc/ppc-matrix; install -m 644 $S/saver/copyright $O/usr/share/doc/ppc-styles/copyright.xscreensaver
$C -Wno-misleading-indentation -o $O/usr/bin/ppc-shrink ../installer/ppc-shrink.c
$C -o $O/usr/bin/ppc-update-window ../updates/ppc-update-window.c $B -lm
$C -shared -fPIC -o $L/libppc-panel-module.so ppc-panel-module.c $B
echo "built: $(find $O -type f | wc -l) files, $(du -sh $O | cut -f1)"
