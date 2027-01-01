(function() {
'use strict';

var configCache = null;

// ── Server-Aufrufe ───────────────────────────────────────────────────
// Der Header sagt dem ESP, dass app.js fragt: Antworten auf Formulare kommen dann als JSON
// statt als eigene Seite. Bei abgelaufener Sitzung geht es zurueck zum Login.
function api(url, opts) {
  opts = opts || {};
  opts.headers = opts.headers || {};
  opts.headers['X-Hanimat-Ajax'] = '1';
  return fetch(url, opts).then(function(r) {
    if (r.status === 401) { window.location.href = '/'; throw new Error('Nicht angemeldet'); }
    return r;
  });
}

// ── Meldungen ────────────────────────────────────────────────────────
var toastTimer = null;
function showToast(text, ok) {
  var el = document.getElementById('toast');
  if (!el) {
    el = document.createElement('div');
    el.id = 'toast';
    el.setAttribute('role', 'status');
    document.body.appendChild(el);
  }
  el.textContent = text;
  el.className = 'toast show ' + (ok ? 'toast-ok' : 'toast-err');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(function() { el.className = 'toast'; }, ok ? 4000 : 8000);
}

// Uebersetzt die Server-Meldung (deutscher Text = Schluessel) und setzt die Platzhalter %1/%2 ein
function serverMessage(d) {
  return t(d.msg || '').replace('%1', d.arg || '').replace('%2', d.arg2 || '');
}

// Nach erfolgreichem Speichern: Daten neu laden, aktuelle Seite bleibt offen
function refreshAfterSave() {
  configCache = null;
  loadDashboardData();
  var page = (window.location.hash || '#dashboard').substring(1);
  if (page === 'saleslog-section') loadSalesLog();
  if (CFG_PAGES[page]) loadConfig(CFG_PAGES[page]);
}

// Datei-Upload (Firmware/WebIF) per XMLHttpRequest: mit Fortschritt und dem Header X-Hanimat-Ajax,
// den der Automat bei allen aendernden Anfragen verlangt (Schutz gegen fremde Seiten, CSRF)
function uploadForm(form) {
  var status  = document.getElementById('ota-upload-status');
  var buttons = form.querySelectorAll('button[type=submit], button:not([type])');
  function setBusy(b) { Array.prototype.forEach.call(buttons, function(x) { x.disabled = b; }); }
  function setStatus(txt, color) {
    if (!status) return;
    status.textContent = txt;
    status.style.color = color || 'var(--text-sec)';
  }
  setBusy(true);
  setStatus(t('Upload läuft... %1 %').replace('%1', '0'));
  var xhr = new XMLHttpRequest();
  xhr.open('POST', form.getAttribute('action'));
  xhr.setRequestHeader('X-Hanimat-Ajax', '1');
  if (xhr.upload) {
    xhr.upload.onprogress = function(ev) {
      if (ev.lengthComputable) setStatus(t('Upload läuft... %1 %').replace('%1', Math.round(ev.loaded * 100 / ev.total)));
    };
  }
  xhr.onload = function() {
    if (xhr.status === 401) { window.location.href = '/'; return; }
    var d;
    try { d = JSON.parse(xhr.responseText); }
    catch (err) { d = { ok: xhr.status < 400, msg: 'Antwort vom Automaten nicht lesbar (HTTP %1).', arg: String(xhr.status) }; }
    var msg = serverMessage(d);
    showToast(msg, d.ok);
    setStatus(msg, d.ok ? 'var(--success)' : 'var(--danger)');
    if (d.restart) { setTimeout(function() { window.location.href = '/'; }, 15000); return; }
    setBusy(false);
  };
  xhr.onerror = function() {
    // Bei Erfolg startet der Automat neu - dann reisst die Verbindung evtl. vor der Antwort ab
    setStatus(t('Verbindung unterbrochen – startet der Automat gerade neu, bitte in ca. 20 Sekunden die Seite neu laden.'), 'var(--danger)');
    setBusy(false);
  };
  xhr.send(new FormData(form));
}

// Alle Formulare per fetch absenden und die Antwort als Meldung zeigen (Datei-Upload: uploadForm)
function submitForm(form, e) {
  if (e.defaultPrevented) return; // z.B. Rueckfrage im onsubmit-Attribut abgelehnt
  if (form.enctype === 'multipart/form-data') { e.preventDefault(); uploadForm(form); return; }
  e.preventDefault();
  if (form.dataset.confirm && !confirm(form.dataset.confirm)) return; // Text ist schon uebersetzt (translateDom)

  var buttons = form.querySelectorAll('button[type=submit], button:not([type])');
  Array.prototype.forEach.call(buttons, function(b) { b.disabled = true; });
  var params = new URLSearchParams(new FormData(form));
  var method = (form.getAttribute('method') || 'get').toUpperCase();
  var url = form.getAttribute('action');
  var opts = { method: method };
  if (method === 'GET') url += (url.indexOf('?') < 0 ? '?' : '&') + params.toString();
  else opts.body = params;

  api(url, opts)
    .then(function(r) {
      return r.json().catch(function() { return { ok: r.ok, msg: 'Antwort vom Automaten nicht lesbar (HTTP %1).', arg: String(r.status) }; });
    })
    .then(function(d) {
      showToast(serverMessage(d), d.ok);
      if (d.restart) {
        // Neuer Netzwerkname und Seite ueber den alten .local-Namen geoeffnet -> unter dem neuen weiter
        var next = '/';
        if (url === '/sethostname' && d.arg && /\.local$/i.test(window.location.hostname)) {
          next = 'http://' + d.arg + '.local/';
        }
        setTimeout(function() { window.location.href = next; }, 12000);
        return;
      }
      if (d.reload) { setTimeout(function() { window.location.reload(); }, 800); return; }
      if (d.ok) {
        Array.prototype.forEach.call(form.querySelectorAll('input[type=password]'), function(pw) { pw.value = ''; });
        refreshAfterSave();
      }
    })
    .catch(function(err) { showToast(t('Keine Verbindung zum Automaten.') + ' ' + err.message, false); })
    .then(function() { Array.prototype.forEach.call(buttons, function(b) { b.disabled = false; }); });
}

// ── Einstellungen sichern / wiederherstellen ──────────────────
function backupDownload() {
  var cb = document.getElementById('backup-secrets');
  api('/api/backup' + (cb && cb.checked ? '?secrets=1' : ''))
    .then(function(r) {
      if (!r.ok) throw new Error('HTTP ' + r.status);
      // Dateiname vom Automaten (hanimat-einstellungen-<name>.json) + Datum/Uhrzeit des PCs
      var m = /filename="([^"]+)"/.exec(r.headers.get('Content-Disposition') || '');
      var base = (m ? m[1] : 'hanimat-einstellungen.json').replace(/\.json$/i, '');
      var d = new Date();
      function p2(n) { return (n < 10 ? '0' : '') + n; }
      var stamp = d.getFullYear() + p2(d.getMonth() + 1) + p2(d.getDate()) + p2(d.getHours()) + p2(d.getMinutes());
      return r.blob().then(function(b) { return { blob: b, name: base + '-' + stamp + '.json' }; });
    })
    .then(function(f) {
      var url = URL.createObjectURL(f.blob);
      var a = document.createElement('a');
      a.href = url; a.download = f.name;
      document.body.appendChild(a); a.click(); a.remove();
      setTimeout(function() { URL.revokeObjectURL(url); }, 2000);
      showToast(t('Gespeichert als %1').replace('%1', f.name), true);
    })
    .catch(function(err) { showToast(t('Keine Verbindung zum Automaten.') + ' ' + err.message, false); });
}

