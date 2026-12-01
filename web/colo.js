// Loads colo.wasm (the C++ core) and exposes its answers as parsed JSON.
// Runs inside a Web Worker of the page; see page_template.html.

// The few WASI calls the C++ runtime links against. The core never reads
// files or the environment, so they report "nothing there".
function wasiImports(memory) {
  const view = () => new DataView(memory().buffer);
  const NOT_SUPPORTED = 52;  // WASI errno ENOSYS
  return {
    environ_sizes_get: (count, size) => { view().setUint32(count, 0, true); view().setUint32(size, 0, true); return 0; },
    environ_get: () => 0,
    fd_close: () => 0,
    fd_seek: () => NOT_SUPPORTED,
    fd_write: (fd, iovs, iovCount, written) => {
      let total = 0;
      for (let i = 0; i < iovCount; i++) total += view().getUint32(iovs + 8 * i + 4, true);
      view().setUint32(written, total, true);
      return 0;
    },
    proc_exit: code => { throw new Error('the core stopped with code ' + code); },
  };
}

async function createColo(wasmBytes) {
  let memory = null;
  const { instance } = await WebAssembly.instantiate(wasmBytes,
    { wasi_snapshot_preview1: wasiImports(() => memory) });
  const core = instance.exports;
  memory = core.memory;
  core._initialize();

  const encoder = new TextEncoder(), decoder = new TextDecoder();
  const withText = (text, use) => {
    const bytes = encoder.encode(text);
    const ptr = core.allocate(bytes.length);
    new Uint8Array(memory.buffer, ptr, bytes.length).set(bytes);
    try { return use(ptr); } finally { core.release(ptr); }
  };
  const readJson = ptr => {
    const heap = new Uint8Array(memory.buffer);
    let end = ptr;
    while (heap[end] !== 0) end++;
    return JSON.parse(decoder.decode(heap.subarray(ptr, end)));
  };
  const slots = pattern => [pattern[0] ?? -1, pattern[1] ?? -1, pattern[2] ?? -1];

  return {
    load(venues, snapshots, featureCount, distance, samplePerFeature, delta) {
      return withText(venues, v => withText(snapshots, s =>
        core.load(v, s, featureCount, distance, samplePerFeature, delta)));
    },
    instances: (t, pattern) => readJson(core.instances(t, ...slots(pattern))),
    pattern: (t, pattern) => readJson(core.pattern(t, ...slots(pattern))),
    topPatterns: (t, feature, count) => readJson(core.top_patterns(t, feature, count)),
    openPlace: (t, pattern, feature, x, y, utility) =>
      readJson(core.open_place(t, ...slots(pattern), feature, x, y, utility)),
    gainMap: (t, pattern, feature, utility, spacing) =>
      readJson(core.gain_map(t, ...slots(pattern), feature, utility, spacing)),
    change: (t, pattern, topCount) => readJson(core.change(t, ...slots(pattern), topCount)),
  };
}

if (typeof module !== 'undefined') module.exports = { createColo };
