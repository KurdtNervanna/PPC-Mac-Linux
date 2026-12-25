# Writes each style's panel settings (xfce4-panel's own format): panels.py OUT. ppc-dock is the docklike plugin, run inside the panel (no process of its own). @MARK@ and @DARK@ are filled in by ppc-style.
import os, sys
o = sys.argv[1]
def prop(n, v, ind):
    p = "  " * ind
    if isinstance(v, bool): return '%s<property name="%s" type="bool" value="%s"/>\n' % (p, n, str(v).lower())
    if isinstance(v, int): return '%s<property name="%s" type="uint" value="%d"/>\n' % (p, n, v)
    if isinstance(v, I): return '%s<property name="%s" type="int" value="%d"/>\n' % (p, n, v.v)
    if isinstance(v, float): return '%s<property name="%s" type="double" value="%f"/>\n' % (p, n, v)
    if isinstance(v, str): return '%s<property name="%s" type="%s" value="%s"/>\n' % (p, n, "bool" if v == "@DARK@" else "string", v.replace("&", "&amp;").replace("\n", "&#10;"))
    if isinstance(v, list): return '%s<property name="%s" type="array">\n' % (p, n) + "".join('%s  <value type="%s" value="%s"/>\n' % (p, "string" if isinstance(x, str) else "int", x) for x in v) + p + "</property>\n"
class I:
    def __init__(s, v): s.v = v
def write(name, panels, files={}):
    x = '<?xml version="1.0" encoding="UTF-8"?>\n<channel name="xfce4-panel" version="1.0">\n' + prop("configver", I(2), 1); plug = ""; n = 0
    x += '  <property name="panels" type="array">\n' + "".join('    <value type="int" value="%d"/>\n' % (i + 1) for i in range(len(panels))) + prop("dark-mode", "@DARK@", 2)
    for i, (look, items) in enumerate(panels):
        ids = []
        for kind, props in items:
            n += 1; ids.append(n); plug += '    <property name="plugin-%d" type="string" value="%s">\n' % (n, kind) + "".join(prop(k, v, 3) for k, v in props.items() if k != "rc" and k != "launch") + "    </property>\n"
            os.makedirs("%s/%s.panel" % (o, name), exist_ok=True)
            if "rc" in props: open("%s/%s.panel/%s-%d.rc" % (o, name, kind, n), "w", newline="\n").write(props["rc"])
            if "launch" in props: os.makedirs("%s/%s.panel/launcher-%d" % (o, name, n), exist_ok=True); open("%s/%s.panel/launcher-%d/%s" % (o, name, n, props["items"][0]), "w", newline="\n").write(props["launch"])
        x += '    <property name="panel-%d" type="empty">\n' % (i + 1) + "".join(prop(k, v, 3) for k, v in look.items()) + prop("plugin-ids", ids, 3) + "    </property>\n"
    open("%s/%s.xml" % (o, name), "w", newline="\n").write(x + "  </property>\n  <property name=\"plugins\" type=\"empty\">\n" + plug + "  </property>\n</channel>\n")

def dock(pins, **k):
    k = dict(dict(showPreviews="false", indicatorOrientation=1, indicatorStyle=4, inactiveIndicatorStyle=4, indicatorColorFromTheme="false", indicatorColor="rgb(0,120,212)", inactiveColor="rgb(138,138,142)", forceIconSize="true", keyComboActive="false"), **k)
    return "[user]\npinned=" + "".join("/usr/share/applications/%s.desktop;" % p for p in pins) + "\n" + "".join("%s=%s\n" % x for x in k.items())
APPS = ["pcmanfm", "netsurf-gtk", "claws-mail", "abiword", "org.gnumeric.gnumeric", "org.xfce.mousepad", "org.xfce.ristretto", "mpv", "galculator", "xfce4-terminal", "xfce4-settings-manager"]
gap = lambda expand=False, style=0: ("separator", {"expand": expand, "style": style})
fixed = {"length": 100.0, "position-locked": True, "enable-struts": True}
launch = lambda name, cmd, icon: "[Desktop Entry]\nType=Application\nName=%s\nExec=%s\nIcon=%s\nTerminal=false\n" % (name, cmd, icon)

write("linux", [(dict(fixed, position="p=10;x=0;y=0", size=34, **{"icon-size": 20}), [
    ("whiskermenu", {"button-icon": "@MARK@", "button-title": "Menu", "show-button-title": True, "show-button-icon": True, "menu-width": I(460), "menu-height": I(500), "launcher-icon-size": I(3), "launcher-show-description": True, "position-search-alternate": True, "position-commands-alternate": False, "position-profile-alternate": True,
        "favorites": [p + ".desktop" for p in APPS]}),
    gap(style=1), ("tasklist", {"flat-buttons": True, "show-handle": False, "show-labels": True, "grouping": 0}), gap(True), ("systray", {"icon-size": I(18), "square-icons": True}), ("pulseaudio", {"enable-keyboard-shortcuts": True}),
    ("clock", {"mode": 2, "digital-layout": 3, "digital-time-format": "%a %b %-d   %-I:%M %p", "digital-time-font": "Open Sans 10"}), ("showdesktop", {})])])

write("mac", [(dict(fixed, position="p=6;x=0;y=0", size=26, **{"icon-size": 24}), [
    ("applicationsmenu", {"custom-menu": True, "custom-menu-file": "@DATA@/mac.menu", "button-icon": "@MARK@", "show-button-title": False, "small": True, "show-tooltips": False, "show-menu-icons": False}),
    ("appmenu", {"bold-application-name": True, "compact-mode": False, "expand": True}), gap(True), ("systray", {"icon-size": I(16), "square-icons": True}), ("pulseaudio", {"enable-keyboard-shortcuts": True}),
    ("clock", {"mode": 2, "digital-layout": 3, "digital-time-format": "%a %b %-d  %-I:%M %p", "digital-time-font": "Inter 10"})]),
  ({"length": 1.0, "length-adjust": True, "position": "p=0;x=@MIDDLE@;y=@BOTTOM@", "position-locked": True, "enable-struts": False, "size": 62, "icon-size": 48}, [
    ("launcher", {"items": ["grid.desktop"], "show-label": False, "disable-tooltips": True, "launch": launch("Programs", "ppc-start --grid", "view-app-grid")}),
    ("ppc-dock", {"rc": dock(APPS, iconSize=46)})])])

write("windows", [(dict(fixed, position="p=10;x=0;y=0", size=46, **{"icon-size": 26}), [
    gap(True), ("launcher", {"items": ["start.desktop"], "show-label": False, "disable-tooltips": True, "launch": launch("Start", "ppc-start", "@MARK@")}),
    ("ppc-dock", {"rc": dock(APPS[:7] + ["xfce4-terminal"], iconSize=28, indicatorStyle=0, inactiveIndicatorStyle=4)}), gap(True), ("systray", {"icon-size": I(16), "square-icons": True}), ("pulseaudio", {"enable-keyboard-shortcuts": True}),
    ("clock", {"mode": 2, "digital-layout": 1, "digital-time-format": "%-I:%M %p", "digital-time-font": "Open Sans 9", "digital-date-format": "%-m/%-d/%Y", "digital-date-font": "Open Sans 9"})])])
