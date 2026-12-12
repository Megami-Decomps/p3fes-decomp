"""build.replace_file: a bounded, logged retry of os.replace on Windows PermissionError (a scanner / indexer briefly holding the file)."""
import os
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import build


def flaky(failures, error=PermissionError(13, "Access is denied")):
    calls = []
    real = os.replace

    def replace(source, destination):
        calls.append(source)
        if len(calls) <= failures:
            raise error
        real(source, destination)
    return calls, replace


def files(tmp_path):
    source, destination = tmp_path / "a.tmp", tmp_path / "plan.json"
    source.write_text("new")
    destination.write_text("old")
    return source, destination


def test_plain_replace_needs_no_retry(tmp_path, capsys):
    source, destination = files(tmp_path)
    build.replace_file(source, destination, windows=True)
    assert destination.read_text() == "new" and not source.exists()
    assert capsys.readouterr().err == ""


def test_windows_retries_then_succeeds_and_logs_each_wait(tmp_path, monkeypatch, capsys):
    source, destination = files(tmp_path)
    calls, replace = flaky(3)
    waits = []
    monkeypatch.setattr(os, "replace", replace)
    build.replace_file(source, destination, windows=True, sleep=waits.append)
    assert len(calls) == 4 and destination.read_text() == "new"
    assert waits == [0.05, 0.1, 0.2]
    err = capsys.readouterr().err.splitlines()
    assert len(err) == 3 and "plan.json" in err[0] and "attempt 1/8" in err[0] and "attempt 3/8" in err[2]


def test_retry_is_bounded_and_the_last_error_is_raised(tmp_path, monkeypatch, capsys):
    source, destination = files(tmp_path)
    calls, replace = flaky(10 ** 6)
    waits = []
    monkeypatch.setattr(os, "replace", replace)
    with pytest.raises(PermissionError):
        build.replace_file(source, destination, attempts=5, delay=1, windows=True, sleep=waits.append)
    assert len(calls) == 5 and waits == [1, 2, 4, 8]
    assert destination.read_text() == "old" and source.exists()          # nothing lost: the temp file is still there for the caller's cleanup
    assert capsys.readouterr().err.count("retrying") == 4


def test_other_platforms_and_other_errors_are_not_retried(tmp_path, monkeypatch):
    source, destination = files(tmp_path)
    calls, replace = flaky(10 ** 6)
    monkeypatch.setattr(os, "replace", replace)
    with pytest.raises(PermissionError):
        build.replace_file(source, destination, windows=False, sleep=lambda _: pytest.fail("slept"))
    assert len(calls) == 1
    calls, replace = flaky(10 ** 6, FileNotFoundError(2, "gone"))
    monkeypatch.setattr(os, "replace", replace)
    with pytest.raises(FileNotFoundError):
        build.replace_file(source, destination, windows=True, sleep=lambda _: pytest.fail("slept"))
    assert len(calls) == 1


def test_the_progress_report_write_goes_through_the_retry(tmp_path, monkeypatch, capsys):
    calls, replace = flaky(2)
    monkeypatch.setattr(os, "replace", replace)
    monkeypatch.setattr(build.time, "sleep", lambda _: None)
    monkeypatch.setattr(build, "IS_WINDOWS", True)
    out = tmp_path / "out.json"
    build.write_progress_report(out, "image", "retail", 3, [], [], plan_sha1="abc")
    assert '"plan_sha1": "abc"' in out.read_text(encoding="utf-8") and len(calls) == 3
    assert capsys.readouterr().err.count("retrying") == 2
