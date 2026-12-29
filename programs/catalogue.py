#!/usr/bin/env python3
# The list for the window Get Programs: every program with a window that Debian's catalogue knows and that really installs on this system's date and packages.
#	catalogue.py CATALOGUE APT STATUS OUT	CATALOGUE: get.sh's folder. APT: system/get.sh's folder apt (the signed lists of the PowerPC edition). STATUS: dpkg's
#						status file of the finished system. Leaves OUT/programs (one line each, fields parted by tabs), OUT/icons/*.png, OUT/left-out
# Each one is tried with apt, without installing it, with what Debian recommends for it (a chess program's player, a game's pictures): what needs a package that PowerPC lacks, or would take away a part of the system, is left out.
import hashlib, html, io, json, os, re, subprocess, sys, tarfile, lzma, concurrent.futures as cf
import yaml
from PIL import Image
cat, apt, status, out = map(os.path.abspath, sys.argv[1:5]); here = os.path.dirname(os.path.abspath(__file__)); Loader = getattr(yaml, "CSafeLoader", yaml.SafeLoader)
os.makedirs(out + "/icons", exist_ok=True); tmp = "/tmp/catalogue"; os.makedirs(tmp + "/cache/archives/partial", exist_ok=True)

have = {}	# what the PowerPC edition has: name -> size of the package
for f in os.listdir(apt + "/state/lists"):
    if f.endswith("_Packages"):
        for block in open(apt + "/state/lists/" + f, encoding="utf-8").read().split("\n\n"):
            m = re.search(r"^Package: (.*)$", block, re.M)
            if m: have[m.group(1)] = 1
flat = lambda t: re.sub(r"\s+", " ", t or "").strip()
def text(d):	# AppStream's little HTML as plain paragraphs, lists with a dot
    d = re.sub(r"<li>\s*", "\x01\u2022 ", re.sub(r"</?(p|ul|ol)>", "\x01", d or "")); d = html.unescape(re.sub(r"<[^>]*>", " ", d))
    return "\\n".join(x for x in (flat(x) for x in d.split("\x01")) if x)
GROUPS = [("games", {"Game"}), ("internet", {"Network"}), ("sound", {"AudioVideo", "Audio", "Video"}), ("pictures", {"Graphics", "Photography"}), ("office", {"Office"}), ("learning", {"Education", "Science"}), ("making", {"Development"}), ("tools", {"System", "Utility", "Settings"})]
apps = {}; doc = yaml.load_all(lzma.open(cat + "/Components-amd64.yml.xz", "rt", encoding="utf-8"), Loader); head = next(doc); media = head["MediaBaseUrl"]
for c in doc:
    if c.get("Type") != "desktop-application" or not c.get("Package") or c["Package"] not in have: continue
    cats = set(c.get("Categories") or []); name = flat((c.get("Name") or {}).get("C")); ids = (c.get("Launchable") or {}).get("desktop-id") or []
    if not name or not ids or cats & {"Screensaver", "X-XFCE-SettingsDialog"}: continue
    group = next((g for g, s in GROUPS if cats & s), "tools"); icon = next((i["name"] for i in (c.get("Icon") or {}).get("cached") or [] if i.get("width") == 64), "")
    shot = ""
    for s in c.get("Screenshots") or []:
        pics = [t for t in s.get("thumbnails") or [] if 500 <= t.get("width", 0) <= 800]
        if pics: shot = media + "/" + pics[0]["url"]; break
    lic = c.get("ProjectLicense") or ""; url = c.get("Url") or {}
    e = dict(id=c["ID"], package=c["Package"], name=name, about=flat((c.get("Summary") or {}).get("C")), group=group, start=ids[0], icon=icon, shot=shot, home=url.get("homepage", ""), text=text((c.get("Description") or {}).get("C")), licence=lic, words=" ".join((c.get("Keywords") or {}).get("C") or []))
    old = apps.get((e["package"], e["name"]))
    if not old or len(e["text"]) > len(old["text"]): apps[(e["package"], e["name"])] = e
pk = sorted({e["package"] for e in apps.values()}); print(len(apps), "programs of", len(pk), "packages that PowerPC has", flush=True)

