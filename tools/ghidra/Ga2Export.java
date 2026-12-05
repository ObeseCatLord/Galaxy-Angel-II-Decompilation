// Ga2Export: decompile functions of a Ghidra program to C text files grouped by a plan.
//
// Usage (headless postScript, program opened read-only):
//   Ga2Export.java <plan.tsv> <outdir> <threads> <timeout_seconds> <index.tsv>
//
// plan.tsv columns (tab separated, '#' lines ignored, \n in the header is the two characters backslash n):
//   addr(hex)  relpath  export(0/1)  header
// Functions are written in plan order; consecutive rows with the same relpath go into one file
// <outdir>/<relpath>. Each function is preceded by the plan's header text and a marker line
//   //@@FUNC <addr8> 
// A function that cannot be decompiled still gets header + a "//@@FAIL <reason>" line.
// index.tsv: addr, relpath, status (ok|fail|skip), reason, c_lines, bytes, millis.
// Decompilation runs on <threads> worker threads, one DecompInterface each. Read-only on the program.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.util.task.TaskMonitor;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;

public class Ga2Export extends GhidraScript {
  static class Row { String addr, rel, header; boolean export; String status = "skip", reason = "", text = ""; int lines, millis; }

  @Override
  public void run() throws Exception {
    String[] a = getScriptArgs();
    if (a.length < 5) { printerr("usage: Ga2Export.java plan.tsv outdir threads timeout index.tsv"); return; }
    final int threads = Integer.parseInt(a[2]);
    final int timeout = Integer.parseInt(a[3]);
    List<Row> rows = new ArrayList<>();
    try (BufferedReader in = new BufferedReader(new FileReader(a[0]))) {
      String line;
      while ((line = in.readLine()) != null) {
        if (line.isEmpty() || line.startsWith("#")) continue;
        String[] f = line.split("\t", 4);
        if (f.length < 4) continue;
        Row r = new Row();
        r.addr = f[0]; r.rel = f[1]; r.export = f[2].equals("1"); r.header = f[3].replace("\\n", "\n");
        rows.add(r);
      }
    }
    final FunctionManager fm = currentProgram.getFunctionManager();
    final long t0 = System.currentTimeMillis();
    ExecutorService pool = Executors.newFixedThreadPool(threads);
    final ThreadLocal<DecompInterface> tl = new ThreadLocal<>();
    final List<DecompInterface> all = Collections.synchronizedList(new ArrayList<>());
    final AtomicInteger done = new AtomicInteger();
    List<Future<?>> futs = new ArrayList<>();
    int todo = 0;
    for (final Row r : rows) {
      if (!r.export) continue;
      todo++;
      futs.add(pool.submit(() -> {
        long s = System.currentTimeMillis();
        try {
          DecompInterface d = tl.get();
          if (d == null) {
            d = new DecompInterface();
            d.setSimplificationStyle("decompile");
            if (!d.openProgram(currentProgram)) { r.status = "fail"; r.reason = "decompiler-open: " + d.getLastMessage(); return; }
            tl.set(d);
            all.add(d);
          }
          Function fn = fm.getFunctionAt(toAddr(Long.parseLong(r.addr, 16)));
          if (fn == null) { r.status = "fail"; r.reason = "no-function"; return; }
          DecompileResults res = d.decompileFunction(fn, timeout, TaskMonitor.DUMMY);
          if (res == null) { r.status = "fail"; r.reason = "null-result"; }
          else if (res.isTimedOut()) { r.status = "fail"; r.reason = "timeout"; }
          else if (res.failedToStart()) { r.status = "fail"; r.reason = "decompiler-failed-to-start"; }
          else if (!res.decompileCompleted() || res.getDecompiledFunction() == null) {
            r.status = "fail";
            String m = res.getErrorMessage();
            r.reason = "error: " + (m == null ? "unknown" : m.replace('\n', ' ').replace('\t', ' '));
            if (r.reason.length() > 200) r.reason = r.reason.substring(0, 200);
          } else {
            r.text = res.getDecompiledFunction().getC();
            // the plate comment set by Ga2Apply duplicates the plan header: drop it from the text
            r.text = r.text.replaceFirst("(?s)/\\* ga2 .*?\\*/[ \t]*\n\\s*", "");
            r.status = "ok";
            r.lines = r.text.isEmpty() ? 0 : r.text.split("\n", -1).length;
          }
        } catch (Throwable t) {
          r.status = "fail";
          r.reason = "exception: " + t.getClass().getSimpleName() + " " + String.valueOf(t.getMessage()).replace('\n', ' ');
        } finally {
          r.millis = (int) (System.currentTimeMillis() - s);
          int n = done.incrementAndGet();
          if (n % 250 == 0) println("Ga2Export: " + n + " decompiled, " + (System.currentTimeMillis() - t0) / 1000 + " s");
        }
      }));
    }
    println("Ga2Export: " + todo + " functions to decompile on " + threads + " threads");
    for (Future<?> f : futs) f.get();
    pool.shutdown();
    for (DecompInterface d : all) d.dispose();

    // write files in plan order
    File out = new File(a[1]);
    long bytesTotal = 0;
    String curRel = null;
    Writer w = null;
    try (PrintWriter idx = new PrintWriter(new FileWriter(a[4]))) {
      idx.println("addr\trelpath\tstatus\treason\tc_lines\tbytes\tmillis");
      for (Row r : rows) {
        if (!r.export) continue;
        if (!r.rel.equals(curRel)) {
          if (w != null) w.close();
          File f = new File(out, r.rel);
          f.getParentFile().mkdirs();
          w = new OutputStreamWriter(new FileOutputStream(f), StandardCharsets.UTF_8);
          curRel = r.rel;
        }
        StringBuilder sb = new StringBuilder();
        sb.append(r.header).append("\n//@@FUNC ").append(String.format("%08x", Long.parseLong(r.addr, 16))).append("\n");
        if (r.status.equals("ok")) sb.append(r.text);
        else sb.append("//@@FAIL ").append(r.reason).append("\n");
        sb.append("\n");
        String s = sb.toString();
        w.write(s);
        int b = s.getBytes(StandardCharsets.UTF_8).length;
        bytesTotal += b;
        idx.println(r.addr + "\t" + r.rel + "\t" + r.status + "\t" + r.reason + "\t" + r.lines + "\t" + b + "\t" + r.millis);
      }
      if (w != null) w.close();
    }
    int ok = 0, fail = 0;
    for (Row r : rows) { if (!r.export) continue; if (r.status.equals("ok")) ok++; else fail++; }
    println("Ga2Export summary: planned=" + todo + " ok=" + ok + " fail=" + fail + " bytes=" + bytesTotal
        + " seconds=" + (System.currentTimeMillis() - t0) / 1000);
  }
}
