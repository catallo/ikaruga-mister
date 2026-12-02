// IkNames.java - apply names from TSV files: address <tab> name <tab> kind (func | data) [<tab> comment].
// A func gets a function made (or renamed) at the address; data gets a primary label. A name already
// there from analysis (FUN_, DAT_, LAB_) is replaced; a name given by hand earlier is replaced too.
// args: FILE.tsv...
//@category Ikaruga
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.nio.file.*;

public class IkNames extends GhidraScript {
    @Override
    public void run() throws Exception {
        AddressSpace sp = currentProgram.getAddressFactory().getDefaultAddressSpace();
        Listing lst = currentProgram.getListing();
        SymbolTable st = currentProgram.getSymbolTable();
        int nf = 0, nd = 0, bad = 0;
        for (String file : getScriptArgs()) {
            for (String line : Files.readAllLines(Paths.get(file))) {
                if (line.isBlank() || line.startsWith("#")) continue;
                String[] c = line.split("\t");
                if (c.length < 3) continue;
                Address a = sp.getAddress(Long.parseLong(c[0].trim(), 16));
                String name = c[1].trim(), kind = c[2].trim();
                try {
                    if (kind.equals("func")) {
                        if (lst.getInstructionAt(a) == null) new DisassembleCommand(a, null, true).applyTo(currentProgram, monitor);
                        Function f = lst.getFunctionAt(a);
                        if (f == null) f = createFunction(a, name);
                        if (f == null) { bad++; continue; }
                        f.setName(name, SourceType.USER_DEFINED);
                        nf++;
                    } else {
                        st.createLabel(a, name, SourceType.USER_DEFINED).setPrimary();
                        nd++;
                    }
                    if (c.length > 3 && !c[3].isBlank()) setPlateComment(a, c[3]);
                } catch (Exception e) { bad++; println(file + ": " + line + ": " + e); }
            }
        }
        println("IkNames: " + nf + " routines, " + nd + " data named, " + bad + " not");
    }
}
