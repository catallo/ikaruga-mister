// IkSetup.java - Ghidra pre-analysis script for Ikaruga (NAOMI, SH-4): maps the rest of the board's
// memory, names the hardware areas, and creates and names the Sega library routines libmatch.py placed.
// args: LIBMATCH.tsv
//@category Ikaruga
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.mem.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.listing.*;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import java.io.*;
import java.nio.file.*;
import java.util.*;

public class IkSetup extends GhidraScript {
    Address a(long x) { return currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(x); }

    void block(String name, long start, long len, boolean volatil, String comment) throws Exception {
        Memory m = currentProgram.getMemory();
        if (m.getBlock(a(start)) != null) return;
        MemoryBlock b = m.createUninitializedBlock(name, a(start), len, false);
        b.setRead(true); b.setWrite(true); b.setExecute(false); b.setVolatile(volatil);
        b.setComment(comment);
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        Memory m = currentProgram.getMemory();
        MemoryBlock prog = m.getBlock(a(0x8C020000L));
        prog.setName("main_bin"); prog.setWrite(true); prog.setExecute(true);
        block("sys_ram", 0x8C000000L, 0x20000, false, "main RAM below the program (boot ROM's work, vectors)");
        long end = prog.getEnd().getOffset() + 1;
        block("ram", end, 0x8E000000L - end, false, "main RAM after the program (bss, heap, stack); 32 MB on NAOMI");
        block("holly_sb", 0xA05F6800L, 0x1800, true, "Holly system bus registers (SB_*)");
        block("pvr_regs", 0xA05F8000L, 0x2000, true, "PowerVR2 CLX2 registers");
        block("aica_regs", 0xA0700000L, 0x8000, true, "AICA sound registers");
        block("aica_ram", 0xA0800000L, 0x800000, false, "AICA sound RAM (8 MB on NAOMI)");
        block("vram", 0xA5000000L, 0x1000000, false, "PowerVR2 video RAM");
        block("ta_fifo", 0x10000000L, 0x1000000, true, "Tile Accelerator FIFO (polygon/vertex input)");
        block("store_queue", 0xE0000000L, 0x4000000, true, "SH-4 store queues");
        block("p4_regs", 0xFF000000L, 0x1000000, true, "SH-4 control registers (CCN, BSC, DMAC, CPG, RTC, INTC, TMU, SCIF, UBC)");

        SymbolTable st = currentProgram.getSymbolTable();
        Listing lst = currentProgram.getListing();
        int f = 0, o = 0;
        if (args.length > 0) {
            for (String line : Files.readAllLines(Paths.get(args[0]))) {
                if (line.startsWith("#")) continue;
                String[] c = line.split("\t");
                if (c.length < 6) continue;
                long at = Long.parseLong(c[0], 16);
                String kind = c[2], name = c[3];
                if (!(kind.equals("func") || kind.equals("obj"))) continue;
                if (name.startsWith("_")) name = name.substring(1);
                Address ad = a(at);
                try {
                    st.createLabel(ad, name, SourceType.IMPORTED).setPrimary();
                    if (kind.equals("func")) {
                        new DisassembleCommand(ad, null, true).applyTo(currentProgram, monitor);
                        if (lst.getFunctionAt(ad) == null) createFunction(ad, name);
                        f++;
                    } else o++;
                    setPlateComment(ad, "SDK: " + c[4] + " (" + c[5] + ")");
                } catch (Exception e) { println("label " + name + " at " + c[0] + ": " + e); }
            }
        }
        Address entry = a(0x8C021000L);
        st.createLabel(entry, "start", SourceType.USER_DEFINED).setPrimary();
        st.addExternalEntryPoint(entry);
        new DisassembleCommand(entry, null, true).applyTo(currentProgram, monitor);
        if (lst.getFunctionAt(entry) == null) createFunction(entry, "start");
        println("IkSetup: " + f + " library routines, " + o + " library objects named");
    }
}