conf = tmp + "/conf"; open(conf, "w").write('APT::Architecture "powerpc"; APT::Architectures { "powerpc"; }; APT::Sandbox::User ""; APT::Install-Recommends "true"; Dir::State "%s/state"; Dir::State::status "%s"; Dir::Cache "%s/cache"; Dir::Etc "%s/etc"; Debug::NoLocking "true";\n' % (apt, status, tmp, apt))
env = dict(os.environ, APT_CONFIG=conf, LC_ALL="C.UTF-8")
installed = set(re.findall(r"^Package: (.*)\nStatus: install ok installed", open(status, encoding="utf-8").read(), re.M)); subprocess.run(["apt-cache", "gencaches"], env=env, check=True, stdout=subprocess.DEVNULL)
def attempt(p):
    if p in installed: return p, 0, 0, ""
    r = subprocess.run(["apt-get", "install", "--print-uris", "-y", p], env=env, capture_output=True, text=True)
    if r.returncode: return p, None, 0, next((l.strip() for l in r.stdout.split("\n") if "Depends:" in l), r.stderr.strip().split("\n")[-1])[:160]
    if "will be REMOVED" in r.stdout: return p, None, 0, "would remove " + flat(r.stdout.split("will be REMOVED:")[1].split("The following")[0])[:120]
    got = sum(int(x) for x in re.findall(r"^'[^']*' \S+ (\d+) ", r.stdout, re.M)); m = re.search(r"([\d.,]+) (B|kB|MB|GB) (?:disk space will be used|of additional disk space)|Space needed: ([\d.,]+) (B|kB|MB|GB)", r.stdout)
    use = float((m.group(1) or m.group(3)).replace(",", "")) * dict(B=1e-6, kB=1e-3, MB=1, GB=1e3)[m.group(2) or m.group(4)] if m else 0
    return p, got, use, ""
# (some minutes of work: kept beside the result, for exactly these lists and this system)
key = hashlib.sha256(open(status, "rb").read() + repr(sorted((f, os.path.getsize(apt + "/state/lists/" + f)) for f in os.listdir(apt + "/state/lists"))).encode() + repr(pk).encode() + open(conf, "rb").read()).hexdigest()
try: result = json.load(open(out + "/tried")); assert result.pop("key") == key
except (OSError, ValueError, KeyError, AssertionError):
    with cf.ThreadPoolExecutor(int(os.environ.get("JOBS", os.cpu_count() or 4))) as ex: result = {r[0]: r for r in ex.map(attempt, pk)}
    json.dump(dict(result, key=key), open(out + "/tried", "w"))
def picture(b):	# (JPEG XL since 2026, whatever the name says: with djxl, of Debian's libjxl-tools)
    if b[:2] == b"\xff\x0a" or b[4:8] == b"JXL ": b = subprocess.run(["djxl", "-", "-", "--output_format", "png", "--quiet"], input=b, capture_output=True, check=True).stdout
    return Image.open(io.BytesIO(b))
out_of = [(p, r[3]) for p, r in result.items() if r[1] is None]; open(out + "/left-out", "w").write("".join("%s\t%s\n" % x for x in sorted(out_of)))

icons = tarfile.open(cat + "/icons-64x64.tar.gz"); member = {os.path.basename(m.name): icons.extractfile(m).read() for m in icons if m.isfile()}; n = 0; rows = []
for e in sorted(apps.values(), key=lambda e: e["name"].lower()):
    p, got, use, why = result[e["package"]]
    if got is None: continue
    pic = ""
    if e["icon"] in member:
        pic = re.sub(r"[^A-Za-z0-9.+-]", "-", e["package"] + "-" + os.path.splitext(e["icon"])[0].replace(e["package"] + "_", ""))[:80] + ".png"
        try: i = picture(member[e["icon"]]).convert("RGBA"); i.thumbnail((48, 48), Image.LANCZOS); i.quantize(256, method=Image.Quantize.FASTOCTREE).save(out + "/icons/" + pic, optimize=True); n += 1
        except (OSError, subprocess.CalledProcessError): print("no picture:", e["name"], member[e["icon"]][:8]); pic = ""
    rows.append("\t".join(str(x).replace("\t", " ").replace("\n", " ") for x in (e["package"], e["name"], e["about"], e["group"], round(got / 1048576, 1), round(use), e["start"], pic, e["shot"].replace(media + "/", ""), e["home"], e["licence"], e["words"], e["text"])))
open(out + "/programs", "w", encoding="utf-8").write("# media " + media + "\n" + "\n".join(rows) + "\n")
print(len(rows), "programs that install,", n, "icons;", len(out_of), "packages left out")
