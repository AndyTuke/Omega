"""Which devices would sound, look or install differently from the last release: those, and only those, need a new one.

    python scripts/changed-devices.py            since the newest GitHub release
    python scripts/changed-devices.py <commit>   since that commit
    add --why for the files behind each

A device is its own folder, its manual, its name, and the omega-core and ThirdParty files it reaches through #include; the
Rack is every instrument's files as well. Tests and design notes change nothing that is installed. A
CMakeLists.txt is only mentioned: nearly every change to one adds a file or a test, and a file that matters is seen by itself.
"""
import functools, json, pathlib, re, subprocess, sys

root = pathlib.Path(__file__).resolve().parent.parent
words = [w for w in sys.argv[1:] if w != "--why"]


def run(*command):
    return subprocess.run(command, cwd=root, capture_output=True, text=True, encoding="utf-8", check=True).stdout


def text(path, commit=None):
    return run("git", "show", f"{commit}:{path}") if commit else (root / path).read_text("utf-8")


since = words[0] if words else run("gh", "release", "view", "--json", "tagName", "-q", ".tagName").strip()
if subprocess.run(["git", "rev-parse", "-q", "--verify", since + "^{commit}"], cwd=root, capture_output=True).returncode:
    run("git", "fetch", "-q", "--tags")
changed = {f for f in run("git", "-c", "core.quotepath=off", "diff", "--name-only", since).splitlines() if "/Tests/" not in f}
changed |= set(run("git", "-c", "core.quotepath=off", "ls-files", "--others", "--exclude-standard").splitlines())

devices = list(json.loads(text("versions.json")))
# What every binary is made with.
everyone = [f for f in changed if re.match(r"(cmake/|juce-version\.txt|omega-core/UI/Art/|ThirdParty/clap|LICENSE|SOURCE\.txt|THIRD_PARTY)", f)]
places = [root / "omega-core", *(p for p in (root / "ThirdParty").iterdir() if p.is_dir() and "clap" not in p.name)]


@functools.cache
def included(file):
    """The files this one includes by name, and the source files that belong to those headers."""
    found = set()
    for name in re.findall(r'^\s*#\s*include\s*["<]([^">]+)[">]', file.read_text("utf-8", errors="replace"), re.M):
        for place in (file.parent, *(p / q for p in places for q in (".", "include"))):
            if (place / name).is_file():
                header = (place / name).resolve()
                found |= {header, *(s for s in (header.with_suffix(".cpp"), header.with_suffix(".cc")) if s.is_file())}
                break
        else:
            own = file.relative_to(root).parts[0]
            if (root / own / "Source" / name).is_file():
                found.add((root / own / "Source" / name).resolve())
    return frozenset(found)


def reached(device):
    todo = [f for f in (root / f"omega-{device}" / "Source").rglob("*") if f.suffix in (".h", ".cpp") and "Tests" not in f.parts]
    seen = set(todo)
    while todo:
        new = included(todo.pop()) - seen
        seen |= new
        todo += new
    return {f.relative_to(root).as_posix() for f in seen}


before, now = (json.loads(text("product-names.json", c)) for c in (since, None))
why = {}
for d in devices:
    own = re.compile(rf"omega-{d}/Source/|docs/{d}/[^/]*User Manual\.docx")
    why[d] = [f for f in changed if own.match(f)] + sorted(changed & reached(d)) + everyone
    if before.get(d) != now.get(d):
        why[d].append("product-names.json")
if "rack" in why: # it holds all the others
    why["rack"] += [f for d in devices if d != "rack" for f in why[d] if not f.startswith("docs/")]

if "--why" in sys.argv:
    for d in devices:
        print(f"{d}: {', '.join(sorted(set(why[d]))) or 'the same'}")
else:
    print(" ".join(d for d in devices if why[d]))
if lists := sorted(f for f in changed if f.endswith("CMakeLists.txt")):
    print("Not counted, look whether they change how a plugin is made: " + ", ".join(lists), file=sys.stderr)
