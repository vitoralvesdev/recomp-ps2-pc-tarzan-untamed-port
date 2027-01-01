import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Reference;
public class XrefAddr extends GhidraScript {
    // Lista quem referencia cada endereco (hex) passado como argumento.
    public void run() throws Exception {
        for (String a : getScriptArgs()) {
            println("=== " + a);
            for (Reference r : getReferencesTo(toAddr(Long.parseLong(a, 16)))) {
                Function f = getFunctionContaining(r.getFromAddress());
                println("  " + r.getFromAddress() + " " + r.getReferenceType() + " " + (f == null ? "?" : f.getName() + " " + f.getEntryPoint()));
            }
        }
    }
}