function backupRestore(btn) {
  var input = document.getElementById('backup-file');
  var file = input && input.files && input.files[0];
  if (!file) { showToast(t('Bitte zuerst eine Sicherungsdatei auswählen.'), false); return; }
  var reader = new FileReader();
  reader.onload = function() {
    var data;
    try { data = JSON.parse(reader.result); } catch (e) { data = null; }
    if (!data || data.hanimat_backup !== 1 || !data.nvs) {
      showToast(t('FEHLER: Keine gültige Sicherungsdatei.'), false);
      return;
    }
    var info = t('Einstellungen aus der Sicherung (%1) übernehmen? Der Automat startet danach neu.')
      .replace('%1', (data.hostname || '?') + ', ' + (data.firmware || '?'));
    if (!confirm(info)) return;
    btn.disabled = true;
    api('/api/restore', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: reader.result })
      .then(function(r) {
        return r.json().catch(function() { return { ok: r.ok, msg: 'Antwort vom Automaten nicht lesbar (HTTP %1).', arg: String(r.status) }; });
      })
      .then(function(d) {
        showToast(serverMessage(d), d.ok);
        if (d.restart) { setTimeout(function() { window.location.href = '/'; }, 15000); return; }
        btn.disabled = false;
      })
      .catch(function(err) { showToast(t('Keine Verbindung zum Automaten.') + ' ' + err.message, false); btn.disabled = false; });
  };
  reader.readAsText(file);
}

window.setUploadType = function(radio) {
  var form = document.getElementById('ota-upload-form');
  if (form) form.action = radio.value === 'fs' ? '/ota-upload-fs' : '/ota-upload';
};

// ── Sprache ──────────────────────────────────────────────────────────
// Der deutsche Text ist der Schluessel (wie bei gettext): index.html und app.js bleiben
// unveraendert deutsch, /lang.json liefert {"Deutscher Text": "Uebersetzung"}.
// Bei Deutsch ist das Woerterbuch leer und es passiert nichts.
var I18N = {};
var i18nMissing = {};

function t(s) {
  if (I18N[s]) return I18N[s];
  if (i18nActive() && /[A-Za-zÄÖÜäöü]{3}/.test(s)) i18nMissing[s] = true;
  return s;
}
function i18nActive() { for (var k in I18N) return true; return false; }

// Uebersetzt alle Textknoten und die Attribute placeholder/title/data-confirm unterhalb von root.
function translateDom(root) {
  if (!root || !i18nActive()) return;
  var walker = document.createTreeWalker(root, NodeFilter.SHOW_TEXT, null);
  var node;
  while ((node = walker.nextNode())) {
    var p = node.parentNode && node.parentNode.nodeName;
    if (p === 'SCRIPT' || p === 'STYLE' || p === 'PRE' || p === 'TEXTAREA') continue;
    var txt = node.nodeValue.replace(/\s+/g, ' ').trim();
    if (!txt) continue;
    var tr = t(txt);
    if (tr !== txt) node.nodeValue = node.nodeValue.replace(node.nodeValue.trim(), tr);
  }
  ['placeholder', 'title', 'data-confirm'].forEach(function(attr) {
    var els = root.querySelectorAll ? root.querySelectorAll('[' + attr + ']') : [];
    Array.prototype.forEach.call(els, function(el) {
      var v = el.getAttribute(attr), trv = t(v);
      if (trv !== v) el.setAttribute(attr, trv);
    });
  });
}

function loadLanguage() {
  api('/lang.json')
    .then(function(r) { return r.ok ? r.json() : {}; })
    .then(function(dict) {
      I18N = dict || {};
      translateDom(document.body);
      // Von app.js erzeugte Inhalte wurden evtl. vor dem Woerterbuch gezeichnet -> neu aufbauen
      if (i18nActive()) {
        lastSlotsJson = '';
        loadDashboardData();
        renderWgTexts(configCache);
        if (window.location.hash === '#saleslog-section') loadSalesLog();
      }
    })
    .catch(function(e) { console.error('loadLanguage error:', e); });
}
// Hilfe beim Uebersetzen: listet in der Browser-Konsole alle Texte ohne Woerterbuch-Eintrag
window.hanimatT = t;
window.hanimatMissingTranslations = function() { return Object.keys(i18nMissing).sort(); };

function loadConfig(cb) {
  if (configCache) { cb(configCache); return; }
  if (window.__cfg) { configCache = window.__cfg; cb(configCache); return; }
  api('/api/config')
    .then(function(r) { if (!r.ok) throw new Error('HTTP ' + r.status); return r.json(); })
    .then(function(d) { configCache = d; cb(d); })
    .catch(function(e) { console.error('loadConfig error:', e); });
}

function setVal(name, val) {
  if (val === undefined) return;
  var el = document.querySelector('[name="' + name + '"]');
  if (!el) return;
  if (el.type === 'checkbox') el.checked = !!val;
  else el.value = val !== null ? val : '';
  markFormLoaded(el.form);
}

// Zugangsdaten (Telegram-Token, SumUp-API-Key) liefert der Automat nur maskiert ("••••" + letzte
// 4 Zeichen). Das Feld bleibt leer (= beim Speichern unveraendert), die Maske steht als Platzhalter.
// Aeltere Firmware ohne *_set-Feld schickt den Klartext -> wie bisher eintragen.
function setSecret(name, mask, isSet) {
  if (isSet === undefined) { setVal(name, mask); return; }
  var el = document.querySelector('[name="' + name + '"]');
  if (!el) return;
  el.value = '';
  el.placeholder = isSet ? (mask || '••••') : '';
  markFormLoaded(el.form);
}

