// IkSplit.java - split the program's block where its code ends (args: HEXADDR): below it read-only and
// executable (so the decompiler folds the constant pools into addresses), from it on writable data.
//@category Ikaruga
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.mem.*;

public class IkSplit extends GhidraScript {
    @Override
    public void run() throws Exception {
        Memory m = currentProgram.getMemory();
        Address at = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(Long.parseLong(getScriptArgs()[0], 16));
        MemoryBlock b = m.getBlock(at);
        if (!b.getStart().equals(at)) m.split(b, at);
        MemoryBlock code = m.getBlock(at.subtract(1)), data = m.getBlock(at);
        code.setName("text"); code.setWrite(false); code.setExecute(true);
        data.setName("data"); data.setWrite(true); data.setExecute(false);
        println("IkSplit: text " + code.getStart() + "-" + code.getEnd() + " read-only, data " + data.getStart() + "-" + data.getEnd());
    }
}
