// IkAddFuncs.java - create a function at each address of a list (one hex address a line), for the routines
// only reached through pointers (handler tables, task lists), which auto-analysis does not follow.
// A candidate inside an existing function splits it: the existing body is cut back at the candidate.
// args: CANDIDATES.txt...
//@category Ikaruga
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import java.nio.file.*;

public class IkAddFuncs extends GhidraScript {
    @Override
    public void run() throws Exception {
        AddressSpace sp = currentProgram.getAddressFactory().getDefaultAddressSpace();
        Listing lst = currentProgram.getListing();
        FunctionManager fm = currentProgram.getFunctionManager();
        int made = 0, split = 0, bad = 0;
        java.util.List<String> lines = new java.util.ArrayList<>();
        for (String f : getScriptArgs()) lines.addAll(Files.readAllLines(Paths.get(f)));
        for (String line : lines) {
            line = line.trim();
            if (line.isEmpty() || line.startsWith("#")) continue;
            Address a = sp.getAddress(Long.parseLong(line.split("\\s+")[0], 16));
            if (fm.getFunctionAt(a) != null) continue;
            Function in = fm.getFunctionContaining(a);
            if (lst.getInstructionAt(a) == null) {
                if (lst.getDefinedDataContaining(a) != null) clearListing(a);
                new DisassembleCommand(a, null, true).applyTo(currentProgram, monitor);
            }
            if (lst.getInstructionAt(a) == null) { bad++; continue; }
            if (in != null) {
                // cut the containing function back to the candidate, then let the new one take the rest
                AddressSet body = new AddressSet(in.getBody());
                body.deleteRange(a, in.getBody().getMaxAddress());
                try { in.setBody(body); split++; } catch (Exception e) { bad++; continue; }
            }
            CreateFunctionCmd cmd = new CreateFunctionCmd(a);
            if (cmd.applyTo(currentProgram, monitor)) made++; else bad++;
        }
        println("IkAddFuncs: " + made + " functions made (" + split + " by splitting), " + bad + " not made");
    }
}
