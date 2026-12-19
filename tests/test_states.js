const test = require('node:test');
const assert = require('node:assert');
const { MUSE, MAX_RETRIES, create, step } = require('../simulator/machine.js');

const run = (events) => events.reduce((m, [ev, now, v]) => step(m, ev, now, v), create());

test('turno de voz completo', () => {
  let m = run([['connect', 0], ['press', 1], ['release', 2]]);
  assert.equal(m.s, 'thinking');
  m = step(m, 'muse', 3, MUSE.responding);
  assert.equal(m.s, 'speaking');
  m = step(m, 'muse', 4, MUSE.done);
  assert.equal(step(m, 'tick', 2000).s, 'idle');
});

test('toque não cancela tarefa; cancelar é explícito', () => {
  const m = run([['connect', 0], ['making', 1], ['tap', 2], ['press', 3]]);
  assert.equal(m.s, 'making');
  assert.equal(step(m, 'cancel', 4).s, 'idle');
});

test('offline nunca finge disponibilidade', () => {
  const m = run([['press', 1], ['muse', 2, MUSE.thinking], ['making', 3], ['notify', 4], ['tap', 5]]);
  assert.equal(m.s, 'disconnected');
});

test('reconexão é limitada', () => {
  let m = create();
  for (let t = 0; t < 1e6; t += 1000) m = step(m, 'tick', t);
  assert.equal(m.attempts, MAX_RETRIES);
});

test('notificação não interrompe e aparece depois', () => {
  let m = run([['connect', 0], ['press', 1], ['release', 2], ['notify', 3]]);
  assert.equal(m.s, 'thinking');
  m = step(step(m, 'muse', 4, MUSE.idle), 'tick', 5);
  assert.equal(m.s, 'notification');
});

test('timeouts: 120 s volta ao repouso, 30 s dorme', () => {
  const m = run([['connect', 0], ['press', 0], ['release', 0], ['tick', 120000]]);
  assert.equal(m.s, 'idle');
  assert.equal(step(m, 'tick', 150000).s, 'sleeping');
});

test('vetores compartilhados com o firmware em C', () => {
  const lines = require('node:fs').readFileSync(__dirname + '/vectors.txt', 'utf8').split('\n');
  let m = create();
  for (const l of lines) {
    if (l.startsWith('case')) { m = create(); continue; }
    if (!l || l.startsWith('#')) continue;
    const [ev, now, value, expected] = l.trim().split(/\s+/);
    m = step(m, ev, Number(now), Number(value));
    assert.equal(m.s, expected, l);
  }
});
