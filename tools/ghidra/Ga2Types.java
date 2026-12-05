// Ga2Types: class structures and vtable data types in a WORKING COPY of a Ghidra project.
//
// Usage (headless postScript): Ga2Types.java <types.tsv> <report.tsv>
//
// types.tsv columns (tab separated, '#' lines ignored):
//   dtname  display  base_dtname_or_dash  vptr_hex_or_dash  nslots  comment
// For every row:
//   struct <dtname>        { <base> base;  |  <dtname>_vtbl *vptr; }     (field layout beyond that is unknown)
//   struct <dtname>_vtbl   { VtEnt tinfo; VtEnt vfn_1; ... VtEnt vfn_<nslots>; }  (only when vptr given)
//   VtEnt                  { short delta; short index; void *pfn; }        (old g++ vtable entry, 8 bytes)
// and the vtable struct is applied to the program at vptr (the tinfo entry; slots follow), with a label
// "vtbl_<dtname>", after checking that the entry's pfn word points at a function.
// Parameter and member types of methods are NOT set (they are not known); only the layout facts T2 proved.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;

public class Ga2Types extends GhidraScript {
  @Override
  public void run() throws Exception {
    String[] a = getScriptArgs();
    if (a.length < 2) { printerr("usage: Ga2Types.java types.tsv report.tsv"); return; }
    DataTypeManager dtm = currentProgram.getDataTypeManager();
    CategoryPath cat = new CategoryPath("/ga2");
    List<String[]> rows = new ArrayList<>();
    try (BufferedReader in = new BufferedReader(new FileReader(a[0]))) {
      String line;
      while ((line = in.readLine()) != null) {
        if (line.isEmpty() || line.startsWith("#")) continue;
        String[] f = line.split("\t", -1);
        if (f.length >= 6) rows.add(f);
      }
    }
    StructureDataType ve = new StructureDataType(cat, "VtEnt", 0);
    ve.add(ShortDataType.dataType, "delta", "this adjustment for the entry");
    ve.add(ShortDataType.dataType, "index", null);
    ve.add(PointerDataType.dataType, "pfn", "function (or __tf type_info builder in the tinfo entry)");
    DataType veDt = dtm.resolve(ve, DataTypeConflictHandler.REPLACE_HANDLER);

    // pass 1: empty shells, so references resolve in any order
    Map<String, Structure> cls = new LinkedHashMap<>(), vt = new HashMap<>();
    for (String[] f : rows) {
      Structure s = (Structure) dtm.resolve(new StructureDataType(cat, f[0], 0), DataTypeConflictHandler.REPLACE_HANDLER);
      cls.put(f[0], s);
      if (!f[3].equals("-"))
        vt.put(f[0], (Structure) dtm.resolve(new StructureDataType(cat, f[0] + "_vtbl", 0), DataTypeConflictHandler.REPLACE_HANDLER));
    }
    int nClass = 0, nVt = 0, applied = 0, skipped = 0;
    try (PrintWriter rep = new PrintWriter(new FileWriter(a[1]))) {
      // pass 2: fields
      for (String[] f : rows) {
        Structure s = cls.get(f[0]);
        Structure v = vt.get(f[0]);
        s.setDescription(f[1] + " : " + f[5]);
        int n = Integer.parseInt(f[4]);
        if (v != null) {
          v.add(veDt, "tinfo", "type_info entry; pfn = __tf<name>");
          for (int k = 1; k <= n; k++) v.add(veDt, "vfn_" + k, null);
          v.setDescription("vtable of " + f[1] + ", " + n + " virtual slots (old g++ layout)");
          nVt++;
        }
        Structure base = f[2].equals("-") ? null : cls.get(f[2]);
        if (base != null) s.add(base, "base", "primary base class " + f[2]);
        else if (v != null) s.add(new PointerDataType(v), "vptr", null);
        nClass++;
      }
      // pass 3: apply vtables to memory
      Listing listing = currentProgram.getListing();
      FunctionManager fm = currentProgram.getFunctionManager();
      SymbolTable st = currentProgram.getSymbolTable();
      for (String[] f : rows) {
        Structure v = vt.get(f[0]);
        if (v == null) continue;
        Address ad = toAddr(Long.parseLong(f[3], 16));
        try {
          long pfn = currentProgram.getMemory().getInt(ad.add(4)) & 0xffffffffL;
          Function tf = fm.getFunctionAt(toAddr(pfn));
          if (tf == null) { skipped++; rep.println(f[0] + "\tskip-no-tinfo-function\t" + ad); continue; }
          int len = v.getLength();
          listing.clearCodeUnits(ad, ad.add(len - 1), false);
          listing.createData(ad, v);
          st.createLabel(ad, "vtbl_" + f[0], SourceType.USER_DEFINED);
          applied++;
        } catch (Exception e) {
          skipped++;
          rep.println(f[0] + "\tskip-exception\t" + ad + " " + e.getMessage());
        }
      }
    }
    println("Ga2Types summary: classes=" + nClass + " vtable structs=" + nVt + " applied=" + applied + " skipped=" + skipped);
  }
}
