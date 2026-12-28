"""真实 exe 菜单回归测试。由 tests/run_tests.py 调用，也可单独传 --exe/--work-dir 运行。"""
from argparse import ArgumentParser
from pathlib import Path
import shutil
import subprocess

_parser = ArgumentParser(description="通信网络布线系统真实菜单回归测试")
_parser.add_argument("--exe", required=True, help="编译后的 netdesign.exe 路径")
_parser.add_argument("--work-dir", required=True, help="测试临时目录，会被清空重建")
_args = _parser.parse_args()
BASE = Path(_args.work_dir).resolve()
EXE = Path(_args.exe).resolve()
BASE.mkdir(parents=True, exist_ok=True)
checks = 0


def check(cond, msg):
    global checks
    checks += 1
    if not cond:
        raise AssertionError(msg)
    print("OK", msg)


def run_case(name, input_text, setup=None):
    cwd = BASE / ("run_" + name)
    if cwd.exists():
        shutil.rmtree(cwd)
    cwd.mkdir()
    if setup:
        setup(cwd)
    proc = subprocess.run(
        [str(EXE)],
        input=input_text.encode("ascii"),
        cwd=str(cwd),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=15,
    )
    out = proc.stdout.decode("gbk", errors="replace")
    err = proc.stderr.decode("gbk", errors="replace")
    (BASE / ("menu_review_" + name + ".out.txt")).write_text(out, encoding="utf-8")
    (BASE / ("menu_review_" + name + ".err.txt")).write_text(err, encoding="utf-8")
    print(f"=== {name}: exit={proc.returncode} stdout={len(proc.stdout)} stderr={len(proc.stderr)}")
    return proc.returncode, out, err, cwd


# 1. 普通用户选主菜单 6 被拒绝，不产生任何运行时文件。
rc, out, err, cwd = run_case("normal_denied", "2\n\n6\n\n0\n")
check(rc == 0, "normal_denied: exit 0")
check("权限不足！该功能只有管理员才能使用。" in out, "normal_denied: permission denied")
check("********** 数据文件管理 **********" not in out,
      "normal_denied: file menu not displayed")
check("感谢使用，再见" in out, "normal_denied: main menu can still exit")
for fn in ("admin.pwd", "network.txt", "network_bak.txt", "result.txt"):
    check(not (cwd / fn).exists(), f"normal_denied: no runtime file {fn}")


# 2. admin.pwd 损坏：连续三次拒绝认证，不退回 123456，文件不改写。
def setup_corrupt_pwd(cwd):
    (cwd / "admin.pwd").write_bytes(b"ZZZZ\n")


rc, out, err, cwd = run_case("corrupt_pwd", "1\n123456\n123456\n123456\n\n0\n", setup_corrupt_pwd)
check(rc == 0, "corrupt_pwd: exit 0")
check(out.count("管理员密码文件不可用（损坏、无法读取或无法初始化），已拒绝认证，请管理员处理。") == 3,
      "corrupt_pwd: three refused attempts with message")
check("密码正确" not in out, "corrupt_pwd: default password not accepted")
check("连续 3 次密码错误，已转为普通用户身份。" in out, "corrupt_pwd: falls back to normal user")
check((cwd / "admin.pwd").read_bytes() == b"ZZZZ\n", "corrupt_pwd: corrupt file not rewritten")


# 3. 首次运行仍正常；默认密码仅对“文件不存在”的首次初始化生效。
rc, out, err, cwd = run_case("first_sample", "2\n\n0\n")
check(rc == 0 and "没有找到数据文件 network.txt" in out, "first_sample: sample loaded")
check("（有未保存的修改）" not in out and "要保存后再退出吗" not in out,
      "first_sample: no unsaved mask")
check("感谢使用，再见" in out, "first_sample: exit clean")
check(not (cwd / "admin.pwd").exists(), "first_sample: normal login creates no pwd file")


# 3b. 已存在的 network.txt 格式错误：不得伪装成“没有找到文件”，不得装入示例数据。
def setup_corrupt_data(cwd):
    (cwd / "network.txt").write_bytes(b"C 2 extra\n1 A\n2 B\nL 0\n")


rc, out, err, cwd = run_case("corrupt_startup", "2\n\n0\n", setup_corrupt_data)
check(rc == 0, "corrupt_startup: exit 0")
check("数据文件 network.txt 存在，但内容格式错误。" in out,
      "corrupt_startup: format error reported explicitly")
check("没有找到数据文件" not in out and "已装入示例数据" not in out,
      "corrupt_startup: not misreported as missing file or sample loaded")
check("数据：0 个城市、0 条线路" in out, "corrupt_startup: starts with empty graph")
check((cwd / "network.txt").read_bytes() == b"C 2 extra\n1 A\n2 B\nL 0\n",
      "corrupt_startup: original corrupt file not overwritten")
check(not (cwd / "network.txt.tmp").exists(), "corrupt_startup: no temp file produced")