// Der ESP lehnt Speichern ab, solange cfg_loaded != "1" ist - sonst wuerde ein nicht
// befuelltes Formular (z.B. /api/config fehlgeschlagen) alle Werte mit 0/aus ueberschreiben.
function markFormLoaded(form) {
  if (form && form.elements['cfg_loaded']) form.elements['cfg_loaded'].value = '1';
}

function populateTiming(c) {
  setVal('coin_delay',          c.coin_delay);
  setVal('bill_isr_debounce',   c.bill_isr_debounce);
  setVal('bill_group_timeout',  c.bill_group_timeout);
  setVal('disp_time',           c.disp_time);
  setVal('keypad_time',         c.keypad_time);
  setVal('slot_sel_time',       c.slot_sel_time);
  setVal('disp_timeout',        c.disp_timeout);
  setVal('web_timeout',         c.web_timeout);
  setVal('status_enabled',      c.status_enabled);
  setVal('autocredit_enabled',  c.autocredit_enabled);
  setVal('autocredit_time',     c.autocredit_time);
  setVal('idle_credit_reset_enabled', c.idle_credit_reset_enabled);
  setVal('idle_credit_reset_min',     c.idle_credit_reset_min);
  setVal('max_credit',                c.max_credit);
  setVal('max_topup',                 c.max_topup);
  // Service-Menue am Automaten (eigenes Formular auf derselben Seite)
  var svcCard = document.getElementById('svc-card');
  if (svcCard) svcCard.style.display = c.svc_enabled === undefined ? 'none' : ''; // aeltere Firmware
  setVal('svc_enabled',               c.svc_enabled);
  setVal('svc_cash',                  c.svc_cash);
  setSecret('svc_pin',                c.svc_pin, c.svc_pin_set);
}

function populateTelegram(c) {
  setVal('tg_enabled',             c.tg_enabled);
  setSecret('tg_token',            c.tg_token, c.tg_token_set);
  setVal('tg_chat_id',             c.tg_chat_id);
  setVal('notify_sale',            c.notify_sale);
  setVal('notify_almost_empty',    c.notify_almost_empty);
  setVal('almost_empty_threshold', c.almost_empty_threshold);
  setVal('notify_empty',           c.notify_empty);
  setVal('notify_crash',           c.notify_crash);
  setVal('notify_bruteforce',      c.notify_bruteforce);
  setVal('notify_credit_threshold', c.notify_credit_threshold);
  setVal('credit_warn_threshold',   c.credit_warn_threshold);
}

function populateDisplay(c) {
  setVal('slogan',              c.slogan);
  setVal('footer',              c.footer);
  setVal('display_white_mode',  c.display_white_mode);
  setVal('sound_enabled',       c.sound_enabled);
  // Sprachauswahl aus den Sprachen des Automaten (lang/*.json) aufbauen
  var sel = document.querySelector('select[name="lang"]');
  if (sel && c.langs && c.langs.length) {
    sel.innerHTML = '';
    c.langs.forEach(function(l) {
      var o = document.createElement('option');
      o.value = l.code;
      o.textContent = l.name;
      sel.appendChild(o);
    });
  }
  setVal('lang',                c.lang);
}

function populateSumUp(c) {
  setVal('enabled',    c.sumup_enabled);
  setSecret('apiKey',  c.sumup_apiKey, c.sumup_apiKey_set);
  setVal('merchantId', c.sumup_merchantId);
  setVal('readerId',   c.sumup_readerId);
  setVal('timeout',    c.sumup_timeout);
}

function populateNetwork(c) {
  var hasStatic = c.static_ip && c.static_ip.length > 0;
  applyNetMode(hasStatic);
  setVal('static_ip', c.static_ip);
  setVal('gateway',   c.gateway);
  setVal('subnet',    c.subnet);
  setVal('dns1',      c.dns1);
  setVal('hostname',  c.hostname);
  populateWireGuard(c);
}

// Fernzugriff (WireGuard). Der private Schluessel kommt nie zum Browser (nur "gesetzt ja/nein").
function populateWireGuard(c) {
  var card = document.getElementById('wg-card');
  if (c.wg_enabled === undefined) { if (card) card.style.display = 'none'; return; } // Firmware ohne Fernzugriff
  if (card) card.style.display = '';
  setVal('wg_enabled',   c.wg_enabled);
  setVal('wg_addr',      c.wg_addr);
  setVal('wg_prefix',    c.wg_prefix);
  setVal('wg_host',      c.wg_host);
  setVal('wg_port',      c.wg_port);
  setVal('wg_keepalive', c.wg_keepalive);
  setVal('wg_peer_pub',  c.wg_peer_pub);
  setSecret('wg_privkey', c.wg_privkey, c.wg_privkey_set);
  renderWgTexts(c);
}

// Oeffentlicher Schluessel, Server-Eintrag und Hinweis (auch nach dem Laden der Sprache neu)
function renderWgTexts(c) {
  if (!c || c.wg_enabled === undefined) return;
  var pub = c.wg_pubkey || '';
  var addr = c.wg_addr || '<Tunnel-IP>';
  var el = document.getElementById('wg-pubkey');
  if (el) el.value = pub;
  el = document.getElementById('wg-snippet');
  if (el) el.textContent = '[Peer]\nPublicKey = ' + (pub || '<' + t('noch kein Schlüssel') + '>') + '\nAllowedIPs = ' + addr + '/32';
  el = document.getElementById('wg-hint');
  if (el) el.textContent = t('Danach ist das Webif über %1 erreichbar. Auf dem Server muss Weiterleitung zwischen den Peers erlaubt sein.')
    .replace('%1', 'http://' + addr);
}

// Zustand des Tunnels aus /api/status ("wg" fehlt = ausgeschaltet)
var WG_STATES = {
  wait_wifi:  'Warte auf WLAN',
  wait_time:  'Warte auf Uhrzeit',
  resolving:  'Server wird gesucht',
  connecting: 'Verbinde…',
  up:         'Verbunden',
  error:      'Fehler'
};
function renderWgStatus(wg) {
  var el = document.getElementById('wg-status');
  if (!el) return;
  var txt = t('Aus'), color = 'var(--text-sec)';
  if (wg && WG_STATES[wg.state]) {
    txt = t(WG_STATES[wg.state]);
    if (wg.state === 'up') {
      color = 'var(--success)';
      var parts = [];
      if (wg.since) parts.push(t('seit %1').replace('%1', wg.since));
      if (wg.endpoint) parts.push(wg.endpoint);
      if (parts.length) txt += ' (' + parts.join(', ') + ')';
    } else if (wg.state === 'error') {
      color = 'var(--danger)';
    }
    if (wg.err) txt += ' – ' + t(wg.err);
  }
  el.textContent = txt;
  el.style.color = color;
}

