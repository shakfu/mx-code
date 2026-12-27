#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Move the projects that use mx-code to its latest pushed commit, or report where they are.

    update_hosts.py check  [HOST ...]
    update_hosts.py update [HOST ...] [--test] [--commit]

A host is a repository with source/thirdparty/mx-code, as a submodule or as
copied files. Without HOST, every such repository beside this one is taken,
mx-code-adapters first.

- Nothing is staged, committed or pushed, unless --commit is given and you
  answer yes, for each host, first to the commit and then to the push.
- --commit takes only source/thirdparty/mx-code; other changes stay as they are.
  With --test, a host whose tests fail is not offered.
- A submodule with uncommitted changes, or with commits the target lacks, is skipped.
- Copied files are replaced only if they equal some earlier mx-code commit.

check exits 1 when a host is behind or needs attention; update, when one was
skipped or failed.
"""
import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SUB = "source/thirdparty/mx-code"
FIRST = "mx-code-adapters"


class Skip(Exception):
    """The host is left as it is; the message says why."""


def git(repo, *args, stdin=None):
    p = subprocess.run(["git", "-C", str(repo), *args], input=stdin, capture_output=True)
    if p.returncode:
        raise Skip(f"git {args[0]}: {p.stderr.decode(errors='replace').strip()}")
    return p.stdout


def text(repo, *args, stdin=None):
    return git(repo, *args, stdin=stdin).decode().strip()


def is_ancestor(repo, a, b):
    return subprocess.run(["git", "-C", str(repo), "merge-base", "--is-ancestor", a, b],
                          capture_output=True).returncode == 0


def find_hosts(folder):
    hosts = [p for p in folder.iterdir() if (p / SUB).is_dir() and (p / ".git").exists()]
    return sorted(hosts, key=lambda p: (p.name != FIRST, p.name))


def kind(host):
    # Inside a folder without its own .git, git would act on the host.
    if (host / SUB / ".git").exists():
        return "submodule"
    modules = host / ".gitmodules"
    if modules.is_file() and SUB in modules.read_text():
        raise Skip(f"submodule not checked out: git submodule update --init {SUB}")
    return "copy"


def tree(root, commit):
    """{path: (mode, blob)} of a commit, without its submodules."""
    out = {}
    for entry in git(root, "ls-tree", "-r", "-z", commit).decode().split("\0"):
        if entry:
            meta, path = entry.split("\t", 1)
            mode, what, blob = meta.split()
            if what == "blob":
                out[path] = (mode, blob)
    return out


def blobs(files):
    return {path: blob for path, (_, blob) in files.items()}


def copied(folder):
    """{path: blob} of the copied files as they are on disk, ignored files left out."""
    names = git(folder, "ls-files", "-z", "-c", "-o", "--exclude-standard").decode().split("\0")
    names = sorted({n for n in names if n and (folder / n).is_file()})
    # Absolute: git resolves these from the top of the repository, not from `folder`.
    paths = "".join(f"{folder.resolve() / n}\n" for n in names)
    hashes = text(folder, "hash-object", "--stdin-paths", stdin=paths.encode()).split()
    return dict(zip(names, hashes))


def copied_commit(root, folder, target):
    have = copied(folder)
    for commit in text(root, "rev-list", target).split():
        if blobs(tree(root, commit)) == have:
            return commit
    raise Skip("copied files equal no commit up to the target: local edits, or newer")


def current(root, host, target):
    """(kind, commit) of a host. Raises Skip if it cannot be moved to the target."""
    what, folder = kind(host), host / SUB
    if what == "copy":
        return what, copied_commit(root, folder, target)
    commit = text(folder, "rev-parse", "HEAD")
    if git(folder, "status", "--porcelain"):
        raise Skip(f"submodule at {commit[:7]} has uncommitted changes")
    if not is_ancestor(root, commit, target):
        raise Skip(f"submodule at {commit[:7]} has commits the target lacks")
    return what, commit


def move_submodule(folder, target):
    git(folder, "fetch", "--quiet", "origin")
    git(folder, "merge", "--quiet", "--ff-only", target)
    if text(folder, "rev-parse", "HEAD") != target:
        raise Skip("submodule did not reach the target")


def move_copy(root, folder, old, target):
    before, after = tree(root, old), tree(root, target)
    for path in before.keys() - after.keys():
        (folder / path).unlink()
    for path, (mode, blob) in after.items():
        if before.get(path) != (mode, blob):
            dst = folder / path
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_bytes(git(root, "cat-file", "blob", blob))
            dst.chmod(0o755 if mode == "100755" else 0o644)
    if copied(folder) != blobs(after):
        raise Skip("copied files differ from the target: does the host's .gitignore exclude some?")


def mentions(host, commit):
    """Lines of the host's own files that name a commit, as file:line."""
    p = subprocess.run(["git", "-C", str(host), "grep", "-nI", commit[:7], "--", ".", f":!{SUB}"],
                       capture_output=True, text=True)
    return [":".join(line.split(":", 2)[:2]) for line in p.stdout.splitlines()]


def make_test(host, logs, out):
    log = logs / f"{host.name}.log"
    env = {**os.environ, "PWD": str(host)}  # cwd= leaves PWD as it was, and a Makefile may use $(PWD)
    with log.open("wb") as f:
        ok = subprocess.run(["make", "test"], cwd=host, env=env, stdout=f,
                            stderr=subprocess.STDOUT).returncode == 0
    out(f"{'':18} make test {'passed' if ok else 'FAILED'}: {log}")
    return ok


