#!/bin/sh
# icons.sh ICONDIR: the Mac and the Windows style's icon themes, on top of the free ones they use. Every program that comes with the desktop gets a picture of
# the style's own set, in the folder ppc/, so that a Dock or a taskbar looks like one family. No logos of Apple's or Microsoft's.
set -e; I=$(readlink -f $1); cd $(dirname $(readlink -f $0))/icons; P=$PWD; cd $I
# only the general pictures of the free sets (names like accessories-*, web-browser): every program brings its own icon, and no maker's logos come along
trim() {	# FOLDER with one theme's program pictures
    cd $1; mkdir ../keep; for f in accessories-* applications-* applets-* application-x-executable.* calc.* help-* internet-* mail-client.* multimedia-* office-* org.xfce.* preferences-* software-* system-* terminal.* text-editor.* utilities-* view-app-grid.* web-browser.* image-viewer.* video-player.* package-x-generic.* user-info.* libreoffice-writer.* libreoffice-calc.* libreoffice-draw.* libreoffice-impress.* libreoffice-main.* libreoffice-startcenter.* galculator.* claws-mail.* xterm.* computer.* session-properties.* gparted.* file-roller.* evince.* blueman.* printer.* hwinfo.*; do case $f in *apple[!t]*|*icloud*|*windows*|*microsoft*|*outlook*) continue ;; esac; [ -e "$f" ] && cp -L "$f" ../keep/; done
    cd ..; rm -rf ${1##*/}; mv keep ${1##*/}; cd $I
}
[ -d WhiteSur/apps/scalable ] && trim $I/WhiteSur/apps/scalable; for t in .Fluent-base .Fluent-dark-base .Fluent-light-base; do [ -d $t/scalable/apps ] && trim $I/$t/scalable/apps; done
find . \( -iname "*apple[!t]*" -o -iname "*icloud*" -o -iname "*windows*" -o -iname "*microsoft*" -o -iname "*distributor*" -o -iname "start-here*" -o -iname "*finder*" -o -iname "*macos*" \) ! -type d -delete
find . -xtype l -delete	# (links whose picture is gone)
add() {	# THEME... : reads lines "ICONNAME FILE"; FILE is in the icon folder, or one of our own drawings
    while read name file; do case $themes in *Fluent*) rm -f .Fluent-base/scalable/apps/$name.svg ;; esac; for t in $themes; do mkdir -p $t/ppc; if [ -e $P/$file ]; then cp $P/$file $t/ppc/$name.svg; elif [ -e $file ]; then ln -sf ../../$file $t/ppc/$name.${file##*.}; else echo "icons.sh: no $file"; fi; done; done
    for t in $themes; do grep -q '^\[ppc\]' $t/index.theme || { sed -i 's|^Directories=|Directories=ppc,|' $t/index.theme; printf '\n[ppc]\nSize=64\nMinSize=16\nMaxSize=256\nContext=Applications\nType=Scalable\n' >> $t/index.theme; }; rm -f $t/icon-theme.cache; done
}
S=G4-Set/apps/128; themes="PPC-Mac PPC-Mac-dark"; add <<X
netsurf $S/g4-browser.png
netsurf.png $S/g4-browser.png
claws-mail $S/g4-mail.png
abiword $S/g4-text.png
gnumeric mac-tables.svg
org.gnumeric.gnumeric mac-tables.svg
org.xfce.mousepad $S/g4-notes.png
org.xfce.ristretto $S/g4-photos.png
mpv $S/g4-videos.png
galculator $S/g4-calculator.png
org.xfce.terminal $S/g4-terminal.png
org.xfce.settings.manager $S/g4-settings.png
synaptic $S/g4-store.png
org.xfce.taskmanager $S/g4-activity.png
org.xfce.screenshooter $S/g4-camera.png
org.xfce.settings.appearance mac-appearance.svg
X
S=.Fluent-base/scalable/apps; themes="PPC-Fluent PPC-Fluent-dark"; add <<X
netsurf windows-web.svg
netsurf.png windows-web.svg
web-browser windows-web.svg
synaptic windows-store.svg
abiword $S/libreoffice-writer.svg
gnumeric $S/libreoffice-calc.svg
org.gnumeric.gnumeric $S/libreoffice-calc.svg
org.xfce.terminal $S/utilities-terminal.svg
org.xfce.settings.manager $S/preferences-system.svg
mpv $S/multimedia-video-player.svg
org.xfce.screenshooter $S/applets-screenshooter.svg
org.xfce.settings.appearance windows-appearance.svg
X
cd $I; for t in */; do [ -e $t/index.theme ] && gtk-update-icon-cache -q -f $t; done	# (an index, so that programs start fast; the same on every processor)