function populatePayment(c) {
  setVal('coinEnabled', c.coinEnabled);
  setVal('billEnabled', c.billEnabled);
  ['coin_1','coin_2','coin_5','coin_10','coin_20','coin_50','coin_100','coin_200'].forEach(function(k) {
    setVal(k, c[k] !== undefined ? c[k] : 0);
  });
  ['bill_5','bill_10','bill_20','bill_50','bill_100'].forEach(function(k) {
    setVal(k, c[k] !== undefined ? c[k] : 0);
  });
}

function populateSlots(c) {
  setVal('maxSlots', c.activeSlots);
  setVal('cashSlot', c.cashSlot || 0);
  var grid = document.getElementById('slots-grid-container');
  if (!grid || !c.slotPrices) return;

  var GROUP_SIZE = 16; // 1 Erweiterungsplatine = 16 Relais
  var total = c.slotPrices.length;
  var groupsHtml = '';

  for (var start = 0; start < total; start += GROUP_SIZE) {
    var end = Math.min(start + GROUP_SIZE, total);
    var groupNum = (start / GROUP_SIZE) + 1;
    // Erste Gruppe immer offen; bei wenigen Faechern (<= 2 Platinen) alle offen
    var isOpen = (start === 0 || total <= GROUP_SIZE * 2) ? ' open' : '';

    var cardsHtml = '';
    for (var i = start; i < end; i++) {
      if (c.cashSlot && i === c.cashSlot - 1) {
        // Geldfach: keine Eingabefelder -> der ESP laesst das Fach beim Speichern unveraendert
        cardsHtml += '<div class="cfg-slot" data-slot-card="' + i + '">'
          + '<div class="cfg-slot-head"><span class="cfg-slot-num">' + t('Fach %1').replace('%1', i + 1) + '</span></div>'
          + '<div style="font-size:0.8rem; color:#f0a000;">Geldfach – kein Verkauf</div></div>';
        continue;
      }
      var cents  = c.slotPrices[i];
      var price  = (cents / 100).toFixed(2);
      var pickup = !!(c.slotPickup && c.slotPickup[i]);
      var code   = (c.slotPin && c.slotPin[i]) || '';
      cardsHtml += ''
        + '<div class="cfg-slot' + (pickup ? ' is-pickup' : '') + '" data-slot-card="' + i + '">'
        +   '<div class="cfg-slot-head">'
        +     '<span class="cfg-slot-num">' + t('Fach %1').replace('%1', i + 1) + '</span>'
        +     '<label class="cfg-switch" title="Als Abholfach definieren">'
        +       '<input type="checkbox" name="pickup_' + i + '" data-slot-pickup="' + i + '"' + (pickup ? ' checked' : '') + '>'
        +       '<span class="cfg-switch-track"></span><span class="cfg-switch-thumb"></span>'
        +     '</label>'
        +   '</div>'
        +   '<div class="cfg-slot-field" data-slot-price-wrap="' + i + '"' + (pickup ? ' style="display:none;"' : '') + '>'
        +     '<input type="number" step="0.01" min="0" name="price_' + i + '" value="' + price + '" data-slot-price="' + i + '">'
        +     '<span class="unit">€</span>'
        +   '</div>'
        +   '<div class="cfg-slot-field cfg-code" data-slot-code-wrap="' + i + '"' + (pickup ? '' : ' style="display:none;"') + '>'
        +     '<input type="text" inputmode="numeric" pattern="[0-9]*" maxlength="4" name="code_' + i + '" value="' + code + '" placeholder="Code" data-slot-code="' + i + '">'
        +   '</div>'
        + '</div>';
    }

    groupsHtml += ''
      + '<details class="cfg-group"' + isOpen + '>'
      +   '<summary><span class="cfg-group-range">' + t('Erweiterung %1').replace('%1', groupNum) + ' &middot; ' + t('Fächer %1').replace('%1', (start + 1) + '–' + end) + '</span>'
      +     '<span class="cfg-group-count">' + t('%1 Fächer').replace('%1', end - start) + '</span></summary>'
      +   '<div class="cfg-group-body">' + cardsHtml + '</div>'
      + '</details>';
  }

  grid.innerHTML = groupsHtml;
  translateDom(grid);
  markFormLoaded(document.getElementById('priceForm'));

  grid.querySelectorAll('[data-slot-pickup]').forEach(function(cb) {
    cb.onchange = function() {
      var idx       = cb.dataset.slotPickup;
      var card      = grid.querySelector('[data-slot-card="' + idx + '"]');
      var priceWrap = grid.querySelector('[data-slot-price-wrap="' + idx + '"]');
      var codeWrap  = grid.querySelector('[data-slot-code-wrap="' + idx + '"]');
      if (card)      card.classList.toggle('is-pickup', cb.checked);
      if (priceWrap) priceWrap.style.display = cb.checked ? 'none' : '';
      if (codeWrap)  codeWrap.style.display  = cb.checked ? '' : 'none';
    };
  });
}

// Seiten, deren Formulare aus /api/config befuellt werden
var CFG_PAGES = {
  'timing-config':   populateTiming,
  'telegram-config': populateTelegram,
  'display-config':  populateDisplay,
  'sumup-config':    populateSumUp,
  'network-config':  populateNetwork,
  'payment-config':  populatePayment,
  'slots-config':    populateSlots
};

function navTo(id, keepSidebar) {
  if (window.location.hash.substring(1) !== id) history.replaceState(null, '', '#' + id);
  document.querySelectorAll('.page').forEach(function(p) { p.style.display = 'none'; });
  var t = document.getElementById(id);
  if (t) t.style.display = 'block';
  document.querySelectorAll('.nav-btn').forEach(function(b) { b.classList.remove('active'); });
  document.querySelectorAll('.nav-btn[data-go]').forEach(function(b) {
    if (b.dataset.go === id) b.classList.add('active');
  });
  if (window.innerWidth <= 768 && !keepSidebar) toggleSidebar();
  if (id === 'logs') loadLogs();
  if (id === 'saleslog-section') loadSalesLog();
  if (CFG_PAGES[id]) loadConfig(CFG_PAGES[id]);
}

function toggleSidebar() {
  document.querySelector('.sidebar').classList.toggle('open');
  document.querySelector('.overlay').classList.toggle('open');
}

