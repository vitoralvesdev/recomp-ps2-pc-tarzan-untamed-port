import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.Symbol;
public class Xref extends GhidraScript {
    // Lista quem referencia cada simbolo (dado ou funcao) passado por nome.
    public void run() throws Exception {
        for (String name : getScriptArgs()) {
            for (Symbol s : currentProgram.getSymbolTable().getSymbols(name)) {
                println("=== " + name + " " + s.getAddress());
                for (Reference r : getReferencesTo(s.getAddress())) {
                    Function f = getFunctionContaining(r.getFromAddress());
                    println("  " + r.getFromAddress() + " " + r.getReferenceType() + " " + (f == null ? "?" : f.getName() + " " + f.getEntryPoint()));
                }
            }
        }
    }
}
