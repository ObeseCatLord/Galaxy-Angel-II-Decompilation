// Ga2Apply: apply T1/T2 knowledge to a WORKING COPY of a Ghidra project.
//
// Usage (headless postScript): Ga2Apply.java <apply.tsv> <report.tsv>
//
// apply.tsv columns (tab separated, '#' lines ignored, \n inside comments is the two characters backslash n):
//   addr(hex)  name  comment
// where name is the wanted function name; "A::B::leaf" puts the function in namespace A::B.
// A blank name keeps the existing name (comment only).
//
// What it does, per row:
//   1. makes sure a function starts at addr (disassemble + create when missing);
//   2. sets name / namespace (user defined); a name already used in the same namespace gets a
//      "__<addr>" suffix, so every row keeps a unique name;
//   3. sets the function comment (shown as plate comment).
// report.tsv: one line per row that was not plain success: addr, action, detail.
// It never reads or writes anything outside the open program and the two named files.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;

public class Ga2Apply extends GhidraScript {
  private String unesc(String s) { return s.replace("\\n", "\n").replace("\\t", "\t"); }

  @Override
  public void run() throws Exception {
    String[] a = getScriptArgs();
    if (a.length < 2) { printerr("usage: Ga2Apply.java apply.tsv report.tsv"); return; }
    FunctionManager fm = currentProgram.getFunctionManager();
    SymbolTable st = currentProgram.getSymbolTable();
    Namespace global = currentProgram.getGlobalNamespace();
    long t0 = System.currentTimeMillis();
    int created = 0, existed = 0, createFail = 0, renamed = 0, nameFail = 0, dupSuffix = 0, commented = 0, inside = 0;
    try (PrintWriter rep = new PrintWriter(new FileWriter(a[1]));
         BufferedReader in = new BufferedReader(new FileReader(a[0]))) {
      String line;
      int n = 0;
      while ((line = in.readLine()) != null) {
        if (line.isEmpty() || line.startsWith("#")) continue;
        String[] f = line.split("\t", -1);
        if (f.length < 3) continue;
        n++;
        Address ad = toAddr(Long.parseLong(f[0], 16));
        String want = f[1];
        String cmt = unesc(f[2]);
        Function fn = fm.getFunctionAt(ad);
        if (fn == null) {
          Function cont = fm.getFunctionContaining(ad);
          if (cont != null) {
            // T1 splits where Ghidra has one function: record, do not tear the container apart.
            inside++;
            rep.println(f[0] + "\tinside-function\t" + cont.getEntryPoint());
            // fall through: still try to make a function (Ghidra refuses if the body overlaps)
          }
          try {
            if (getInstructionAt(ad) == null) disassemble(ad);
            fn = createFunction(ad, null);
          } catch (Exception e) {
            fn = null;
            rep.println(f[0] + "\tcreate-exception\t" + e.getMessage());
          }
          if (fn == null) {
            createFail++;
            rep.println(f[0] + "\tcreate-failed\t");
            continue;
          }
          created++;
        } else {
          existed++;
        }
        if (!want.isEmpty()) {
          try {
            String leaf = want;
            Namespace ns = global;
            int cut = lastScope(want);
            if (cut >= 0) {
              leaf = want.substring(cut + 2);
              for (String part : splitScope(want.substring(0, cut))) {
                Namespace ex = st.getNamespace(part, ns);
                ns = (ex != null) ? ex : st.createNameSpace(ns, part, SourceType.USER_DEFINED);
              }
            }
            if (!fn.getParentNamespace().equals(ns)) fn.setParentNamespace(ns);
            if (!fn.getName().equals(leaf) || fn.getSymbol().getSource() == SourceType.DEFAULT) {
              try {
                fn.setName(leaf, SourceType.USER_DEFINED);
              } catch (ghidra.util.exception.DuplicateNameException dn) {
                fn.setName(leaf + "__" + f[0], SourceType.USER_DEFINED);
                dupSuffix++;
                rep.println(f[0] + "\tname-duplicate-suffixed\t" + leaf);
              }
              renamed++;
            }
          } catch (Exception e) {
            nameFail++;
            rep.println(f[0] + "\tname-failed\t" + want + " : " + e.getMessage());
          }
        }
        if (!cmt.isEmpty()) {
          fn.setComment(cmt);
          commented++;
        }
        if (n % 1000 == 0) println("Ga2Apply: " + n + " rows, " + (System.currentTimeMillis() - t0) / 1000 + " s");
      }
    }
    println("Ga2Apply summary: created=" + created + " existed=" + existed + " createFail=" + createFail
        + " insideExisting=" + inside + " renamed=" + renamed + " nameFail=" + nameFail
        + " dupSuffix=" + dupSuffix + " commented=" + commented + " functions=" + fm.getFunctionCount()
        + " seconds=" + (System.currentTimeMillis() - t0) / 1000);
  }

  // index of the last "::" that is not inside <...> template arguments, or -1
  private int lastScope(String s) {
    int depth = 0, last = -1;
    for (int i = 0; i < s.length() - 1; i++) {
      char c = s.charAt(i);
      if (c == '<') depth++;
      else if (c == '>') depth--;
      else if (depth == 0 && c == ':' && s.charAt(i + 1) == ':') { last = i; i++; }
    }
    return last;
  }

  private List<String> splitScope(String s) {
    List<String> out = new ArrayList<>();
    int depth = 0, start = 0;
    for (int i = 0; i < s.length(); i++) {
      char c = s.charAt(i);
      if (c == '<') depth++;
      else if (c == '>') depth--;
      else if (depth == 0 && c == ':' && i + 1 < s.length() && s.charAt(i + 1) == ':') {
        out.add(s.substring(start, i));
        start = i + 2;
        i++;
      }
    }
    out.add(s.substring(start));
    return out;
  }
}