function applyNetMode(useStatic) {
  var sf    = document.getElementById('staticFields');
  var btnD  = document.getElementById('btnDhcp');
  var btnS  = document.getElementById('btnStatic');
  var ipInp = document.getElementById('inp_static_ip');
  if (useStatic) {
    if (sf)   sf.style.display = '';
    if (btnS) { btnS.style.background='var(--brand)';   btnS.style.color='#000'; btnS.style.borderColor='var(--brand)'; }
    if (btnD) { btnD.style.background='transparent';    btnD.style.color='var(--text-sec)'; btnD.style.borderColor='var(--border)'; }
  } else {
    if (sf)    sf.style.display = 'none';
    if (ipInp) ipInp.value = '';
    if (btnD) { btnD.style.background='var(--success)'; btnD.style.color='#000'; btnD.style.borderColor='var(--success)'; }
    if (btnS) { btnS.style.background='transparent';    btnS.style.color='var(--text-sec)'; btnS.style.borderColor='var(--border)'; }
  }
}

function applyBulk() {
  var v = document.getElementById('bulkPrice').value;
  if (!v || isNaN(parseFloat(v))) return;
  var val = parseFloat(v).toFixed(2);
  document.querySelectorAll('#priceForm input[type=number]').forEach(function(el) { el.value = val; });
}

// ── Logs ─────────────────────────────────────────────────────────────
var logPaused = {}; // id des Log-Fensters -> true, solange "Pause" aktiv ist

// Hat der Nutzer gerade Text im Log-Fenster markiert? Dann nicht ersetzen (Markierung ginge verloren)
function logHasSelection(el) {
  var sel = window.getSelection ? window.getSelection() : null;
  if (!sel || sel.isCollapsed || !sel.rangeCount) return false;
  return el.contains(sel.anchorNode) || el.contains(sel.focusNode);
}

// ── Log-Darstellung: Zeilen "[28.12. 06:50:12] Bereich: Text" -> Zeit | Bereich | Text ──
var LOG_ERR  = /fehler|fehlgeschlagen|error|absturz|alarm|nicht m(oe|ö)glich|failed|crash|panic|watchdog/i;
var LOG_WARN = /warn|timeout|abgebrochen|zu wenig|niedrig|neuer versuch|getrennt|verworfen|abgelehnt|falsch|ung(ue|ü)ltig/i;
var LOG_OK   = /verkauf|verkauft|bezahlt|erfolgreich|aufgef(ue|ü)llt|verbunden|abgeholt/i;

function parseLogLine(line) {
  var m = /^\[([^\]]*)\]\s?(.*)$/.exec(line);
  var ts = m ? m[1] : '', msg = m ? m[2] : line, day = '', time = ts;
  var d = /^(\d{2}\.\d{2}\.)\s+(\d{2}:\d{2}:\d{2})$/.exec(ts);
  if (d) { day = d[1]; time = d[2]; }
  else if (/^\d+s$/.test(ts)) time = '+' + ts.slice(0, -1) + ' s'; // Uhrzeit noch nicht per NTP gestellt
  var cat = '', c = /^([A-Za-zÄÖÜäöü][A-Za-z0-9ÄÖÜäöüß\-]{1,14}):\s+(.*)$/.exec(msg);
  if (c) { cat = c[1]; msg = c[2]; }
  var lvl = LOG_ERR.test(msg) ? 'err' : LOG_WARN.test(msg) ? 'warn' : LOG_OK.test(msg) ? 'ok' : '';
  return { day: day, time: time, cat: cat, msg: msg, lvl: lvl, raw: line };
}

function logDayLabel(day) {
  function dm(dt) { return ('0' + dt.getDate()).slice(-2) + '.' + ('0' + (dt.getMonth() + 1)).slice(-2) + '.'; }
  var now = new Date();
  if (day === dm(now)) return t('Heute');
  if (day === dm(new Date(now.getTime() - 864e5))) return t('Gestern');
  return day;
}

function renderLogBox(el) {
  var raw = el._raw || '';
  var desc = el.dataset.order === 'desc';
  var q = '', onlyProblems = false;
  if (el.id === 'event-log-output') {
    var qs = document.getElementById('event-log-search'), pr = document.getElementById('event-log-problems');
    q = qs ? qs.value.trim().toLowerCase() : '';
    onlyProblems = !!(pr && pr.checked);
  }
  var rows = raw.split('\n').filter(function(l) { return l.trim() !== ''; }).map(parseLogLine);
  var total = rows.length;
  rows = rows.filter(function(r) {
    if (onlyProblems && r.lvl !== 'err' && r.lvl !== 'warn') return false;
    return !q || r.raw.toLowerCase().indexOf(q) >= 0;
  });
  if (desc) rows.reverse();
  var frag = document.createDocumentFragment(), lastDay = null;
  rows.forEach(function(r) {
    if (desc && r.day && r.day !== lastDay) {
      var h = document.createElement('div');
      h.className = 'log-day';
      h.textContent = logDayLabel(r.day);
      frag.appendChild(h);
      lastDay = r.day;
    }
    var row = document.createElement('div');
    row.className = 'log-row' + (r.lvl ? ' ' + r.lvl : '');
    var a = document.createElement('span'); a.className = 'log-time'; a.textContent = r.time;
    var b = document.createElement('span'); b.className = 'log-cat';  b.textContent = r.cat; b.title = r.cat;
    var c = document.createElement('span'); c.className = 'log-msg';  c.textContent = r.msg;
    row.appendChild(a); row.appendChild(b); row.appendChild(c);
    frag.appendChild(row);
  });
  if (!rows.length) {
    var e = document.createElement('div');
    e.className = 'log-empty';
    e.textContent = t(total ? 'Keine Treffer.' : 'Keine Einträge.');
    frag.appendChild(e);
  }
  el.textContent = '';
  el.appendChild(frag);
}

// Neuer Inhalt: Ereignisse (neueste oben) bleiben oben, Live-Log springt nur nach unten, wenn man schon unten war
function updateLogBox(el, text) {
  if (logPaused[el.id] || logHasSelection(el)) return;
  if (el.dataset.loaded && el._raw === text) return;
  var desc = el.dataset.order === 'desc';
  var atEdge = !el.dataset.loaded || (desc ? el.scrollTop < 40 : (el.scrollHeight - el.scrollTop - el.clientHeight < 40));
  var keep = el.scrollTop;
  el._raw = text;
  el.dataset.loaded = '1';
  renderLogBox(el);
  if (atEdge) el.scrollTop = desc ? 0 : el.scrollHeight;
  else el.scrollTop = keep;
}

function loadLogs() {
  // Nur laden wenn Logs-Seite sichtbar, sonst belastet das 3s-Intervall den ESP32 unnoetig
  var page = document.getElementById('logs');
  if (!page || page.style.display === 'none') return;
  var con = document.getElementById('log-output');
  if (con && !logPaused[con.id]) {
    api('/logdata').then(function(r) { return r.text(); }).then(function(txt) { updateLogBox(con, txt); });
  }
  var evCon = document.getElementById('event-log-output');
  if (evCon && !logPaused[evCon.id]) {
    api('/eventlogdata').then(function(r) { return r.text(); }).then(function(txt) { updateLogBox(evCon, txt); });
  }
}

