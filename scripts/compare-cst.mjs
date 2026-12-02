#!/usr/bin/env node
// Compare the full concrete syntax trees (anonymous nodes, fields and ranges included) that two builds of this
// repository produce for every corpus input and highlight fixture.
//
//   node scripts/compare-cst.mjs <before-dir> <after-dir> [--inputs <file>...] [--tree-sitter <cli>]
//
// <before-dir> and <after-dir> are checkouts (git archive, worktree) holding xml/ and dtd/ with their src/.
// Inputs come from <after-dir>/test/corpus (:language(xml|dtd)) and <after-dir>/test/highlight; --inputs adds
// files (*.xml or *.dtd). Exit status 1 when any tree differs or any input fails to parse.
import { execFileSync } from "node:child_process";
import { mkdtempSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { basename, join, resolve } from "node:path";

const args = process.argv.slice(2);
let cli = "tree-sitter";
const extra = [];
const dirs = [];
for (let i = 0; i < args.length; i++) {
  if (args[i] === "--tree-sitter") cli = args[++i];
  else if (args[i] === "--inputs") while (i + 1 < args.length && !args[i + 1].startsWith("--")) extra.push(resolve(args[++i]));
  else dirs.push(resolve(args[i]));
}
if (dirs.length !== 2) {
  console.error("usage: compare-cst.mjs <before-dir> <after-dir> [--inputs <file>...] [--tree-sitter <cli>]");
  process.exit(2);
}
const [before, after] = dirs;
const tmp = mkdtempSync(join(tmpdir(), "compare-cst-"));

// Corpus entries: header (name, optional :attributes), input up to the divider; tolerant of a blank line before attributes.
const inputs = [];
const corpus = join(after, "test", "corpus");
for (const f of readdirSync(corpus).filter((n) => n.endsWith(".txt")).sort()) {
  const text = readFileSync(join(corpus, f), "utf8").replace(/\r\n/g, "\n");
  const re = /^={3,}\n([^\n]*)\n((?:\s*:[^\n]*\n)*)={3,}\n([\s\S]*?)\n-{3,}\n/gm;
  let m;
  while ((m = re.exec(text))) {
    const lang = /:language\((\w+)\)/.exec(m[2])?.[1] ?? "xml";
    inputs.push({ id: `${f}:${m[1]}`, lang, text: m[3].replace(/^\n+/, "").replace(/\n+$/, "") + "\n" });
  }
}
for (const f of readdirSync(join(after, "test", "highlight")))
  inputs.push({ id: `highlight/${f}`, lang: f.endsWith(".dtd") ? "dtd" : "xml", text: readFileSync(join(after, "test", "highlight", f), "utf8") });
for (const f of extra)
  inputs.push({ id: basename(f), lang: f.endsWith(".dtd") ? "dtd" : "xml", text: readFileSync(f, "utf8") });

const ansi = /\x1b\[[0-9;]*m/g;
const lib = (root, lang) => {
  const out = join(tmp, `${basename(root)}-${lang}-${Math.random().toString(36).slice(2)}.lib`);
  execFileSync(cli, ["build", "-o", out, join(root, lang)], { stdio: "pipe" });
  return out;
};
const libs = { before: { xml: lib(before, "xml"), dtd: lib(before, "dtd") }, after: { xml: lib(after, "xml"), dtd: lib(after, "dtd") } };
const parse = (which, input, file) => {
  const r = (() => {
    try {
      return { out: execFileSync(cli, ["parse", "--cst", "-l", libs[which][input.lang], "--lang-name", input.lang, file], { encoding: "utf8", stdio: "pipe" }) };
    } catch (e) {
      // Exit 1 is a syntax error in the input (the tree is still printed); anything else is a failure to parse.
      if (e.status === 1 && e.stdout) return { out: e.stdout };
      return { fail: String(e.stderr || e.message) };
    }
  })();
  return r.fail ?? r.out.replace(ansi, "").split("\n").filter((l) => !l.includes("\tParse:")).join("\n"); // drop the timing line
};

mkdirSync(join(tmp, "in"));
let same = 0, differ = 0, withError = 0;
inputs.forEach((input, i) => {
  const file = join(tmp, "in", `${i}.${input.lang}`);
  writeFileSync(file, input.text);
  const a = parse("before", input, file), b = parse("after", input, file);
  if (/\bERROR\b|\bMISSING\b/.test(b)) withError++;
  if (a === b) same++;
  else {
    differ++;
    console.log(`DIFFERENT ${input.id}\n--- before\n${a}\n--- after\n${b}`);
  }
});
rmSync(tmp, { recursive: true, force: true });
console.log(`${inputs.length} inputs, ${same} identical, ${differ} different (${withError} after-trees contain ERROR or MISSING)`);
process.exit(differ ? 1 : 0);