def ask(question):
    try:
        return input(f"{'':18} {question} [y/N] ").strip().lower() in ("y", "yes")
    except EOFError:
        print()
        return False


def upstream(host, branch):
    """(remote, ref on it, tracking ref) of a branch, or None."""
    p = subprocess.run(["git", "-C", str(host), "for-each-ref", f"refs/heads/{branch}",
                        "--format=%(upstream:remotename)%00%(upstream:remoteref)%00%(upstream:short)"],
                       capture_output=True, text=True)
    parts = p.stdout.strip().split("\0")
    if len(parts) != 3 or not all(parts):
        return None
    return parts


def commit_and_push(host, target, tested, ask, out):
    """Offers to commit SUB, then to push the branch. Raises Skip when git refuses."""
    pad = f"{'':18}"
    branch = text(host, "branch", "--show-current")
    if git(host, "status", "--porcelain", "--", SUB):
        if not branch:
            raise Skip("detached HEAD")
        if not text(host, "ls-tree", "HEAD", "--", SUB):
            raise Skip(f"{SUB} was never committed: commit it, and .gitmodules, yourself first")
        message = f"update mx-code to {target[:7]}"
        if not ask(f"commit \"{message}\" on {branch}{'' if tested else ' (not tested)'}?"):
            return
        git(host, "add", "--", SUB)  # a copy may have new files
        git(host, "commit", "--quiet", "-m", message, "--", SUB)
        out(f"{pad} committed {text(host, 'rev-parse', '--short', 'HEAD')}")
    if not branch:
        return
    up = upstream(host, branch)
    if up is None:
        out(f"{pad} not pushed: {branch} has no upstream")
        return
    remote, ref, tracking = up
    # Only when an update waits: the host's other unpushed work is not our business.
    if not text(host, "rev-list", f"{tracking}..HEAD", "--", SUB):
        return
    for line in text(host, "log", "--format=%h %s", f"{tracking}..HEAD").splitlines():
        out(f"{pad}   {line}")
    if ask(f"push the above to {tracking}?"):
        git(host, "push", "--quiet", remote, f"HEAD:{ref}")
        out(f"{pad} pushed")


def run(mode, hosts, ref, root=ROOT, test=False, commit=False, ask=ask, out=print):
    """Returns the exit status."""
    try:
        target = text(root, "rev-parse", "--verify", f"{ref}^{{commit}}")
    except Skip as e:
        out(str(e))
        return 2
    out(f"target {text(root, 'log', '-1', '--format=%h %s', target)}")
    if text(root, "rev-parse", "HEAD") != target or git(root, "status", "--porcelain"):
        out(f"note: this mx-code has work that is not in {ref}; it is not included")
    if commit and not text(root, "branch", "-r", "--contains", target):
        out("the target is not pushed: a host committed at it could not be cloned")
        return 2
    status, logs = 0, Path(tempfile.mkdtemp(prefix="mx-code-hosts-")) if test else None
    for host in hosts:
        label = f"{host.name:18}"
        try:
            what, old = current(root, host, target)
            behind = int(text(root, "rev-list", "--count", f"{old}..{target}"))
            if behind and mode == "check":
                out(f"{label} {what} {old[:7]}, {behind} behind")
                status = 1
                continue
            if behind:
                if what == "copy":
                    move_copy(root, host / SUB, old, target)
                else:
                    move_submodule(host / SUB, target)
                out(f"{label} {what} {old[:7]} -> {target[:7]}")
                if what == "copy":
                    for place in mentions(host, old):
                        out(f"{'':18} names {old[:7]}: {place}")
            else:
                pending = git(host, "status", "--porcelain", "--", SUB)
                out(f"{label} {what} {old[:7]}, up to date{', not committed' if pending else ''}")
            if test and not make_test(host, logs, out):
                status = 1
                continue
            if commit:
                try:
                    commit_and_push(host, target, test, ask, out)
                except Skip as e:
                    out(f"{'':18} stopped: {e}")
                    status = 1
        except Skip as e:
            out(f"{label} skipped: {e}")
            status = 1
    return status


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("mode", choices=["check", "update"])
    ap.add_argument("hosts", nargs="*", metavar="HOST",
                    help="path, or name of a folder beside mx-code (default: all that use it)")
    ap.add_argument("--ref", default="origin/main", help="mx-code commit to move to (default: %(default)s)")
    ap.add_argument("--test", action="store_true", help="update: then run `make test` in each host")
    ap.add_argument("--commit", action="store_true",
                    help="update: then ask, in each host, whether to commit mx-code and whether to push")
    a = ap.parse_args(argv)
    if a.test and a.mode != "update":
        ap.error("--test needs update")
    if a.commit and a.mode != "update":
        ap.error("--commit needs update")
    if a.commit and not sys.stdin.isatty():
        ap.error("--commit asks questions: run it in a terminal")
    hosts = []
    for name in a.hosts:
        path = next((p for p in (ROOT.parent / name, Path(name)) if (p / SUB).is_dir()), None)
        if path is None:
            ap.error(f"{name}: no {SUB} there")
        hosts.append(path.resolve())
    hosts = hosts or find_hosts(ROOT.parent)
    if not hosts:
        ap.error(f"no repository in {ROOT.parent} has {SUB}")
    try:
        git(ROOT, "fetch", "--quiet", "origin")
    except Skip as e:
        print(e)
        return 2
    try:
        return run(a.mode, hosts, a.ref, test=a.test, commit=a.commit)
    except KeyboardInterrupt:
        print("\ninterrupted")
        return 130


if __name__ == "__main__":
    sys.exit(main())