function toggleLogPause(btn) {
  var id = btn.dataset.target;
  logPaused[id] = !logPaused[id];
  btn.textContent = t(logPaused[id] ? 'Weiter' : 'Pause');
  btn.classList.toggle('active', !!logPaused[id]);
  if (!logPaused[id]) loadLogs();
}

// Kopieren: navigator.clipboard gibt es nur bei https/localhost - am Automaten (http) per execCommand
function copyLog(id) {
  var el = document.getElementById(id);
  if (!el) return;
  copyRaw(el._raw || el.textContent, 'Log in die Zwischenablage kopiert.');
}

// Inhalt eines Elements (Eingabefeld: value, sonst Text) in die Zwischenablage
function copyText(id, okMsg) {
  var el = document.getElementById(id);
  if (!el) return;
  copyRaw(el.value !== undefined ? el.value : el.textContent, okMsg);
}

// Suche / "Nur Fehler & Warnungen" im Ereignis-Log: nur neu darstellen, nichts neu laden
['input', 'change'].forEach(function(evt) {
  document.addEventListener(evt, function(e) {
    var id = e.target && e.target.id;
    if (id !== 'event-log-search' && id !== 'event-log-problems') return;
    var el = document.getElementById('event-log-output');
    if (el && el.dataset.loaded) { renderLogBox(el); el.scrollTop = 0; }
  });
});

function copyRaw(text, okMsg) {
  function done(ok) {
    showToast(t(ok ? okMsg : 'Kopieren nicht möglich – bitte Text markieren und Strg+C drücken.'), ok);
  }
  function fallback() {
    var ta = document.createElement('textarea');
    ta.value = text;
    ta.setAttribute('readonly', '');
    ta.style.position = 'fixed';
    ta.style.top = '-1000px';
    document.body.appendChild(ta);
    ta.select();
    var ok = false;
    try { ok = document.execCommand('copy'); } catch (err) { ok = false; }
    document.body.removeChild(ta);
    done(ok);
  }
  if (navigator.clipboard && window.isSecureContext) {
    navigator.clipboard.writeText(text).then(function() { done(true); }, fallback);
  } else {
    fallback();
  }
}

function checkUpdate() {
  var status  = document.getElementById('online-update-status');
  var table   = document.getElementById('update-version-table');
  var log     = document.getElementById('update-changelog');
  var btn     = document.getElementById('full-update-btn');
  if (status) { status.style.color = 'var(--text-sec)'; status.innerText = t('Verbinde zu hanimat.at...'); }
  if (table)  table.style.display = 'none';
  if (log)    log.style.display   = 'none';
  if (btn)    btn.style.display   = 'none';

  api('/check-online-update')
    .then(function(r) {
      if (!r.ok) return r.text().then(function(t) { throw new Error(t); });
      return r.json();
    })
    .then(function(d) {
      if (table) {
        // Daten vom Update-Server nur als Text einsetzen (kein innerHTML -> kein eingeschleustes HTML)
        var setText = function(id, val) {
          var el = document.getElementById(id);
          if (el) el.textContent = val;
        };
        var setTag = function(id, val, isNew) {
          var el = document.getElementById(id);
          if (!el) return;
          var sp = document.createElement('span');
          sp.style.color = isNew ? 'var(--brand)' : '#4CAF50';
          sp.style.fontWeight = '700';
          sp.textContent = val;
          el.textContent = '';
          el.appendChild(sp);
        };
        setText('uv-fw-inst', d.fw_installed || '-');
        setTag('uv-fw-online', d.fw_online || '-', d.fw_needs_update);
        setText('uv-fs-inst', d.fs_installed || t('(unbekannt)'));
        setTag('uv-fs-online', d.fs_online || '-', d.fs_needs_update);
        table.style.display = 'block';
      }
      if (log && d.changelog) {
        log.textContent    = d.changelog;
        log.style.display  = 'block';
      }
      if (d.update_available) {
        if (status) { status.style.color = 'var(--brand)'; status.innerText = t('Update verfügbar!'); }
        if (btn)    btn.style.display = 'inline-block';
      } else {
        if (status) { status.style.color = '#4CAF50'; status.innerText = t('Alles aktuell.'); }
      }
    })
    .catch(function(e) {
      if (status) { status.style.color = '#e74c3c'; status.innerText = t('Fehler:') + ' ' + t(e.message); }
    });
}

function setUploadType(radio) {
  var form = document.getElementById('ota-upload-form');
  if (form) form.action = radio.value === 'fs' ? '/ota-upload-fs' : '/ota-upload';
}

function startFullUpdate() {
  var status = document.getElementById('online-update-status');
  var btn    = document.getElementById('full-update-btn');
  if (btn)    btn.disabled = true;
  if (status) { status.style.color = 'var(--brand)'; status.innerText = t('Update läuft... Gerät startet neu. Bitte warten.'); }
  api('/start-full-update', { method: 'POST' })
    .then(function(r) { return r.text().then(function(txt) { return { ok: r.ok, text: txt }; }); })
    .then(function(res) {
      // Text vom Automaten (deutsch = Uebersetzungs-Schluessel), z.B. 409 "Ausgabe laeuft gerade"
      if (status) {
        status.textContent = t(res.text);
        if (!res.ok) status.style.color = '#e74c3c';
      }
      if (!res.ok && btn) btn.disabled = false;
    })
    .catch(function(e) {
      if (status) { status.style.color = '#e74c3c'; status.innerText = t('Fehler:') + ' ' + t(e.message); }
      if (btn)    btn.disabled = false;
    });
}

