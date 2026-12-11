import builtins
import os
import sys
from pathlib import Path


if len(sys.argv) < 2:
    raise SystemExit(
        "usage: gen_appbin_compat.py SDK_GENERATOR "
        "[--toolchain-prefix PREFIX] [arguments...]"
    )

generator = Path(sys.argv[1])
if not generator.is_file():
    raise FileNotFoundError(generator)

args = sys.argv[2:]
if args[:1] == ["--toolchain-prefix"]:
    if len(args) < 2:
        raise SystemExit("--toolchain-prefix requires a compiler prefix")
    prefix = args[1]
    if (
        os.name == "nt"
        and len(prefix) >= 3
        and prefix[0] == "/"
        and prefix[1].isalpha()
        and prefix[2] == "/"
    ):
        prefix = prefix[1].upper() + ":" + prefix[2:]
    toolchain_dir = str(Path(prefix).parent)
    os.environ["PATH"] = toolchain_dir + os.pathsep + os.environ.get("PATH", "")
    args = args[2:]

output = Path("eagle.app.flash.bin")
if output.exists():
    output.unlink()

original_system = os.system


def checked_system(command):
    status = original_system(command)
    if status != 0:
        raise RuntimeError(
            "SDK image generator command failed with status %d: %s"
            % (status, command)
        )
    return status


os.system = checked_system

compat_builtins = vars(builtins).copy()
compat_builtins["long"] = int
compat_builtins["ord"] = lambda value: value if isinstance(value, int) else builtins.ord(value)
compat_builtins["chr"] = lambda value: bytes((value,))

sys.argv = [str(generator)] + args
namespace = {
    "__builtins__": compat_builtins,
    "__file__": str(generator),
    "__name__": "__main__",
}
try:
    exec(compile(generator.read_text(encoding="utf-8"), str(generator), "exec"), namespace)
except SystemExit as error:
    if error.code not in (None, 0):
        raise

if not output.is_file() or output.stat().st_size == 0:
    raise RuntimeError("SDK image generator did not create eagle.app.flash.bin")
