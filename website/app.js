(function () {
  "use strict";

  const FILE_ORDER = ["overview", "Makefile", "include/utils.h", "src/utils.c", "src/main.c"];

  const state = {
    activeFile: "overview",
    activeTag: "all",
    selectedLineKey: null,
    activeSectionId: null,
    theme: localStorage.getItem("rp_theme") || "dark"
  };

  document.documentElement.setAttribute("data-theme", state.theme);

  const els = {
    fileTabs: document.getElementById("file-tabs"),
    filterBar: document.getElementById("filter-bar"),
    filterStats: document.getElementById("filter-stats"),
    sidebarTitle: document.getElementById("sidebar-title"),
    sidebarList: document.getElementById("sidebar-list"),
    coveragePill: document.getElementById("coverage-pill"),
    content: document.getElementById("content"),
    searchInput: document.getElementById("search-input"),
    clearSearch: document.getElementById("clear-search"),
    jumpInput: document.getElementById("jump-input"),
    jumpBtn: document.getElementById("jump-btn"),
    themeToggle: document.getElementById("theme-toggle"),
    searchModal: document.getElementById("search-modal"),
    searchModalTitle: document.getElementById("search-modal-title"),
    searchModalBody: document.getElementById("search-modal-body"),
    closeSearchModal: document.getElementById("close-search-modal")
  };

  function escHtml(s) {
    return String(s)
      .replace(/&/g, "&amp;")
      .replace(/</g, "&lt;")
      .replace(/>/g, "&gt;");
  }

  function formatProse(text) {
    // Convert backtick `code` spans safely
    return escHtml(text).replace(/`([^`]+)`/g, '<code class="doc-code-inline">$1</code>');
  }

  const C_KEYWORDS = new Set([
    "if", "else", "for", "while", "do", "switch", "case", "default", "break",
    "continue", "return", "typedef", "struct", "enum", "static", "const",
    "sizeof", "void", "true", "false"
  ]);

  const C_TYPES = new Set([
    "int", "char", "float", "double", "long", "short", "bool", "size_t",
    "time_t", "FILE", "MEVENT", "mmask_t", "attr_t", "cJSON", "date", "salle",
    "reservation", "stat_salle", "modele_regression", "ThemeId", "LigneCA", "LignePrev"
  ]);

  function highlightLine(code, fileKey) {
    if (!code) return "&nbsp;";
    if (fileKey === "Makefile") {
      const trimmed = code.trimStart();
      if (trimmed.startsWith("#")) return '<span class="syn-com">' + escHtml(code) + "</span>";
      const eqIdx = code.indexOf("=");
      if (eqIdx > 0 && !code.startsWith("\t")) {
        return '<span class="syn-type">' + escHtml(code.slice(0, eqIdx)) + '</span>=' +
               '<span class="syn-str">' + escHtml(code.slice(eqIdx + 1)) + "</span>";
      }
      if (!code.startsWith("\t") && code.includes(":")) {
        const colIdx = code.indexOf(":");
        return '<span class="syn-fn">' + escHtml(code.slice(0, colIdx)) + '</span>:' +
               '<span class="syn-kw">' + escHtml(code.slice(colIdx + 1)) + "</span>";
      }
      return escHtml(code).replace(/\$\(([^)]+)\)/g, '<span class="syn-prep">$($1)</span>');
    }

    const trimmed = code.trimStart();
    if (trimmed.startsWith("#")) {
      return '<span class="syn-prep">' + escHtml(code) + "</span>";
    }

    let out = "";
    let i = 0;
    const n = code.length;
    while (i < n) {
      // Line comment
      if (code[i] === "/" && code[i + 1] === "/") {
        out += '<span class="syn-com">' + escHtml(code.slice(i)) + "</span>";
        break;
      }
      // Block comment on single line or partial
      if (code[i] === "/" && code[i + 1] === "*") {
        const end = code.indexOf("*/", i + 2);
        const slice = end === -1 ? code.slice(i) : code.slice(i, end + 2);
        out += '<span class="syn-com">' + escHtml(slice) + "</span>";
        i += slice.length;
        continue;
      }
      // String literal
      if (code[i] === '"' || code[i] === "'") {
        const quote = code[i];
        let j = i + 1;
        while (j < n) {
          if (code[j] === "\\") { j += 2; continue; }
          if (code[j] === quote) { j++; break; }
          j++;
        }
        out += '<span class="syn-str">' + escHtml(code.slice(i, j)) + "</span>";
        i = j;
        continue;
      }
      // Number
      if (/[0-9]/.test(code[i]) && (i === 0 || !/[A-Za-z0-9_]/.test(code[i - 1]))) {
        let j = i;
        while (j < n && /[0-9a-fA-FxX.fFeE+-]/.test(code[j])) {
          if ((code[j] === "+" || code[j] === "-") && code[j - 1] !== "e" && code[j - 1] !== "E") break;
          j++;
        }
        out += '<span class="syn-num">' + escHtml(code.slice(i, j)) + "</span>";
        i = j;
        continue;
      }
      // Identifier
      if (/[A-Za-z_]/.test(code[i])) {
        let j = i + 1;
        while (j < n && /[A-Za-z0-9_]/.test(code[j])) j++;
        const word = code.slice(i, j);
        if (C_KEYWORDS.has(word)) {
          out += '<span class="syn-kw">' + escHtml(word) + "</span>";
        } else if (C_TYPES.has(word)) {
          out += '<span class="syn-type">' + escHtml(word) + "</span>";
        } else if (code[j] === "(") {
          out += '<span class="syn-fn">' + escHtml(word) + "</span>";
        } else {
          out += escHtml(word);
        }
        i = j;
        continue;
      }
      out += escHtml(code[i]);
      i++;
    }
    return out;
  }

  function renderTags(tags) {
    if (!tags || !tags.length) return "";
    return '<span class="doc-tags">' +
      tags.map((t) => `<span class="tag-pill tag-${escHtml(t)}">${escHtml(t)}</span>`).join("") +
      "</span>";
  }

  function getDocStats() {
    const files = window.CODE_DOCS.files;
    let totalLines = 0;
    let totalSections = 0;
    const perFile = {};
    for (const key of Object.keys(files)) {
      const f = files[key];
      totalLines += f.lines.length;
      totalSections += f.sections.length;
      perFile[key] = { lines: f.lines.length, sections: f.sections.length };
    }
    return { totalLines, totalSections, perFile };
  }

  function renderOverviewSidebar() {
    els.sidebarTitle.textContent = "Architecture Topics";
    els.coveragePill.textContent = "3,794 / 3,794 Lines";
    const topics = [
      { id: "ov-summary", title: "1. Project Architecture", meta: "4 files · 3,794 lines" },
      { id: "ov-structs", title: "2. C Data Structures", meta: "7 structs · 4 enums" },
      { id: "ov-tui", title: "3. ncurses TUI Map", meta: "8 screens · 3 themes" },
      { id: "ov-ols", title: "4. OLS Regression Math", meta: "Interactive sandbox" },
      { id: "ov-io", title: "5. JSON & Invoice I/O", meta: "cJSON + factures/*.txt" },
      { id: "ov-audit", title: "6. Minute Code Audit", meta: "Observed edge cases" }
    ];
    els.sidebarList.innerHTML = topics.map((t, idx) => `
      <button class="nav-item ${idx === 0 ? "active" : ""}" data-ov-target="${t.id}">
        <span class="nav-item-title">${escHtml(t.title)}</span>
        <span class="nav-item-meta"><span>${escHtml(t.meta)}</span></span>
      </button>
    `).join("");

    els.sidebarList.querySelectorAll("[data-ov-target]").forEach((btn) => {
      btn.addEventListener("click", () => {
        els.sidebarList.querySelectorAll(".nav-item").forEach((b) => b.classList.remove("active"));
        btn.classList.add("active");
        const el = document.getElementById(btn.dataset.ovTarget);
        if (el) el.scrollIntoView({ behavior: "smooth", block: "start" });
      });
    });
  }

  function renderOverviewContent() {
    const stats = getDocStats();
    els.content.innerHTML = `
      <section class="hero-card" id="ov-summary">
        <h1>RESERVA PRO — Complete Line-by-Line C Code Atlas</h1>
        <p>
          Every single line of this meeting-room reservation, billing, analytics, and OLS revenue-forecasting system is documented below in minute detail.
          Switch to any source file tab above or click any section link to inspect exact C syntax, pointer/memory ownership, <code>ncurses</code> drawing coordinates, <code>cJSON</code> AST traversal, and statistical mathematics.
        </p>
        <div class="stats-grid">
          <div class="stat-box"><div class="stat-val">${stats.totalLines.toLocaleString()}</div><div class="stat-lbl">Documented Source Lines (100%)</div></div>
          <div class="stat-box"><div class="stat-val">${stats.perFile["Makefile"]?.lines || 13}</div><div class="stat-lbl">Makefile (gcc + flags + linking)</div></div>
          <div class="stat-box"><div class="stat-val">${stats.perFile["include/utils.h"]?.lines || 108}</div><div class="stat-lbl">include/utils.h (types &amp; API)</div></div>
          <div class="stat-box"><div class="stat-val">${stats.perFile["src/utils.c"]?.lines || 822}</div><div class="stat-lbl">src/utils.c (JSON, Billing, Stats, OLS)</div></div>
          <div class="stat-box"><div class="stat-val">${stats.perFile["src/main.c"]?.lines || 2851}</div><div class="stat-lbl">src/main.c (ncurses Dashboard &amp; 8 Screens)</div></div>
        </div>
      </section>

      <div class="overview-grid">
        <section class="panel-card" id="ov-structs">
          <h2>2. Core C Data Structures <span class="badge-accent">include/utils.h + src/main.c</span></h2>
          <table class="struct-table">
            <thead><tr><th>Type</th><th>Fields &amp; Purpose</th><th>Defined</th></tr></thead>
            <tbody>
              <tr>
                <td class="mono">date</td>
                <td><span class="mono">jour, enum mois (1..12), annee, heures, minutes, secondes</span>. Represents both calendar date and wall-clock time for start/end bounds.</td>
                <td><a href="#include/utils.h:6">utils.h:6-14</a></td>
              </tr>
              <tr>
                <td class="mono">salle</td>
                <td><span class="mono">nom[100], capacite, tarif_horaire (float), equipements[255], enum statut (LIBRE=0, RESERVEE=1)</span>. Loaded from <span class="mono">data/salles.json</span>.</td>
                <td><a href="#include/utils.h:16">utils.h:16-25</a></td>
              </tr>
              <tr>
                <td class="mono">reservation</td>
                <td><span class="mono">id_reservation, nom_client[100], nom_salle_reservation[100], date_debut, date_fin, nb_personnes, tarif, enum statut_reservation (EN_COURS=1, ACHEVEE=2)</span>.</td>
                <td><a href="#include/utils.h:27">utils.h:27-39</a></td>
              </tr>
              <tr>
                <td class="mono">stat_salle</td>
                <td><span class="mono">nom_salle[100], nb_reservations, ca_total</span>. Sortable aggregation record allocated by <span class="mono">calculer_salles_populaires</span>.</td>
                <td><a href="#include/utils.h:41">utils.h:41-45</a></td>
              </tr>
              <tr>
                <td class="mono">modele_regression</td>
                <td><span class="mono">nom_salle[100], a (slope), b (intercept), r2, t_min, nb_mois, valide</span>. OLS linear model per room.</td>
                <td><a href="#include/utils.h:47">utils.h:47-55</a></td>
              </tr>
              <tr>
                <td class="mono">LigneCA / LignePrev</td>
                <td>UI-local view models in <span class="mono">src/main.c</span> used with <span class="mono">qsort</span> comparators for screens 5 and 8.</td>
                <td><a href="#src/main.c:1704">main.c:1704</a> / <a href="#src/main.c:2227">2227</a></td>
              </tr>
            </tbody>
          </table>
        </section>

        <section class="panel-card" id="ov-io">
          <h2>5. Persistence &amp; Document Flow <span class="badge-accent">cJSON + stdio</span></h2>
          <ul>
            <li><strong>Startup Read (<a href="#src/main.c:2523">main.c:2523-2535</a>):</strong> <span class="mono">charger_salles("data/salles.json", &amp;salles)</span> (with fallback to <span class="mono">data/salles_mathematiciens.json</span>) and <span class="mono">charger_reservations("data/reservations.json", &amp;reservations)</span> call <span class="mono">read_data()</span> to load whole files into heap buffers, parse via <span class="mono">cJSON_Parse</span>, and populate <span class="mono">calloc</span>-allocated arrays.</li>
            <li><strong>Reservation Creation (<a href="#src/utils.c:11">utils.c:11-66</a> &amp; <a href="#src/main.c:1289">main.c:1289</a>):</strong> Wizard validates capacity (<span class="mono">verifier_capacite</span>), date syntax (<span class="mono">parse_date</span>), chronological order (<span class="mono">comparer_dates</span>), overlap against <span class="mono">EN_COURS</span> bookings (<span class="mono">verifier_chevauchement_reservations</span>), and hourly fee (<span class="mono">calculer_tarif</span>). On confirmation, <span class="mono">creer_reservation</span> re-reads JSON, appends object, pretty-prints with <span class="mono">cJSON_Print</span>, writes <span class="mono">data/reservations.json</span>, and UI reloads array from disk.</li>
            <li><strong>Invoice Generation (<a href="#src/utils.c:386">utils.c:386-473</a>):</strong> Creates <span class="mono">factures/</span> (<span class="mono">mkdir("factures", 0755)</span>) and writes <span class="mono">factures/facture_&lt;ID&gt;.txt</span> computing <span class="mono">TVA = 18%</span> and <span class="mono">TTC = HT + TVA</span>, then <span class="mono">afficher_apercu_facture</span> previews it inside a scrollable ncurses modal card.</li>
          </ul>
        </section>
      </div>

      <section class="panel-card" id="ov-tui" style="margin-bottom: 22px;">
        <h2>3. ncurses Screen Geometry &amp; Coordinate Map <span class="badge-accent">stdscr layout</span></h2>
        <p>Every screen in <span class="mono">src/main.c</span> draws onto <span class="mono">stdscr</span> using <code>getmaxyx(stdscr, max_y, max_x)</code>. Below is the exact coordinate architecture of the Main Dashboard (<code>main()</code>):</p>
        <div class="screen-sim">
          <div class="sim-header">
            <span>◆ RESERVA PRO | TABLEAU DE BORD PRINCIPAL</span>
            <span>[T] Ocean &nbsp; 06/12/2026 17:59</span>
          </div>
          <div class="sim-sub">Row 1 (y=1): Systeme de Gestion &amp; Prevision des Salles | Salles: 50 | Reservations: ...</div>
          <div class="sim-kpis">
            <div class="sim-kpi"><div class="sim-kpi-title">SALLES (y=3, h=5)</div><div>50 salles</div><div style="color:#34d399">libres count</div></div>
            <div class="sim-kpi"><div class="sim-kpi-title">RESERVATIONS</div><div>total count</div><div style="color:#fbbf24">EN_COURS count</div></div>
            <div class="sim-kpi"><div class="sim-kpi-title">CA CUMULE</div><div style="color:#34d399">... DT</div><div style="color:#94a3b8">HT global</div></div>
            <div class="sim-kpi" style="border-color:#facc15"><div class="sim-kpi-title" style="color:#facc15">TOP SALLE</div><div style="color:#facc15">top[0].nom_salle</div><div style="color:#94a3b8">res. count</div></div>
          </div>
          <div class="sim-body">
            <div class="sim-box">
              <strong style="color:#38bdf8">NAVIGATION PRINCIPALE (menu_x=2, menu_w=48..58)</strong>
              <div style="margin-top:6px; color:#cbd5e1">
                &gt; [1] Catalogue des salles<br/>
                &nbsp;&nbsp;[2] Gestion des reservations<br/>
                &nbsp;&nbsp;[3] Nouvelle reservation<br/>
                &nbsp;&nbsp;[4] Generer une facture (.txt)<br/>
                &nbsp;&nbsp;[5..8] Analytics &amp; OLS Forecast<br/>
                &nbsp;&nbsp;[9] Quitter l'application
              </div>
            </div>
            <div class="sim-box">
              <strong style="color:#38bdf8">APERCU DU MODULE (desc_h=8) + TOP 3 (CP_GOLD)</strong>
              <div style="margin-top:6px; color:#94a3b8">
                Word-wrapped description of <code>options[selection]</code> (lines 2722-2737), followed by ranked Top 3 podium using <code>CP_GOLD</code>, <code>CP_SILVER</code>, <code>CP_BRONZE</code>.
              </div>
            </div>
          </div>
          <div class="sim-footer">
            <span>y = max_y - 1: [HAUT/BAS] Naviguer | [1-9 / ENTREE / Clic] Ouvrir | [T] Changer theme</span>
            <span style="background:#dc2626;color:#fff;padding:0 6px;">[ QUITTER (9) ]</span>
          </div>
        </div>
      </section>

      <section class="panel-card" id="ov-ols" style="margin-bottom: 22px;">
        <h2>4. Interactive OLS Linear Regression Sandbox <span class="badge-accent">utils.c:658-783</span></h2>
        <p>
          Explore the exact Ordinary Least Squares math implemented in <code>entrainer_regression_salle()</code> and <code>predire_ca_salle()</code>.
          Each month is mapped to a continuous integer index <code>t = annee * 12 + (mois - 1)</code>, shifted to <code>x = t - t_min</code> (so <code>k = 0..nb_mois-1</code>).
        </p>
        <div class="ols-controls">
          <label>Monthly revenues (comma-separated DT): <input id="ols-series" style="width:260px" value="250, 320, 410, 390, 520, 610" /></label>
          <label>Target offset x: <input id="ols-x" type="number" value="6" min="0" max="36" /></label>
        </div>
        <div id="ols-output" class="meta-chip mono"></div>
      </section>

      <section class="panel-card" id="ov-audit">
        <h2>6. Subtle Details &amp; Edge Cases Observed Directly in Source</h2>
        <ul>
          <li><strong>Timeline Window in <code>entrainer_regression_salle</code> (<a href="#src/utils.c:676">utils.c:676-692</a>):</strong> The loop finding <code>t_min</code> and <code>t_max</code> scans <em>all</em> reservations across every room (not just <code>nom_salle</code>), intentionally aligning every room onto the same global month window <code>[t_min..t_max]</code> with <code>0.0</code> revenue in inactive months.</li>
          <li><strong>Invoice Tax Rate Evolution (<a href="#src/utils.c:436">utils.c:436,466</a> vs <code>factures/facture_1.txt</code>):</strong> Current code computes <code>tva = montant_ht * 0.18f</code> and prints <code>TVA (18%%)</code> (matching <a href="#src/main.c:1024">main.c:1024</a> &amp; <a href="#src/main.c:1440">1440</a>), whereas the pre-existing sample file <code>factures/facture_1.txt</code> still has an older label <code>TVA (19%)</code> with 18% arithmetic (<code>397.50 * 0.18 = 71.55</code>).</li>
          <li><strong>Theme Button Hit-Testing (<a href="#src/main.c:398">main.c:398-403</a> vs <a href="#src/main.c:376">376-377</a>):</strong> <code>clic_sur_theme</code> checks <code>ev-&gt;x &gt;= max_x - 36 &amp;&amp; ev-&gt;x &lt;= max_x - 18</code>, which tightly brackets the dynamic <code>pos_theme</code> position (clock width 16 + 2 margin + badge width ~13).</li>
          <li><strong>Non-Terminated <code>strncpy</code> Guarded by <code>memset</code>/<code>calloc</code>:</strong> In <a href="#src/main.c:1312">main.c:1312</a> and <a href="#src/main.c:1740">1740</a>, <code>strncpy(..., sizeof(dst) - 1)</code> omits an explicit trailing <code>'\0'</code> assignment, which remains safe only because the destination struct was zeroed beforehand via <code>memset</code> or <code>calloc</code>.</li>
          <li><strong><code>date_vers_timestamp</code> DST Setting (<a href="#src/utils.c:355">utils.c:355</a>):</strong> Setting <code>t.tm_isdst = -1</code> tells <code>mktime()</code> to query the local timezone database for Daylight Saving Time rather than assuming standard time.</li>
        </ul>
      </section>
    `;

    bindOlsSandbox();
  }

  function bindOlsSandbox() {
    const seriesInput = document.getElementById("ols-series");
    const xInput = document.getElementById("ols-x");
    const out = document.getElementById("ols-output");
    if (!seriesInput || !xInput || !out) return;

    function recalc() {
      const y = seriesInput.value.split(",").map((v) => parseFloat(v.trim())).filter((v) => !Number.isNaN(v));
      const nb = y.length;
      if (nb < 2) {
        out.textContent = "valide = false (requires at least 2 months, matching utils.c:695)";
        return;
      }
      let sx = 0, sy = 0;
      for (let k = 0; k < nb; k++) { sx += k; sy += y[k]; }
      const xm = sx / nb, ym = sy / nb;
      let num = 0, den = 0;
      for (let k = 0; k < nb; k++) {
        const dx = k - xm, dy = y[k] - ym;
        num += dx * dy;
        den += dx * dx;
      }
      const a = num / den;
      const b = ym - a * xm;
      let ssTot = 0, ssRes = 0;
      for (let k = 0; k < nb; k++) {
        const yhat = a * k + b;
        ssRes += (y[k] - yhat) ** 2;
        ssTot += (y[k] - ym) ** 2;
      }
      let r2 = ssTot > 1e-9 ? 1 - ssRes / ssTot : 0;
      if (r2 < 0) r2 = 0;
      if (r2 > 1) r2 = 1;
      const xc = parseFloat(xInput.value) || 0;
      let pred = a * xc + b;
      if (pred < 0) pred = 0;
      out.innerHTML =
        `nb_mois = ${nb} | x_moy = ${xm.toFixed(2)} | y_moy = ${ym.toFixed(2)} DT<br/>` +
        `a (slope) = ${a >= 0 ? "+" : ""}${a.toFixed(4)} DT/month | b (intercept) = ${b.toFixed(2)} DT | R² = ${(r2 * 100).toFixed(2)}%<br/>` +
        `predire_ca_salle(x=${xc}) = max(0, a*x + b) = <strong>${pred.toFixed(2)} DT</strong>`;
    }

    seriesInput.addEventListener("input", recalc);
    xInput.addEventListener("input", recalc);
    recalc();
  }

  function renderFileSidebar(fileObj) {
    els.sidebarTitle.textContent = fileObj.path;
    els.coveragePill.textContent = `${fileObj.lines.length} / ${fileObj.lines.length} lines`;
    els.sidebarList.innerHTML = fileObj.sections.map((sec, idx) => `
      <button class="nav-item ${sec.id === state.activeSectionId || (!state.activeSectionId && idx === 0) ? "active" : ""}" data-sec-id="${escHtml(sec.id)}">
        <span class="nav-item-title">${escHtml(sec.title)}</span>
        <span class="nav-item-meta">
          <span>L${sec.start}–L${sec.end}</span>
          <span>${sec.end - sec.start + 1} lines</span>
        </span>
      </button>
    `).join("");

    els.sidebarList.querySelectorAll("[data-sec-id]").forEach((btn) => {
      btn.addEventListener("click", () => {
        state.activeSectionId = btn.dataset.secId;
        els.sidebarList.querySelectorAll(".nav-item").forEach((b) => b.classList.remove("active"));
        btn.classList.add("active");
        const secEl = document.getElementById("sec-" + btn.dataset.secId);
        if (secEl) secEl.scrollIntoView({ behavior: "smooth", block: "start" });
      });
    });
  }

  function renderFileContent(fileObj) {
    const tag = state.activeTag;
    let visibleCount = 0;
    const totalCount = fileObj.lines.length;

    const sectionsHtml = fileObj.sections.map((sec) => {
      const slice = fileObj.lines.slice(sec.start - 1, sec.end);
      const filtered = tag === "all" ? slice : slice.filter((l) => l.tags && l.tags.includes(tag));
      visibleCount += filtered.length;
      if (tag !== "all" && filtered.length === 0) return "";

      const rowsHtml = filtered.map((lineObj) => {
        const key = `${fileObj.path}:${lineObj.n}`;
        const isSel = state.selectedLineKey === key;
        const isGotcha = lineObj.tags && lineObj.tags.includes("gotcha");
        return `
          <tr class="code-row ${isSel ? "selected-row" : ""} ${isGotcha ? "gotcha-row" : ""}" id="line-${lineObj.n}" data-line="${lineObj.n}">
            <td class="ln-cell">${lineObj.n}</td>
            <td class="code-cell">${highlightLine(lineObj.code, fileObj.path)}</td>
            <td class="doc-cell">${formatProse(lineObj.doc)}${renderTags(lineObj.tags)}</td>
          </tr>
        `;
      }).join("");

      const metaChips = [];
      if (sec.signature) metaChips.push(`<div class="meta-chip"><strong>Signature / Construct</strong><span class="mono">${escHtml(sec.signature)}</span></div>`);
      if (sec.params) metaChips.push(`<div class="meta-chip"><strong>Parameters &amp; State</strong>${formatProse(sec.params)}</div>`);
      if (sec.returns) metaChips.push(`<div class="meta-chip"><strong>Returns / Side Effects</strong>${formatProse(sec.returns)}</div>`);

      return `
        <section class="section-block" id="sec-${escHtml(sec.id)}">
          <div class="section-header">
            <h2 class="section-title">${escHtml(sec.title)}</h2>
            <span class="section-range">Lines ${sec.start} – ${sec.end} (${sec.end - sec.start + 1} lines)</span>
          </div>
          <div class="section-summary">
            <div>${formatProse(sec.summary)}</div>
            ${metaChips.length ? `<div class="section-meta-grid">${metaChips.join("")}</div>` : ""}
          </div>
          <table class="line-table">
            <tbody>${rowsHtml}</tbody>
          </table>
        </section>
      `;
    }).join("");

    els.filterStats.textContent = `Showing ${visibleCount} of ${totalCount} lines`;

    els.content.innerHTML = `
      <div class="file-banner">
        <h1>${escHtml(fileObj.path)}</h1>
        <p>${formatProse(fileObj.description)}</p>
      </div>
      ${sectionsHtml || '<div class="panel-card">No lines in this file match the selected tag filter.</div>'}
    `;

    els.content.querySelectorAll(".code-row").forEach((row) => {
      row.addEventListener("click", () => {
        const ln = Number(row.dataset.line);
        selectLine(fileObj.path, ln, false);
      });
    });
  }

  function selectLine(fileKey, lineNum, scroll) {
    state.selectedLineKey = `${fileKey}:${lineNum}`;
    history.replaceState(null, "", `#${fileKey}:${lineNum}`);
    els.content.querySelectorAll(".selected-row").forEach((r) => r.classList.remove("selected-row"));
    const row = document.getElementById(`line-${lineNum}`);
    if (row) {
      row.classList.add("selected-row");
      if (scroll) row.scrollIntoView({ behavior: "smooth", block: "center" });
    }
  }

  function switchFile(fileKey, targetLine) {
    state.activeFile = fileKey;
    state.activeSectionId = null;

    els.fileTabs.querySelectorAll(".file-tab").forEach((btn) => {
      btn.classList.toggle("active", btn.dataset.file === fileKey);
    });

    if (fileKey === "overview") {
      els.filterBar.hidden = true;
      renderOverviewSidebar();
      renderOverviewContent();
      if (!targetLine) history.replaceState(null, "", "#overview");
    } else {
      const fileObj = window.CODE_DOCS.files[fileKey];
      if (!fileObj) return;
      els.filterBar.hidden = false;
      renderFileSidebar(fileObj);
      renderFileContent(fileObj);
      if (targetLine) {
        selectLine(fileKey, targetLine, true);
      } else {
        window.scrollTo({ top: 0 });
      }
    }
  }

  function runGlobalSearch(query) {
    const q = query.trim().toLowerCase();
    els.clearSearch.hidden = !q;
    if (!q) {
      els.searchModal.hidden = true;
      return;
    }

    const hits = [];
    const maxHits = 120;
    for (const fileKey of FILE_ORDER) {
      if (fileKey === "overview") continue;
      const f = window.CODE_DOCS.files[fileKey];
      if (!f) continue;
      for (const l of f.lines) {
        const hay = `${fileKey}:${l.n} ${l.code} ${l.doc}`.toLowerCase();
        if (hay.includes(q)) {
          hits.push({ file: fileKey, line: l });
          if (hits.length >= maxHits) break;
        }
      }
      if (hits.length >= maxHits) break;
    }

    els.searchModalTitle.textContent = `Search "${query}" — ${hits.length}${hits.length >= maxHits ? "+" : ""} match(es)`;
    if (!hits.length) {
      els.searchModalBody.innerHTML = '<div class="panel-card">No matching lines or explanations found.</div>';
    } else {
      els.searchModalBody.innerHTML = hits.map((h) => `
        <div class="search-hit" data-hit-file="${escHtml(h.file)}" data-hit-line="${h.line.n}">
          <div class="search-hit-head">
            <span>${escHtml(h.file)} : line ${h.line.n}</span>
            <span>${renderTags(h.line.tags)}</span>
          </div>
          <div class="search-hit-code">${highlightLine(h.line.code, h.file)}</div>
          <div class="search-hit-doc">${formatProse(h.line.doc)}</div>
        </div>
      `).join("");

      els.searchModalBody.querySelectorAll(".search-hit").forEach((el) => {
        el.addEventListener("click", () => {
          els.searchModal.hidden = true;
          state.activeTag = "all";
          document.querySelectorAll(".tag-filter").forEach((b) => b.classList.toggle("active", b.dataset.tag === "all"));
          switchFile(el.dataset.hitFile, Number(el.dataset.hitLine));
        });
      });
    }
    els.searchModal.hidden = false;
  }

  // Event Listeners
  els.fileTabs.addEventListener("click", (e) => {
    const btn = e.target.closest(".file-tab");
    if (!btn) return;
    switchFile(btn.dataset.file);
  });

  document.querySelectorAll(".tag-filter").forEach((btn) => {
    btn.addEventListener("click", () => {
      state.activeTag = btn.dataset.tag;
      document.querySelectorAll(".tag-filter").forEach((b) => b.classList.remove("active"));
      btn.classList.add("active");
      if (state.activeFile !== "overview") {
        renderFileContent(window.CODE_DOCS.files[state.activeFile]);
      }
    });
  });

  let searchTimer = null;
  els.searchInput.addEventListener("input", () => {
    clearTimeout(searchTimer);
    searchTimer = setTimeout(() => runGlobalSearch(els.searchInput.value), 140);
  });

  els.clearSearch.addEventListener("click", () => {
    els.searchInput.value = "";
    els.clearSearch.hidden = true;
    els.searchModal.hidden = true;
  });

  els.closeSearchModal.addEventListener("click", () => {
    els.searchModal.hidden = true;
  });

  els.searchModal.addEventListener("click", (e) => {
    if (e.target === els.searchModal) els.searchModal.hidden = true;
  });

  function doJump() {
    const ln = parseInt(els.jumpInput.value, 10);
    if (!ln || ln < 1) return;
    if (state.activeFile === "overview") {
      switchFile("src/main.c", ln);
    } else {
      const f = window.CODE_DOCS.files[state.activeFile];
      const clamped = Math.min(ln, f.lines.length);
      selectLine(state.activeFile, clamped, true);
    }
  }

  els.jumpBtn.addEventListener("click", doJump);
  els.jumpInput.addEventListener("keydown", (e) => {
    if (e.key === "Enter") doJump();
  });

  els.themeToggle.addEventListener("click", () => {
    state.theme = state.theme === "dark" ? "light" : "dark";
    document.documentElement.setAttribute("data-theme", state.theme);
    localStorage.setItem("rp_theme", state.theme);
  });

  // Keyboard navigation
  document.addEventListener("keydown", (e) => {
    const activeTag = document.activeElement?.tagName;
    if (e.key === "Escape") {
      els.searchModal.hidden = true;
      if (activeTag === "INPUT") document.activeElement.blur();
      return;
    }
    if (activeTag === "INPUT") return;

    if (e.key === "/") {
      e.preventDefault();
      els.searchInput.focus();
    } else if ((e.key === "j" || e.key === "k") && state.activeFile !== "overview") {
      const f = window.CODE_DOCS.files[state.activeFile];
      let cur = 1;
      if (state.selectedLineKey && state.selectedLineKey.startsWith(state.activeFile + ":")) {
        cur = Number(state.selectedLineKey.split(":")[1]);
      }
      const next = e.key === "j" ? Math.min(f.lines.length, cur + 1) : Math.max(1, cur - 1);
      selectLine(state.activeFile, next, true);
    } else if ((e.key === "[" || e.key === "]") && state.activeFile !== "overview") {
      const secs = window.CODE_DOCS.files[state.activeFile].sections;
      const idx = secs.findIndex((s) => s.id === state.activeSectionId);
      const nextIdx = e.key === "]" ? Math.min(secs.length - 1, idx + 1) : Math.max(0, (idx === -1 ? 0 : idx - 1));
      const sec = secs[nextIdx];
      state.activeSectionId = sec.id;
      const el = document.getElementById("sec-" + sec.id);
      if (el) el.scrollIntoView({ behavior: "smooth", block: "start" });
      renderFileSidebar(window.CODE_DOCS.files[state.activeFile]);
    }
  });

  // Hash routing (#file:line or #overview)
  function initFromHash() {
    const raw = decodeURIComponent(location.hash.replace(/^#/, ""));
    if (!raw || raw === "overview") {
      switchFile("overview");
      return;
    }
    const [fileKey, lineStr] = raw.split(":");
    if (window.CODE_DOCS.files[fileKey]) {
      switchFile(fileKey, lineStr ? Number(lineStr) : null);
    } else {
      switchFile("overview");
    }
  }

  window.addEventListener("hashchange", initFromHash);
  initFromHash();
})();