function loadSalesLog() {
  api('/api/status')
    .then(function(r) { return r.json(); })
    .then(function(d) {
      var el;
      el = document.getElementById('sl-revenue');
      if (el) el.textContent = (d.totalRevenueEur || '0.00') + ' €';
      el = document.getElementById('sl-total-sales');
      if (el) el.textContent = d.totalSales !== undefined ? d.totalSales : '-';
      el = document.getElementById('sl-cashbox');
      if (el) el.textContent = (d.cashBoxEur || '0.00') + ' €';
    })
    .catch(function() {});
  api('/saleslog')
    .then(function(r) { return r.json(); })
    .then(function(data) {
      var tbody   = document.getElementById('sales-tbody');
      var empty   = document.getElementById('sales-empty');
      var slCash  = document.getElementById('sl-cash');
      var slCard  = document.getElementById('sl-card');
      var slLabel = document.getElementById('sl-count-label');
      if (!tbody) return;
      var cashCount = 0, cardCount = 0, manualCount = 0;
      (data || []).forEach(function(e) {
        // MIXED (Karte + Rest) zaehlt als Kartenverkauf; PICKUP (kostenlos) zaehlt gar nicht
        if (e.method === 'SUMUP' || e.method === 'MIXED') cardCount++;
        else if (e.method === 'MANUAL') manualCount++;
        else if (e.method !== 'PICKUP') cashCount++;
      });
      if (slCash) slCash.textContent = cashCount;
      if (slCard) slCard.textContent = cardCount;
      var slManual = document.getElementById('sl-manual');
      if (slManual) slManual.textContent = manualCount;
      if (slLabel) slLabel.textContent = data && data.length ? t('(%1 Einträge)').replace('%1', data.length) : '';
      if (!data || !data.length) { tbody.innerHTML=''; if(empty) empty.style.display='block'; return; }
      if (empty) empty.style.display = 'none';
      var BADGES = {
        SUMUP:  { label: 'Karte',       bg: 'rgba(0,180,120,0.15)',  color: '#00b478' },
        PICKUP: { label: 'Abholung',    bg: 'rgba(100,140,255,0.15)', color: '#5c8dff' },
        MIXED:  { label: 'Bar + Karte', bg: 'rgba(180,100,255,0.15)', color: '#b464ff' },
        MANUAL: { label: 'Gutschrift',  bg: 'rgba(160,160,160,0.15)', color: '#a0a0a0' },
        CASH:   { label: 'Bar',         bg: 'rgba(255,159,28,0.15)',  color: 'var(--brand)' }
      };
      var html = '';
      Array.prototype.slice.call(data).reverse().forEach(function(e, i) {
        var b = BADGES[e.method] || BADGES.CASH;
        var badgeLabel = t(b.label);
        var badge = '<span style="background:' + b.bg + ';color:' + b.color
          + ';padding:2px 10px;border-radius:12px;font-size:0.75rem;font-weight:700;">' + badgeLabel + '</span>';
        var bg = i%2===0?'rgba(255,255,255,0.025)':'transparent';
        html += '<tr style="border-bottom:1px solid var(--border);background:'+bg+';">'
          + '<td style="padding:8px 10px;font-size:0.83rem;color:var(--text-sec);">'+e.time+'</td>'
          + '<td style="padding:8px 10px;text-align:center;"><span style="background:rgba(255,255,255,0.08);border-radius:8px;padding:2px 9px;font-weight:700;">#'+e.slot+'</span></td>'
          + '<td style="padding:8px 10px;text-align:right;font-weight:700;color:var(--success);">'+e.price+' &euro;</td>'
          + '<td style="padding:8px 10px;text-align:center;">'+badge+'</td></tr>';
      });
      tbody.innerHTML = html;
    })
    .catch(function() {
      var tbody = document.getElementById('sales-tbody');
      if (tbody) tbody.innerHTML = '<tr><td colspan="4" style="padding:1rem;color:var(--danger);text-align:center;">' + t('Fehler beim Laden.') + '</td></tr>';
    });
}

var lastSlotsJson = '';

function loadDashboardData(isPoll) {
  api('/api/status' + (isPoll ? '?poll=1' : ''))
    .then(function(r) { return r.json(); })
    .then(function(data) {
      var el;
      el = document.getElementById('dyn-credit');
      if (el) el.textContent = data.creditEur || '-';
      el = document.getElementById('dyn-version');
      if (el) el.textContent = data.version || '-';
      el = document.getElementById('dyn-fs-version');
      if (el) el.textContent = data.fsVersion || '-';
      el = document.getElementById('dyn-uptime');
      if (el) el.textContent = data.uptime || '-';
      el = document.getElementById('dyn-ip');
      if (el) el.textContent = data.ip || '-';
      el = document.getElementById('dyn-ip-net');
      if (el) el.textContent = data.ip || '-';
      // Adresse ueber den Netzwerknamen (mDNS); aeltere Firmware ohne hostname -> nur IP
      var webAddr = data.hostname ? 'http://' + data.hostname + '.local' : '';
      document.querySelectorAll('.dyn-web-addr').forEach(function(a) {
        a.textContent = webAddr || '-';
        if (webAddr) a.setAttribute('href', webAddr + '/'); else a.removeAttribute('href');
      });
      renderWgStatus(data.wg);

      var heapKb = data.heapKb || 0;
      el = document.getElementById('dyn-heap');
      if (el) {
        el.textContent = heapKb;
        el.className = heapKb >= 60 ? 'stat-heap-ok' : (heapKb >= 30 ? 'stat-heap-warn' : 'stat-heap-crit');
      }
      el = document.getElementById('dyn-heap-min');
      if (el) el.textContent = data.minHeapKb || '-';
      el = document.getElementById('dyn-heap-block');
      if (el) {
        var blockKb = data.maxBlockKb || 0;
        el.textContent = blockKb || '-';
        // TLS (Telegram/SumUp/Update) braucht ~16-20 KB am Stueck
        el.className = blockKb >= 30 ? 'stat-heap-ok' : (blockKb >= 20 ? 'stat-heap-warn' : 'stat-heap-crit');
      }

      var cc = data.crashCount || 0;
      el = document.getElementById('dyn-crash-count');
      if (el) el.textContent = cc;
      el = document.getElementById('dyn-reset-val');
      if (el) {
        el.textContent = data.resetReason || '-';
        el.className = 'stat-val ' + (data.unexpectedReset ? 'stat-heap-crit' : 'stat-heap-ok');
      }
      el = document.getElementById('dyn-crash-reset');
      if (el) el.style.display = cc > 0 ? 'block' : 'none';

      el = document.getElementById('dyn-cashbox');
      if (el) el.textContent = data.cashBoxEur || '0.00';

      el = document.getElementById('dyn-nvs');
      if (el && data.nvsUsable) {
        var nvsPct = Math.round(data.nvsUsed * 100 / data.nvsUsable);
        el.textContent = nvsPct;
        el.className = nvsPct < 80 ? 'stat-heap-ok' : (nvsPct < 90 ? 'stat-heap-warn' : 'stat-heap-crit');
      }
      el = document.getElementById('dyn-nvs-error');
      if (el) {
        var nvsErr = data.nvsWriteErrors || 0;
        el.style.display = nvsErr > 0 ? 'block' : 'none';
        el.textContent = t('%1 Speicherfehler seit Neustart – Änderungen gehen verloren!').replace('%1', nvsErr);
      }

      // Hinweis-Balken, solange das Standard-Passwort aktiv ist
      el = document.getElementById('default-pw-banner');
      if (el) el.style.display = data.defaultPassword ? 'flex' : 'none';

      el = document.getElementById('cashslot-box');
      if (el) el.style.display = data.cashSlot > 0 ? 'block' : 'none';
      el = document.getElementById('dyn-cashslot');
      if (el) el.textContent = data.cashSlot || '-';

      if (data.slots) {
        var avail = 0;
        data.slots.forEach(function(s) { if (s.available && !s.locked && !s.cash) avail++; });
        el = document.getElementById('dyn-slots');
        if (el) el.textContent = avail + '/' + (data.activeSlots || data.slots.length);
      }

      var grid = document.getElementById('slots-grid');
      // Kacheln nur neu aufbauen, wenn sich etwas geaendert hat (sonst geht evtl. ein Klick verloren)
      var slotsJson = JSON.stringify(data.slots || []);
      if (grid && data.slots && (slotsJson !== lastSlotsJson || !grid.children.length)) {
        lastSlotsJson = slotsJson;
        var h = '';
        data.slots.forEach(function(s, i) {
          if (s.cash) {
            // Geldfach: keine Verkaufs-Bedienelemente, Oeffnen nur ueber das Passwort-Feld oben
            h += '<div class="slot-card">'
               + '<div class="slot-header">'
               + '<div><div class="slot-title">' + t('Fach #%1').replace('%1', i + 1) + '</div>'
               + '<div class="slot-price">Geldfach</div></div>'
               + '<span class="badge b-lock">Geldfach</span>'
               + '</div></div>';
            return;
          }
          var bc = s.locked ? 'b-lock' : (s.available ? 'b-ok' : 'b-empty');
          var st = s.locked ? 'Gesperrt' : (s.available ? 'Bereit' : 'Leer');
          var li = s.locked ? '<svg class="ico"><use href="#i19"/></svg>' : '<svg class="ico"><use href="#i34"/></svg>';
          var priceOrType = s.pickup ? 'Abholfach' : (s.price + ' €');
          h += '<div class="slot-card">'
             + '<div class="slot-header">'
             + '<div><div class="slot-title">' + t('Fach #%1').replace('%1', i + 1) + '</div>'
             + '<div class="slot-price">' + priceOrType + '</div></div>'
             + '<span class="badge ' + bc + '">' + st + '</span>'
             + '</div>'
             + '<div class="slot-controls">'
             + '<form action="/toggleslotlock" method="post" style="display:contents;">'
             + '<input type="hidden" name="slot" value="' + i + '">'
             + '<button type="submit" class="icon-btn" title="Sperren/Entsperren">' + li + '</button></form>'
             + '<form action="/triggerrelay" method="post" style="display:contents;">'
             + '<input type="hidden" name="slot" value="' + i + '">'
             + '<button type="submit" class="icon-btn btn-test" title="Relais Test"><svg class="ico"><use href="#i33"/></svg></button></form>'
             + '<form action="/refill" method="post" style="display:contents;">'
             + '<input type="hidden" name="slot" value="' + i + '">'
             + '<button type="submit" class="icon-btn btn-refill" title="Auffüllen"><svg class="ico"><use href="#i35"/></svg></button></form>'
             + '</div></div>';
        });
        grid.innerHTML = h;
        translateDom(grid);
      }
    })
    .catch(function(e) { console.error('loadDashboardData error:', e); });
}

