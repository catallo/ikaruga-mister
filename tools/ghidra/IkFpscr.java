// IkFpscr.java - assume FPSCR.SZ = 0 and FPSCR.PR = 0 (fmov moves 4 bytes; single precision) over the code,
// as the compiler leaves them; routines that switch them (Ninja2's matrix code, with fschg) can be given
// their own range later. Without it, the decompiler writes both ways of every fmov (in_FPSCR_SZ).
// args: START END (hex)
//@category Ikaruga
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.lang.*;
import ghidra.program.model.listing.*;
import java.math.BigInteger;

public class IkFpscr extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        AddressSpace sp = currentProgram.getAddressFactory().getDefaultAddressSpace();
        Address s = sp.getAddress(Long.parseLong(a[0], 16)), e = sp.getAddress(Long.parseLong(a[1], 16));
        ProgramContext pc = currentProgram.getProgramContext();
        for (String r : new String[] {"FPSCR_SZ", "FPSCR_PR"}) {
            Register reg = currentProgram.getRegister(r);
            pc.setValue(reg, s, e, BigInteger.ZERO);
        }
        println("IkFpscr: FPSCR_SZ = FPSCR_PR = 0 assumed over " + s + "-" + e);
    }
}
