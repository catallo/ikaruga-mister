// IkFpuStarts.java - routines whose first instruction saves a float register (fmov.s frN,@-r15): analysis and
// tools/gapscan.py missed their true start and made routines of their pieces. Each line of the list is the true
// start, then the starts of the pieces: the pieces' functions are removed and one is made at the true start.
// args: LIST.txt (work/fpu_starts.txt, made by tools/rebuild.sh)
//@category Ikaruga
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import java.nio.file.*;

public class IkFpuStarts extends GhidraScript {
    @Override
    public void run() throws Exception {
        AddressSpace sp = currentProgram.getAddressFactory().getDefaultAddressSpace();
        Listing lst = currentProgram.getListing();
        FunctionManager fm = currentProgram.getFunctionManager();
        int made = 0, removed = 0, bad = 0;
        for (String line : Files.readAllLines(Paths.get(getScriptArgs()[0]))) {
            String[] p = line.trim().split("\\s+");
            if (p.length == 0 || p[0].isEmpty()) continue;
            Address a = sp.getAddress(Long.parseLong(p[0], 16));
            for (int i = 1; i < p.length; i++) {
                Address e = sp.getAddress(Long.parseLong(p[i], 16));
                if (fm.getFunctionAt(e) != null && fm.removeFunction(e)) removed++;
            }
            Function at = fm.getFunctionAt(a);
            if (at != null && at.getBody().getNumAddresses() <= 16) {
                fm.removeFunction(a);           // a stub of a few bytes at the true start: made again over the whole
            }
            Function in = fm.getFunctionContaining(a);
            if (in != null && !in.getEntryPoint().equals(a)) {
                AddressSet body = new AddressSet(in.getBody());
                body.deleteRange(a, in.getBody().getMaxAddress());
                try { in.setBody(body); } catch (Exception ex) { }
            }
            if (lst.getInstructionAt(a) == null) {
                if (lst.getDefinedDataContaining(a) != null) clearListing(a);
                new DisassembleCommand(a, null, true).applyTo(currentProgram, monitor);
            }
            if (fm.getFunctionAt(a) == null && new CreateFunctionCmd(a).applyTo(currentProgram, monitor)) made++;
            else if (fm.getFunctionAt(a) == null) bad++;
        }
        println("IkFpuStarts: " + made + " functions made at their true starts, " + removed + " pieces removed, " + bad + " not made");
    }
}
