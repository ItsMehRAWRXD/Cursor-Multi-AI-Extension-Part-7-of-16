#!/usr/bin/env node
/*
  async recursive walker
  - async, concurrent directory walking using fs.promises
  - safeStat to skip protected paths (Config.Msi etc.)
  - extension / size / mtime filters
  - reads preload filters from global PRELOAD if available (when run inside electron/browser preload)
  - HUD logging to console (skips, files, progress)

  Usage (CLI):
    node recursiveWalker.js <root> --ext js,html --maxSize 512 --maxAge 7d --concurrency 32

  Save path: cursor-multi-ai-extension/tools/recursiveWalker.js
*/

const fs = require('fs').promises;
const fsSync = require('fs');
const path = require('path');

/* ---------------------- HUD ---------------------- */
function hud(type, msg) {
  const t = new Date().toISOString();
  console.log(`[HUD][${type}] ${t} — ${msg}`);
}

/* -------------------- safeStat ------------------- */
function isProtected(p) {
  const low = p.replace(/\\/g, '/').toLowerCase();
  // common MSI temp/protected folders
  return low.includes('/config.msi') || /\\~\$.*$/i.test(p);
}

async function safeStat(p) {
  try {
    if (isProtected(p)) {
      if (globalThis.window) globalThis.window.walkerHUD?.incSkipped();
      return null;
    }
    const st = await fs.stat(p);
    return st;
  } catch (err) {
    if (err && (err.code === 'EPERM' || err.code === 'EACCES')) {
      hud('SKIP', `Access denied: ${p}`);
      return null;
    }
    // if ENOENT or other, bubble up
    throw err;
  }
}

/* -------------------- helpers ------------------- */
function parseArgs(argv) {
  const out = { root: argv[2] || 'D:\\', ext: null, maxSizeKB: Infinity, maxAgeDays: Infinity, concurrency: 32 };
  for (let i = 3; i < argv.length; i++) {
    const a = argv[i];
    if (a.startsWith('--ext')) out.ext = a.split('=')[1] || argv[++i];
    if (a.startsWith('--maxSize')) out.maxSizeKB = Number((a.split('=')[1] || argv[++i]) || Infinity);
    if (a.startsWith('--maxAge')) out.maxAgeDays = Number((a.split('=')[1] || argv[++i]) || Infinity);
    if (a.startsWith('--concurrency')) out.concurrency = Number((a.split('=')[1] || argv[++i]) || 32);
  }
  if (out.ext) out.ext = out.ext.split(',').map(s => s.trim().toLowerCase()).filter(Boolean);
  return out;
}

function fileMatchesFilters(filePath, stats, filters) {
  if (!stats) return false;
  if (filters.ext && filters.ext.length) {
    const e = path.extname(filePath).replace(/^\./, '').toLowerCase();
    if (!filters.ext.includes(e)) return false;
  }
  const sizeKB = Math.round(stats.size / 1024);
  if (Number.isFinite(filters.maxSizeKB) && sizeKB > filters.maxSizeKB) {
    if (globalThis.window) globalThis.window.walkerHUD?.incSkipped();
    return false;
  }
  if (Number.isFinite(filters.maxAgeDays)) {
    const ageMs = Date.now() - stats.mtimeMs;
    const ageDays = ageMs / (1000 * 60 * 60 * 24);
    if (ageDays > filters.maxAgeDays) {
      if (globalThis.window) globalThis.window.walkerHUD?.incSkipped();
      return false;
    }
  }
  return true;
}

/* -------------------- walker -------------------- */
async function walk(root, options = {}) {
  const concurrency = options.concurrency || 32;
  const queue = [root];
  const results = [];

  hud('START', `Walking root: ${root}`);

  // simple worker pool processing directories from queue
  async function worker() {
    while (true) {
      const dir = queue.shift();
      if (!dir) return;
      let entries;
      try {
        entries = await fs.readdir(dir);
      } catch (err) {
        hud('ERROR', `Failed read dir ${dir}: ${err.message}`);
        continue;
      }

      await Promise.all(entries.map(async (name) => {
        const full = path.join(dir, name);
        let st;
        try {
          st = await safeStat(full);
        } catch (err) {
          hud('ERROR', `stat failed ${full}: ${err.message}`);
          return;
        }
        if (!st) return;
        if (st.isDirectory()) {
          queue.push(full);
          return;
        }
        if (fileMatchesFilters(full, st, options)) {
          results.push(full);
          if (globalThis.window) globalThis.window.walkerHUD?.incFiles();
        }
      }));
    }
  }

  const workers = Array.from({ length: concurrency }, () => worker());
  await Promise.all(workers);

  hud('DONE', `Total files found: ${results.length}`);
  return results;
}

/* -------------------- PRELOAD integration -------------------- */
function getPreloadFilters() {
  try {
    if (typeof window !== 'undefined' && window.__PRELOAD__ && window.__PRELOAD__.walkerFilter) return window.__PRELOAD__.walkerFilter;
  } catch (e) { /* ignore */ }
  return null;
}

/* -------------------- CLI bootstrap -------------------- */
if (require.main === module) {
  (async () => {
    const argv = parseArgs(process.argv);
    const preload = getPreloadFilters();
    const opts = {
      ext: preload?.ext || argv.ext,
      maxSizeKB: preload?.maxSizeKB ?? argv.maxSizeKB,
      maxAgeDays: preload?.maxAgeDays ?? argv.maxAgeDays,
      concurrency: argv.concurrency
    };
    try {
      const found = await walk(argv.root, opts);
      // print results as newline-separated for easy piping
      for (const f of found) console.log(f);

      // compression ratio and persistence (if running in browser/electron)
      try {
        const compressed = new TextEncoder().encode(JSON.stringify(found)).length;
        const original   = found.join('\n').length || 1;
        const ratio      = compressed / original;
        if (globalThis.window) {
          globalThis.window.walkerHUD?.setCompress(ratio);
          globalThis.window.__PRELOAD__ = globalThis.window.__PRELOAD__ || {};
          globalThis.window.__PRELOAD__.files = found;
          globalThis.window.__PRELOAD__.walkerStats = { total: found.length, ratio };
          if (globalThis.window.__PRELOAD__?.persistWalker) {
            // persist using walkerPersist if available
            if (globalThis.window.walkerPersist && globalThis.window.walkerPersist.saveWalker) {
              await globalThis.window.walkerPersist.saveWalker(found, { ratio });
              hud('PERSIST', 'Walker results saved to IndexedDB');
            }
          }
        }
      } catch (e) { /* ignore */ }

      process.exit(0);
    } catch (err) {
      hud('ERROR', `Walker failed: ${err.message}`);
      process.exit(2);
    }
  })();
}

module.exports = { walk };


