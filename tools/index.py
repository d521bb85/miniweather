"""Keep project C++ files and their RISC-V system headers in the clangd index."""
import json
from pathlib import Path
import shlex
import subprocess

subprocess.run(["pio", "run", "-s", "-e", "h2", "-t", "compiledb"], check=True)
database = Path("compile_commands.json")
entries = []
for row in json.loads(database.read_text()):
    source = (Path(row["directory"]) / row["file"]).resolve()
    if not source.is_relative_to(Path("src").resolve()):
        continue
    compiler, *flags = row.get("arguments") or shlex.split(row["command"])
    lang = "c" if source.suffix == ".c" else "c++"
    probe = subprocess.run(
        [compiler, "-E", "-v", "-x", lang, "-"],
        input="", text=True, capture_output=True, check=True,
    )
    paths = probe.stderr.split("#include <...> search starts here:")[1]
    args = [compiler, "--target=riscv32-esp-elf", "-nostdlibinc"]
    # Keep SDK flags intact for the build, skip GCC-only options in clangd.
    args.extend(f for f in flags if not f.startswith(
        ("-m", "-fstrict-volatile-bitfields", "-fno-tree-", "-fno-jump-tables")
    ))
    for path in paths.split("End of search list.")[0].splitlines():
        if path.strip():
            args.extend(["-isystem", str(Path(path.strip()).resolve())])
    entries.append(dict(directory=row["directory"], file=str(source), arguments=args))
if not entries:
    raise SystemExit("No sources found in src/")
database.write_text(json.dumps(entries, indent=2) + "\n")
