// Máquina de estados do CEZBYTE CHARM. Pura (sem DOM), para depois ser portada para C.
// Valores de assistant_state: muse-gadget-sdk protocols/mgcommands.h (commit 702544c).
(function (root) {
  const MUSE = { idle: 0, thinking: 2, responding: 3, done: 4, error: 5 };
  const BUSY = ['listening', 'thinking', 'making', 'speaking'];
  // WhatsApp: nada é enviado sem 'wa_send' na tela de confirmação.
  const WA_FLOW = ['wa_talk', 'wa_rec', 'wa_transcribing', 'wa_confirm', 'wa_sending', 'wa_qr'];
  const MENU = ['settings', 'about'];
  const TIMEOUT = { settings: 30000, about: 30000, wa: 30000, wa_talk: 60000, wa_rec: 60000, wa_transcribing: 60000, wa_confirm: 60000,
    wa_sending: 30000, wa_qr: 120000, wake: 1500, done: 1200, notification: 5000, idle: 30000, thinking: 120000, speaking: 120000 };
  const MAX_RETRIES = 6;
  const retryDelay = (n) => Math.min(1000 * 2 ** n, 60000);

  const create = () => ({ s: 'disconnected', since: 0, connected: false, attempts: 0, pending: false, touch: 0, touchAt: 0, touchY: 0, touchX: 0,
    brightness: 4, volume: 3, dnd: false });
  const HOLD_MS = 300;

  function step(m, ev, now, value) {
    const go = (s, extra) => ({ ...m, s, since: now, ...extra });
    const busy = BUSY.includes(m.s) || WA_FLOW.includes(m.s) || MENU.includes(m.s);
    const home = () => go(m.connected ? 'idle' : 'disconnected');
    if (m.s === 'reboot') return m; // o porte reinicia o relógio
    if (['muse', 'making', 'press'].includes(ev) && MENU.includes(m.s)) return m;
    // Muse só na tela inicial: nada dele acontece dentro do WhatsApp.
    if (['muse', 'making', 'press'].includes(ev) && (m.s === 'wa' || WA_FLOW.includes(m.s))) return m;
    switch (ev) {
      // Entradas físicas: toque (value = altura em %) e botão lateral que gira e afunda.
      case 'down': return { ...m, touch: 1, touchAt: now, touchX: Math.floor(value / 1000), touchY: value % 1000 };
      case 'up': {
        const t = { ...m, touch: 0 };
        if (m.touch === 2) return step(t, 'release', now);
        if (m.touch !== 1) return t;
        if (m.s === 'settings') { // bateria, brilho, volume, não perturbe | reiniciar, sobre
          const y = m.touchY, d = m.touchX >= 73 ? 1 : m.touchX >= 45 ? -1 : 0;
          if (y >= 84) return { ...t, s: 'about', since: now };
          if (y >= 68) return { ...t, s: 'reboot', since: now };
          const n = { ...t, since: now };
          if (y >= 17 && y < 33) n.brightness = Math.min(5, Math.max(1, m.brightness + d));
          if (y >= 33 && y < 49) n.volume = Math.min(5, Math.max(0, m.volume + d));
          if (y >= 49 && y < 66) { n.dnd = !m.dnd; if (n.dnd) n.pending = false; }
          return n;
        }
        if (m.s === 'about') return { ...t, s: 'settings', since: now };
        return step(t, m.s === 'wa_confirm' && m.touchY >= 75 ? 'wa_send' : 'tap', now);
      }
      case 'crown':
        if (m.s === 'sleeping') return step(m, 'tap', now);
        if (MENU.includes(m.s)) return home();
        if (m.s === 'idle' || m.s === 'wake') return go('sleeping');
        if (busy || m.s === 'wa') return go('idle');
        return m.s === 'disconnected' ? m : go('idle');
      case 'turn':
        // value < 0: giro contrário, abre Configurações (também sem conexão)
        if (value < 0) return ['idle', 'wake', 'done', 'notification', 'disconnected'].includes(m.s) ? go('settings') : m;
        return ['idle', 'wake', 'done', 'notification'].includes(m.s) ? step(m, 'wa', now) : m;
      case 'connect': return go('idle', { connected: true, attempts: 0 });
      case 'disconnect': return go('disconnected', { connected: false, attempts: 0, touch: 0, pending: false });
      case 'retry': return m.connected ? (m.s === 'error' ? go('idle') : m) : go('disconnected', { attempts: 0 });
      // Toque simples nunca cancela uma tarefa.
      case 'tap':
        if (m.s === 'sleeping') return go(m.connected ? 'wake' : 'disconnected');
        if (m.s === 'idle') return go('wake');
        if (m.s === 'notification' || m.s === 'error') return go('idle');
        return m;
      case 'press': return m.connected && !busy ? go('listening') : m;
      case 'release':
        if (m.s === 'wa_talk') return go('wa_transcribing');
        if (m.s === 'wa_rec') return go('wa_confirm', {touch:0});
        return m.s === 'listening' ? go('thinking') : m;
      case 'wa': return m.connected && !busy ? go('wa') : m;
      case 'wa_talk': case 'wa_rec': return m.s === 'wa' ? go(ev) : m;
      case 'wa_ready': return m.s === 'wa_transcribing' ? go('wa_confirm', {touch:0}) : m;
      case 'wa_send': return m.connected && now-m.since < 60000 && m.s === 'wa_confirm' ? go('wa_sending') : m;
      case 'wa_sent': return m.s === 'wa_sending' ? go(value ? 'done' : 'error') : m;
      case 'wa_qr':
        if (value) return m.s === 'wa' ? go('wa_qr') : m;
        return m.s === 'wa_qr' ? go('wa') : m;
      case 'cancel': if (MENU.includes(m.s)) return home();
        return busy || m.s === 'wa' ? go('idle') : m;
      case 'muse':
        if (!m.connected) return m;
        if (value === MUSE.thinking) return go('thinking');
        if (value === MUSE.responding) return go('speaking');
        if (value === MUSE.done) return go('done');
        if (value === MUSE.error) return go('error');
        return value === MUSE.idle ? go('idle') : m;
      // Sem evento oficial no protocolo: só o simulador dispara.
      case 'making': return m.connected ? go('making') : m;
      case 'notify':
        if (!m.connected || m.dnd) return m;
        return busy || m.s === 'wa' ? { ...m, pending: true } : go('notification', { pending: false });
      case 'tick': {
        const age = now - m.since;
        if (m.touch === 1 && now - m.touchAt >= HOLD_MS && !MENU.includes(m.s)) {
          const t = { ...m, touch: 2 };
          if (m.s === 'wa') return step(t, m.touchY < 50 ? 'wa_talk' : 'wa_rec', now);
          return ['idle', 'wake', 'done', 'notification'].includes(m.s) ? step(t, 'press', now) : t;
        }
        if (m.s === 'disconnected') {
          return m.attempts < MAX_RETRIES && age >= retryDelay(m.attempts)
            ? { ...m, since: now, attempts: m.attempts + 1 } : m;
        }
        if (m.s === 'idle' && m.pending) return go('notification', { pending: false });
        const limit = TIMEOUT[m.s === 'making' ? 'thinking' : m.s];
        if (limit === undefined || age < limit) return m;
        if (MENU.includes(m.s)) return home();
        if (m.s === 'wa_transcribing' || m.s === 'wa_sending') return go('error');
        return go(m.s === 'idle' ? 'sleeping' : 'idle');
      }
      default: return m;
    }
  }

  const api = { MUSE, MAX_RETRIES, create, step, retryDelay };
  if (typeof module !== 'undefined') module.exports = api; else root.Charm = api;
})(this);
