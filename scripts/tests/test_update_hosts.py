# SPDX-License-Identifier: MIT
"""Tests for scripts/update_hosts.py on clones of this repository, at commits of its history."""
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import update_hosts as u  # noqa: E402

OLD, NEW = "21314b1", "82e4498"  # NEW adds core/buttons.h


def git(repo, *args):
    return subprocess.run(["git", "-C", str(repo), *args], check=True, capture_output=True, text=True).stdout.strip()


def have_history():
    return subprocess.run(["git", "-C", str(u.ROOT), "cat-file", "-e", OLD], capture_output=True).returncode == 0


pytestmark = pytest.mark.skipif(not have_history(), reason="shallow clone")


def clone(dst, commit):
    subprocess.run(["git", "clone", "-q", "--no-checkout", str(u.ROOT), str(dst)], check=True)
    git(dst, "checkout", "-q", "--detach", commit)


def host(root, name, submodule):
    h = root / name
    h.mkdir()
    git(h, "init", "-q")
    clone(h / u.SUB, OLD)
    if submodule:
        (h / ".gitmodules").write_text(f'[submodule "m"]\n\tpath = {u.SUB}\n')
    else:
        # What a copy has: the files, and no .git.
        (h / u.SUB / ".git").rename(root / f"{name}.git")
    return h


@pytest.fixture
def root(tmp_path):
    clone(tmp_path / "mx-code", NEW)
    return tmp_path


def run(root, mode, *hosts):
    lines = []
    return u.run(mode, hosts, NEW, root=root / "mx-code", out=lines.append), "\n".join(lines)


@pytest.mark.parametrize("submodule", [True, False])
def test_check_then_update(root, submodule):
    h = host(root, "h", submodule)
    status, out = run(root, "check", h)
    assert status == 1 and "3 behind" in out
    assert not (h / u.SUB / "source/projects/mxcode/core/buttons.h").exists()
    status, out = run(root, "update", h)
    assert status == 0 and f"{OLD} -> {NEW}" in out
    assert (h / u.SUB / "source/projects/mxcode/core/buttons.h").is_file()
    status, out = run(root, "check", h)
    assert status == 0 and "up to date" in out
    assert git(h, "diff", "--cached", "--name-only") == ""


@pytest.mark.parametrize("submodule", [True, False])
def test_local_edit_is_kept(root, submodule):
    h = host(root, "h", submodule)
    f = h / u.SUB / "README.md"
    f.write_text("mine")
    status, out = run(root, "update", h)
    assert status == 1 and "skipped" in out
    assert f.read_text() == "mine"


@pytest.mark.parametrize("submodule", [True, False])
def test_extra_file_is_kept(root, submodule):
    h = host(root, "h", submodule)
    f = h / u.SUB / "extra.cpp"
    f.write_text("mine")
    assert run(root, "update", h)[0] == 1
    assert f.read_text() == "mine"


def test_newer_submodule_is_kept(root):
    h = host(root, "h", True)
    out = []
    assert u.run("update", [h], "1956567", root=root / "mx-code", out=out.append) == 1
    assert "commits the target lacks" in out[-1]
    assert git(h / u.SUB, "rev-parse", "--short=7", "HEAD") == OLD


def test_copy_removes_files_gone_from_target(root):
    h = host(root, "h", False)
    assert run(root, "update", h)[0] == 0
    u.move_copy(root / "mx-code", h / u.SUB, NEW, OLD)
    assert not (h / u.SUB / "source/projects/mxcode/core/buttons.h").exists()


def test_ignored_new_file_is_reported(root):
    h = host(root, "h", False)
    (h / ".gitignore").write_text("buttons.h\n")
    status, out = run(root, "update", h)
    assert status == 1 and ".gitignore" in out


def test_one_skipped_host_does_not_stop_the_rest(root):
    a, b = host(root, "a", True), host(root, "b", True)
    (a / u.SUB / "README.md").write_text("mine")
    status, out = run(root, "update", a, b)
    assert status == 1 and "skipped" in out and f"{OLD} -> {NEW}" in out


def test_submodule_not_checked_out(root):
    h = root / "h"
    (h / u.SUB).mkdir(parents=True)
    git(h, "init", "-q")
    (h / ".gitmodules").write_text(f"path = {u.SUB}\n")
    status, out = run(root, "update", h)
    assert status == 1 and "submodule update --init" in out


def test_find_hosts_puts_adapters_first(root):
    for name in ("b", "mx-code-adapters", "a"):
        (root / name / u.SUB).mkdir(parents=True)
        (root / name / ".git").mkdir()
    assert [p.name for p in u.find_hosts(root)] == ["mx-code-adapters", "a", "b"]


@pytest.mark.parametrize("ok", [True, False])
def test_make_test_result(tmp_path, ok):
    (tmp_path / "Makefile").write_text(f"test:\n\t@{'true' if ok else 'false'}\n")
    assert u.make_test(tmp_path, tmp_path, lambda s: None) is ok


