// IkExport.java - Ghidra post-analysis script: writes every function (address, size, name, where its name
// came from) and its decompiled C. args: OUTDIR [decompile: 1/0]
//@category Ikaruga
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;

public class IkExport extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        File out = new File(args[0]); out.mkdirs();
        boolean dec = args.length < 2 || !args[1].equals("0");
        FunctionManager fm = currentProgram.getFunctionManager();
        PrintWriter tsv = new PrintWriter(new FileWriter(new File(out, "functions.tsv")));
        tsv.println("# address\tsize\tname\tsource (IMPORTED: an SDK object's symbol; DEFAULT: found by analysis)");
        DecompInterface di = null;
        PrintWriter c = null;
        int n = 0, chunk = -1;
        if (dec) {
            di = new DecompInterface();
            DecompileOptions opt = new DecompileOptions();
            di.setOptions(opt);
            di.toggleCCode(true); di.toggleSyntaxTree(false);
            di.openProgram(currentProgram);
        }
        for (Function fn : fm.getFunctions(true)) {
            long at = fn.getEntryPoint().getOffset();
            long size = fn.getBody().getNumAddresses();
            Symbol s = fn.getSymbol();
            tsv.printf("%08X\t%d\t%s\t%s%n", at, size, fn.getName(), s.getSource());
            n++;
            if (!dec) continue;
            int ch = (int) ((at - 0x8C020000L) >> 16);
            if (ch != chunk) {
                if (c != null) c.close();
                chunk = ch;
                c = new PrintWriter(new FileWriter(new File(out, String.format("decomp_%08X.c", 0x8C020000L + ((long) ch << 16))), false));
            }
            DecompileResults r = di.decompileFunction(fn, 60, monitor);
            c.printf("%n/* %08X %s (%d bytes) */%n", at, fn.getName(), size);
            // without the decompiler's "Removing unreachable block" notes (one per FPSCR branch it folded)
            if (r != null && r.decompileCompleted())
                c.print(r.getDecompiledFunction().getC().replaceAll(
                    "(?m)^/\\* WARNING: Removing unreachable block \\(ram,0x[0-9a-f]+\\) \\*/\\r?\\n", ""));
            else c.println("/* decompile failed: " + (r == null ? "?" : r.getErrorMessage()) + " */");
        }
        if (c != null) c.close();
        tsv.close();
        if (di != null) di.dispose();
        println("IkExport: " + n + " functions written to " + out);
    }
}