var ICON_SUN  = '<svg><use href="#i36"/></svg>';
var ICON_MOON = '<svg><use href="#i37"/></svg>';

function applyTheme(light) {
  document.documentElement.classList.toggle('light', light);
  var btn = document.getElementById('theme-toggle');
  if (btn) btn.innerHTML = (light ? ICON_MOON : ICON_SUN) + ' ' + t(light ? 'Dunkel' : 'Hell');
}

function toggleTheme() {
  var next = !document.documentElement.classList.contains('light');
  try { localStorage.setItem('hanimat-theme', next ? 'light' : 'dark'); } catch(e) {}
  applyTheme(next);
}

function bindAll() {
  document.querySelectorAll('[data-go]').forEach(function(btn) {
    btn.onclick = function() { navTo(btn.dataset.go); };
  });
  document.querySelectorAll('[data-action]').forEach(function(el) {
    el.onclick = function() {
      var act = el.dataset.action;
      if (act === 'toggle-menu')       toggleSidebar();
      else if (act === 'apply-bulk')   applyBulk();
      else if (act === 'set-net')      applyNetMode(el.dataset.mode === 'static');
      else if (act === 'check-update') checkUpdate();
      else if (act === 'full-update')  startFullUpdate();
      else if (act === 'log-pause')    toggleLogPause(el);
      else if (act === 'log-copy')     copyLog(el.dataset.target);
      else if (act === 'copy-text')    copyText(el.dataset.target, 'In die Zwischenablage kopiert.');
      else if (act === 'go-password')  navTo('password-config', true);
      else if (act === 'backup-download') backupDownload();
      else if (act === 'backup-restore')  backupRestore(el);
    };
  });
  document.querySelectorAll('.info-icon').forEach(function(icon) {
    icon.onclick = function(e) { if (e) e.stopPropagation(); icon.classList.toggle('open'); };
  });

  try { applyTheme(localStorage.getItem('hanimat-theme') === 'light'); } catch(e) {}
  var themeBtn = document.getElementById('theme-toggle');
  if (themeBtn) themeBtn.onclick = toggleTheme;

  // Ein Listener fuer alle Formulare - auch fuer die, die app.js spaeter erzeugt (Fach-Kacheln)
  document.addEventListener('submit', function(e) { submitForm(e.target, e); });

  var hash = window.location.hash.substring(1);
  navTo(hash || 'dashboard', true);
  // Vor/Zurueck im Browser bzw. Link mit #seite: passende Seite anzeigen
  window.addEventListener('hashchange', function() { navTo(window.location.hash.substring(1) || 'dashboard', true); });
  if (document.getElementById('log-output')) setInterval(loadLogs, 3000);
  // Uebersicht (und Netzwerk-Seite: IP, Fernzugriff-Status) alle 10 s aktualisieren - nur wenn
  // sichtbar (Tab im Vordergrund, Seite offen)
  setInterval(function() {
    if (document.visibilityState !== 'visible') return;
    var shown = ['dashboard', 'network-config'].some(function(id) {
      var p = document.getElementById(id);
      return p && p.style.display !== 'none';
    });
    if (shown) loadDashboardData(true);
  }, 10000);
  loadDashboardData();
  loadLanguage();
}

if (document.readyState === 'loading') {
  document.addEventListener('DOMContentLoaded', bindAll);
} else {
  bindAll();
}
})();