def test_make_test_sets_pwd(tmp_path):
    (tmp_path / "Makefile").write_text("test:\n\t@test '$(PWD)' = '$(CURDIR)'\n")
    host = tmp_path.resolve()
    assert u.make_test(host, host, lambda s: None)


def committed_host(root, submodule=True):
    """A host with mx-code at OLD committed and pushed, and other work in progress."""
    h = host(root, "h", submodule)
    for k, v in (("user.name", "t"), ("user.email", "t@example.com"), ("commit.gpgsign", "false")):
        git(h, "config", k, v)
    (h / "mine").write_text("1")
    git(h, "add", "-A")
    git(h, "commit", "-qm", "first")
    git(root, "init", "-q", "--bare", "remote.git")
    git(h, "remote", "add", "origin", str(root / "remote.git"))
    git(h, "push", "-qu", "origin", "HEAD")
    (h / "mine").write_text("2")
    git(h, "add", "mine")
    return h


def run_commit(root, h, *answers, **kw):
    """Answers the questions in order; returns (status, output, questions)."""
    lines, asked, left = [], [], list(answers)

    def ask(question):
        asked.append(question)
        return left.pop(0)

    status = u.run("update", [h], NEW, root=root / "mx-code", commit=True, ask=ask, out=lines.append, **kw)
    assert not left
    return status, "\n".join(lines), asked


def pushed(h):
    git(h, "fetch", "-q")
    return git(h, "rev-parse", "HEAD") == git(h, "rev-parse", "@{u}")


@pytest.mark.parametrize("submodule", [True, False])
def test_commit_and_push(root, submodule):
    h = committed_host(root, submodule)
    status, out, asked = run_commit(root, h, True, True)
    assert status == 0 and len(asked) == 2 and "not tested" in asked[0]
    assert git(h, "log", "-1", "--format=%s") == f"update mx-code to {NEW}"
    assert git(h, "status", "--porcelain", "--", u.SUB) == ""
    assert all(p.startswith(u.SUB) for p in git(h, "show", "--format=", "--name-only").splitlines())
    assert git(h, "diff", "--cached", "--name-only") == "mine"  # still staged, not committed
    assert pushed(h)
    assert run_commit(root, h)[2] == []  # nothing left to ask


def test_declined_steps_are_offered_again(root):
    h = committed_host(root)
    first = git(h, "rev-parse", "HEAD")
    assert run_commit(root, h, False)[0] == 0
    assert git(h, "rev-parse", "HEAD") == first
    assert git(h, "diff", "--cached", "--name-only") == "mine"
    run_commit(root, h, True, False)
    assert git(h, "rev-parse", "HEAD~1") == first and not pushed(h)
    _, _, asked = run_commit(root, h, True)
    assert "push" in asked[0] and pushed(h)


def test_failed_tests_are_not_offered(root):
    h = committed_host(root)
    (h / "Makefile").write_text("test:\n\t@false\n")
    status, _, asked = run_commit(root, h, test=True)
    assert status == 1 and asked == []


def test_rejected_push_is_reported(root):
    h = committed_host(root)
    git(root, "clone", "-q", "remote.git", "other")
    git(root / "other", "-c", "user.name=t", "-c", "user.email=t@example.com", "commit", "-q", "--allow-empty", "-m", "x")
    git(root / "other", "push", "-q")
    status, out, _ = run_commit(root, h, True, True)
    assert status == 1 and "stopped: git push" in out


def test_commit_refuses_detached_and_never_committed(root):
    h = committed_host(root)
    git(h, "checkout", "-q", "--detach")
    status, out, asked = run_commit(root, h)
    assert status == 1 and "detached" in out and asked == []
    (root / "new").mkdir()
    n = host(root / "new", "n", True)
    git(n, "-c", "user.name=t", "-c", "user.email=t@example.com", "commit", "-q", "--allow-empty", "-m", "x")
    status, out, asked = run_commit(root, n)
    assert status == 1 and "never committed" in out and asked == []


def test_commit_needs_a_pushed_target(root):
    m = root / "mx-code"
    git(m, "-c", "user.name=t", "-c", "user.email=t@example.com", "commit", "-q", "--allow-empty", "-m", "local")
    h = committed_host(root)
    out = []
    assert u.run("update", [h], "HEAD", root=m, commit=True, ask=None, out=out.append) == 2
    assert "not pushed" in out[-1]
    assert git(h / u.SUB, "rev-parse", "--short=7", "HEAD") == OLD


def test_commit_needs_a_terminal(monkeypatch, capsys):
    monkeypatch.setattr(sys.stdin, "isatty", lambda: False, raising=False)
    with pytest.raises(SystemExit):
        u.main(["update", "--commit"])
    assert "terminal" in capsys.readouterr().err
