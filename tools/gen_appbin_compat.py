import builtins
import sys
from pathlib import Path


if len(sys.argv) < 2:
    raise SystemExit("usage: gen_appbin_compat.py SDK_GENERATOR [arguments...]")

generator = Path(sys.argv[1])
if not generator.is_file():
    raise FileNotFoundError(generator)

compat_builtins = vars(builtins).copy()
compat_builtins["long"] = int
compat_builtins["ord"] = lambda value: value if isinstance(value, int) else builtins.ord(value)
compat_builtins["chr"] = lambda value: bytes((value,))

sys.argv = [str(generator)] + sys.argv[2:]
namespace = {
    "__builtins__": compat_builtins,
    "__file__": str(generator),
    "__name__": "__main__",
}
exec(compile(generator.read_text(encoding="utf-8"), str(generator), "exec"), namespace)
