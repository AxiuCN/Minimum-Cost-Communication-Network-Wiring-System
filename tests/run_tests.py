"""编译并运行全部测试。

用法（在仓库根目录或任意目录均可）：
    python tests/run_tests.py

依赖：Windows、MSVC 的 cl（PATH 中可用）、Python 3。
编译产物和测试日志写入 tests/_work/（已被 .gitignore 忽略）。
"""
from __future__ import annotations

import re
import shutil
import subprocess
import sys
from pathlib import Path

TESTS = Path(__file__).resolve().parent
REPO = TESTS.parent
WORK = TESTS / "_work"
BUILD = WORK / "build"
LOGS = WORK / "logs"

CORE_SOURCES = ["graph.c", "mst.c", "path.c", "file.c", "menu.c"]
MAIN_SOURCES = ["file.c", "graph.c", "main.c", "menu.c", "mst.c", "path.c"]
EXPECTED = {
    "core": 1562,
    "misc": 62,
    "password": 25,
    "files": 57,
    "menu": 52,
}


def decode(data: bytes, encoding: str = "gbk") -> str:
    return data.decode(encoding, errors="replace")


def run_cl(exe_name: str, sources: list[Path], include_repo: bool) -> Path:
    """编译一个 EXE 到 tests/_work/build，返回 EXE 路径。"""
    obj_dir = BUILD / (exe_name + "_obj")
    obj_dir.mkdir(parents=True, exist_ok=True)
    exe = BUILD / (exe_name + ".exe")
    cmd = [
        cl,
        "/nologo",
        "/W3",
        "/source-charset:utf-8",
        "/execution-charset:gbk",
        f"/Fe:{exe}",
    ]
    if include_repo:
        cmd.append(f"/I{REPO}")
    cmd.extend(str(source) for source in sources)
    proc = subprocess.run(
        cmd,
        cwd=str(obj_dir),
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    output = decode(proc.stdout)
    (LOGS / f"compile_{exe_name}.log").write_text(output, encoding="utf-8")
    if proc.returncode != 0 or "warning C" in output or "error C" in output:
        print(f"编译失败或有警告：{exe_name}（退出码 {proc.returncode}）")
        print(output)
        raise SystemExit(1)
    print(f"[OK] 编译 {exe_name}.exe：0 警告、0 错误")
    return exe


def run_c_harness(
    name: str,
    exe: Path,
    args: list[str],
    cwd: Path,
    expected_checks: int,
) -> int:
    cwd.mkdir(parents=True, exist_ok=True)
    proc = subprocess.run(
        [str(exe), *args],
        cwd=str(cwd),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    out = decode(proc.stdout)
    err = decode(proc.stderr)
    log_name = name if not args else f"{name}_{args[0]}"
    (LOGS / f"{log_name}.log").write_text(out + ("\n[stderr]\n" + err if err else ""),
                                          encoding="utf-8")
    match = re.search(r"CHECKS=(\d+) FAILURES=(\d+)", out)
    if proc.returncode != 0 or not match:
        print(f"[FAIL] {log_name}（退出码 {proc.returncode}）")
        print(out[-2000:])
        if err:
            print(err[-2000:])
        raise SystemExit(1)
    checks, failures = int(match.group(1)), int(match.group(2))
    if failures != 0 or checks != expected_checks:
        print(f"[FAIL] {log_name}：CHECKS={checks}（期望 {expected_checks}），"
              f"FAILURES={failures}")
        print(out[-2000:])
        raise SystemExit(1)
    print(f"[OK] {log_name}：{checks} 项检查，0 失败")
    return checks


def main() -> int:
    global cl
    if WORK.exists():
        shutil.rmtree(WORK)
    BUILD.mkdir(parents=True)
    LOGS.mkdir(parents=True)

    cl = shutil.which("cl")
    if cl is None:
        print("找不到 cl，请在已加载 MSVC 环境的终端中运行。")
        return 1
    if sys.version_info < (3, 8):
        print("需要 Python 3.8 或更高版本。")
        return 1

    netdesign = run_cl("netdesign", [REPO / name for name in MAIN_SOURCES],
                       include_repo=False)
    core_exe = run_cl("test_core", [TESTS / "test_core.c"] +
                      [REPO / name for name in CORE_SOURCES], include_repo=True)
    review_exe = run_cl("test_review", [TESTS / "test_review.c"] +
                        [REPO / name for name in CORE_SOURCES], include_repo=True)

    total = 0
    total += run_c_harness("core", core_exe, [], WORK / "run_core",
                           EXPECTED["core"])
    for mode in ("misc", "password", "files"):
        total += run_c_harness("review", review_exe, [mode],
                               WORK / f"run_review_{mode}", EXPECTED[mode])

    menu_log = LOGS / "test_review_menu.log"
    proc = subprocess.run(
        [sys.executable, "-X", "utf8", str(TESTS / "test_review_menu.py"),
         "--exe", str(netdesign), "--work-dir", str(WORK / "run_menu")],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    menu_out = decode(proc.stdout, "utf-8")
    menu_log.write_text(menu_out, encoding="utf-8")
    match = re.search(r"ALL REVIEW MENU CHECKS PASSED: (\d+)", menu_out)
    if proc.returncode != 0 or not match or int(match.group(1)) != EXPECTED["menu"]:
        print(f"[FAIL] test_review_menu（退出码 {proc.returncode}）")
        print(menu_out[-3000:])
        return 1
    total += int(match.group(1))
    print(f"[OK] test_review_menu：{match.group(1)} 项检查，全部通过")
    print(f"全部通过：共 {total} 项检查（核心回归 {EXPECTED['core']}，审核与复审整改 "
          f"{total - EXPECTED['core']}），日志在 {LOGS}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
