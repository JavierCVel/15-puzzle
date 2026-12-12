/* 3D 15 Puzzle — C++ WebAssembly Solver Web Worker
 * Runs non-blocking optimal/reduction solvers off the main UI thread.
 */
'use strict';

let wasmPromise = null;

async function loadWasm() {
  if (!wasmPromise) {
    wasmPromise = (async () => {
      const wasmUrl = new URL('./solver.wasm', self.location.href);
      let mod;
      try {
        const resp = await fetch(wasmUrl);
        if (!resp.ok) throw new Error(`HTTP ${resp.status}`);
        if (typeof WebAssembly.instantiateStreaming === 'function') {
          try {
            mod = await WebAssembly.instantiateStreaming(resp.clone());
          } catch (_) {
            const buf = await resp.arrayBuffer();
            mod = await WebAssembly.instantiate(buf);
          }
        } else {
          const buf = await resp.arrayBuffer();
          mod = await WebAssembly.instantiate(buf);
        }
      } catch (err) {
        wasmPromise = null;
        throw err;
      }

      const ex = mod.instance.exports;
      return {
        ex,
        inPtr: ex.solver_get_input_ptr(),
        outPtr: ex.solver_get_output_ptr(),
        metaPtr: ex.solver_get_meta_ptr(),
        version: ex.solver_version()
      };
    })();
  }
  return wasmPromise;
}

self.onmessage = async (event) => {
  const msg = event.data || {};
  const { id, type } = msg;

  try {
    const w = await loadWasm();
    const { ex, inPtr, outPtr, metaPtr } = w;

    if (type === 'warmup') {
      const t0 = performance.now();
      if (msg.puzzle === '3x3') {
        ex.solver_warmup_3x3();
      }
      self.postMessage({
        id,
        ok: true,
        type: 'warmup',
        elapsedMs: +(performance.now() - t0).toFixed(2),
        version: w.version
      });
      return;
    }

    if (type === 'solve2d' || type === 'solve3d') {
      const n = msg.n | 0;
      const board = msg.board;
      const metricInt = (msg.metric === 'mtm' || msg.metric === 1) ? 1 : 0;
      const expectedLen = type === 'solve3d' ? (n * n * n) : (n * n);

      if (!board || board.length !== expectedLen) {
        self.postMessage({ id, ok: false, error: 'INVALID_BOARD_LENGTH' });
        return;
      }

      const inBuf = new Uint8Array(ex.memory.buffer, inPtr, expectedLen);
      for (let i = 0; i < expectedLen; i++) {
        inBuf[i] = board[i] & 0xFF;
      }

      const t0 = performance.now();
      const rc = type === 'solve3d'
        ? ex.solver_solve_3d(n, metricInt)
        : ex.solver_solve_2d(n, metricInt);
      const elapsedMs = +(performance.now() - t0).toFixed(3);

      const meta = new Int32Array(ex.memory.buffer, metaPtr, 8);
      const status = meta[0];
      if (status !== 0 || rc < 0) {
        self.postMessage({
          id,
          ok: false,
          status,
          error: status === -2 ? 'UNSUPPORTED_PUZZLE' : 'UNSOLVABLE_OR_INVALID'
        });
        return;
      }

      const numInputs = meta[1];
      const outView = new Uint16Array(ex.memory.buffer, outPtr, numInputs);
      const inputs = Array.from(outView);

      self.postMessage({
        id,
        ok: true,
        engine: 'cpp-wasm',
        metric: metricInt === 1 ? 'mtm' : 'stm',
        inputs,
        totalStm: meta[2],
        optimalStm: meta[3],
        optimalMtm: meta[4],
        nodes: meta[5],
        elapsedMs
      });
      return;
    }

    self.postMessage({ id, ok: false, error: 'UNKNOWN_COMMAND' });
  } catch (err) {
    self.postMessage({
      id,
      ok: false,
      error: err && err.message ? err.message : String(err)
    });
  }
};