# 4. 管理员默认密码初始化 + 保存成功 + 重新读取。
rc, out, err, cwd = run_case("admin_save", "1\n123456\n\n6\n1\n\n0\n0\n")
check(rc == 0, "admin_save: exit 0")
check("密码正确，你已以管理员身份登录。" in out, "admin_save: default admin init/login works")
check("保存成功！9 个城市、13 条线路已写入文件 network.txt。" in out,
      "admin_save: save success message")
check((cwd / "admin.pwd").exists() and (cwd / "network.txt").exists(),
      "admin_save: pwd and data files created")
check(not (cwd / "network.txt.tmp").exists(), "admin_save: no network.txt.tmp left")
raw = (cwd / "network.txt").read_bytes().decode("gbk")
check("C 9" in raw and "L 13" in raw and "# 通信网络数据文件" in raw,
      "admin_save: saved file has expected header/counts")

rc, out, err, cwd = run_case("admin_reload", "2\n\n0\n", lambda d: shutil.copyfile(
    BASE / "run_admin_save" / "network.txt", d / "network.txt"))
check(rc == 0 and "已从数据文件 network.txt 读入 9 个城市、13 条线路。" in out,
      "admin_reload: saved file loads back")


# 4b. 普通文件读取：ERR_NOFILE 提示只表示“不存在”，不再说“无法打开”。
rc, out, err, cwd = run_case(
    "missing_load", "1\n123456\n\n6\n2\nmissing.txt\n\n0\n0\n")
check(rc == 0, "missing_load: exit 0")
check("文件 missing.txt 不存在！" in out, "missing_load: message says file does not exist")
check("不存在或无法打开" not in out, "missing_load: stale ERR_NOFILE wording removed")


# 5. 管理员从备份恢复前仍有确认；取消/确认行为保持正常。
def setup_backup(cwd):
    data = b"C 2\n1 A\n2 B\nL 1\n1 2 10\n"
    (cwd / "network.txt").write_bytes(data)
    (cwd / "network_bak.txt").write_bytes(data)


rc, out, err, cwd = run_case(
    "backup_restore",
    "1\n123456\n\n2\n1\nC\n\n0\n6\n4\n2\n\n4\n1\n\n0\n0\n",
    setup_backup,
)
check(rc == 0, "backup_restore: exit 0")
check("添加成功！C 的城市编号为 3。" in out, "backup_restore: city C added")
check(out.count("当前数据还没有保存，恢复后这些修改会丢失，要继续吗？") == 2,
      "backup_restore: confirmation twice")
check("当前数据：3 个城市、1 条线路" in out, "backup_restore: cancel keeps 3 cities")
check("恢复成功！已从文件 network_bak.txt 读入 2 个城市、1 条线路。" in out,
      "backup_restore: confirm restores 2 cities")


# 6. 保存被阻塞：原路径目录不受影响，无 .tmp 残留，保存失败留主菜单。
def setup_blocked_save(cwd):
    (cwd / "network.txt").mkdir()


rc, out, err, cwd = run_case(
    "save_blocked",
    "1\n123456\n\n2\n1\nX\n\n0\n0\n1\n\n0\n2\n",
    setup_blocked_save,
)
check(rc == 0, "save_blocked: exit 0")
check("数据文件 network.txt 存在，但无法打开或读取，请检查文件权限。" in out,
      "save_blocked: ERR_OPEN reported explicitly at startup")
check("没有找到数据文件" not in out and "已装入示例数据" not in out,
      "save_blocked: open failure not misreported as missing file or sample loaded")
check("数据：0 个城市、0 条线路" in out,
      "save_blocked: starts with empty graph after ERR_OPEN")
check("添加成功！X 的城市编号为 1。" in out,
      "save_blocked: city X can still be added from empty graph")
check("文件写入失败！请检查磁盘空间或目录权限。" in out, "save_blocked: ERR_WRITE displayed")
check("保存失败，未退出系统。" in out, "save_blocked: stays in system")
after = out[out.find("保存失败，未退出系统。"):]
check("（有未保存的修改）" in after, "save_blocked: still marked unsaved after failure")
check((cwd / "network.txt").is_dir(), "save_blocked: blocked target still directory")
check(not (cwd / "network.txt.tmp").exists(), "save_blocked: no temp file left after failure")


# 7. 结果文件写入失败：菜单显示错误，不谎报成功，无 .tmp 残留。
def setup_result_blocked(cwd):
    (cwd / "result.txt").mkdir()


rc, out, err, cwd = run_case(
    "result_blocked",
    "2\n\n5\n1\n\n\n0\n0\n",
    setup_result_blocked,
)
check(rc == 0, "result_blocked: exit 0")
check("文件写入失败！请检查磁盘空间或目录权限。" in out,
      "result_blocked: ERR_WRITE displayed")
check("布线方案已写入文件 result.txt。" not in out,
      "result_blocked: no false success message")
check((cwd / "result.txt").is_dir() and not (cwd / "result.txt.tmp").exists(),
      "result_blocked: blocking dir kept and temp cleaned")

print(f"ALL REVIEW MENU CHECKS PASSED: {checks}")
