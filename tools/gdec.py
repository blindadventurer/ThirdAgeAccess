"""gdec.py: decompile or disassemble functions of SLUS_210.27 from the Ghidra project ThirdAgeAccess (R5900 language).

Run with the Ghidra MCP venv's python (it has pyghidra):
  C:\\tools\\mcp\\ghidra\\Scripts\\python.exe tools\\gdec.py dec 0x11a880 [0x...]
  ... gdec.py xref 0x11a880            callers of an address
  ... gdec.py str TeleportToPos        strings containing text, with their references
  ... gdec.py rename 0x11a880 Name     give a function a name (saved)
Used while the session's own Ghidra MCP server holds another project (the folder rename to ThirdAgeAccess makes the
MCP server open this project directly in the next session).
"""
import os
import sys

os.environ.setdefault('GHIDRA_INSTALL_DIR', r'C:\tools\ghidra\ghidra_12.2_PUBLIC')
import pyghidra

pyghidra.start()

from ghidra.base.project import GhidraProject  # noqa: E402
from ghidra.app.decompiler import DecompInterface  # noqa: E402
from ghidra.util.task import ConsoleTaskMonitor  # noqa: E402

PROJECT_DIR, PROJECT = r'C:\tools\ghidra-projects', 'ThirdAgeAccess'


def main():
    cmd, args = sys.argv[1], sys.argv[2:]
    write = cmd == 'rename'
    project = GhidraProject.openProject(PROJECT_DIR, PROJECT, not write)
    program = project.openProgram('/', 'SLUS_210.27', not write)
    space = program.getAddressFactory().getDefaultAddressSpace()
    fm = program.getFunctionManager()
    mon = ConsoleTaskMonitor()
    try:
        if cmd == 'dec':
            dec = DecompInterface()
            dec.openProgram(program)
            for a in args:
                addr = space.getAddress(int(a, 16))
                f = fm.getFunctionAt(addr) or fm.getFunctionContaining(addr)
                if f is None:
                    print(f'// no function at {a}')
                    continue
                r = dec.decompileFunction(f, 60, mon)
                print(f'// ==== {f.getName()} @ {f.getEntryPoint()}')
                print(r.getDecompiledFunction().getC() if r.decompileCompleted() else '// failed: ' + r.getErrorMessage())
        elif cmd == 'xref':
            for a in args:
                addr = space.getAddress(int(a, 16))
                for ref in program.getReferenceManager().getReferencesTo(addr):
                    src = ref.getFromAddress()
                    f = fm.getFunctionContaining(src)
                    print(f'{a} <- {src} {ref.getReferenceType()} in {f.getName() if f else "?"}')
        elif cmd == 'str':
            listing = program.getListing()
            want = args[0]
            for d in listing.getDefinedData(True):
                v = d.getValue()
                if isinstance(v, str) and want in v:
                    refs = [str(r.getFromAddress()) for r in program.getReferenceManager().getReferencesTo(d.getAddress())]
                    print(f'{d.getAddress()} "{v[:80]}" refs {refs[:10]}')
        elif cmd == 'rename':
            from ghidra.program.model.symbol import SourceType
            addr = space.getAddress(int(args[0], 16))
            f = fm.getFunctionAt(addr)
            tx = program.startTransaction('rename')
            f.setName(args[1], SourceType.USER_DEFINED)
            program.endTransaction(tx, True)
            project.save(program)
            print('renamed', args[0], args[1])
    finally:
        project.close()


if __name__ == '__main__':
    main()
