const $ = (id) => document.getElementById(id);

const LABELS = {
  alimentacao: "Alimentação", transporte: "Transporte", moradia: "Moradia",
  saude: "Saúde", lazer: "Lazer", educacao: "Educação", outros: "Outros",
};
const COLORS = {
  alimentacao: "bg-orange-400", transporte: "bg-sky-400", moradia: "bg-violet-400",
  saude: "bg-rose-400", lazer: "bg-amber-400", educacao: "bg-emerald-400", outros: "bg-slate-400",
};

const brl = new Intl.NumberFormat("pt-BR", { style: "currency", currency: "BRL" });
const money = (cents) => brl.format(cents / 100);

async function api(path, options = {}) {
  const res = await fetch(path, { headers: { "Content-Type": "application/json" }, ...options });
  if (res.status === 204) return null;
  const body = await res.json();
  if (!res.ok) throw new Error(body.error || `Erro ${res.status}`);
  return body;
}

function el(tag, className, text) {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text !== undefined) node.textContent = text;
  return node;
}

function renderSummary({ total_cents, by_category }) {
  $("total").textContent = money(total_cents);
  $("summary").replaceChildren(
    ...by_category.map((c) => {
      const pct = total_cents ? Math.round((c.total_cents / total_cents) * 100) : 0;
      const row = el("div");
      const label = el("div", "flex justify-between text-sm mb-1");
      label.append(el("span", "", `${LABELS[c.category] ?? c.category} (${c.count})`), el("span", "font-medium", `${money(c.total_cents)} · ${pct}%`));
      const bar = el("div", "h-2 bg-slate-100 rounded-full");
      const fill = el("div", `h-2 rounded-full ${COLORS[c.category] ?? "bg-slate-400"}`);
      fill.style.width = `${pct}%`;
      bar.append(fill);
      row.append(label, bar);
      return row;
    })
  );
}

function renderRows(expenses) {
  $("rows").replaceChildren(
    ...expenses.map((e) => {
      const tr = el("tr", "hover:bg-slate-50");
      const [y, m, d] = e.date.split("-");
      tr.append(
        el("td", "p-3 text-slate-500 whitespace-nowrap", `${d}/${m}/${y}`),
        el("td", "p-3", e.description),
      );
      const cat = el("td", "p-3");
      const badge = el("span", "inline-flex items-center gap-1.5");
      badge.append(el("span", `w-2 h-2 rounded-full ${COLORS[e.category]}`), document.createTextNode(LABELS[e.category] ?? e.category));
      cat.append(badge);
      const del = el("button", "text-slate-400 hover:text-red-600", "Excluir");
      del.onclick = async () => {
        if (!confirm(`Excluir "${e.description}"?`)) return;
        await api(`/api/expenses/${e.id}`, { method: "DELETE" });
        refresh();
      };
      const actions = el("td", "p-3 text-right");
      actions.append(del);
      tr.append(cat, el("td", "p-3 text-right font-medium whitespace-nowrap", money(e.amount_cents)), actions);
      return tr;
    })
  );
  $("empty").classList.toggle("hidden", expenses.length > 0);
}

async function refresh() {
  const month = $("month").value;
  const [expenses, summary] = await Promise.all([
    api(`/api/expenses?month=${month}`),
    api(`/api/summary?month=${month}`),
  ]);
  renderRows(expenses);
  renderSummary(summary);
}

$("form").addEventListener("submit", async (ev) => {
  ev.preventDefault();
  try {
    await api("/api/expenses", {
      method: "POST",
      body: JSON.stringify({
        description: $("description").value.trim(),
        amount: Number($("amount").value),
        date: $("date").value,
        category: $("category").value,
      }),
    });
    $("description").value = "";
    $("amount").value = "";
    $("error").classList.add("hidden");
    refresh();
  } catch (err) {
    $("error").textContent = err.message;
    $("error").classList.remove("hidden");
  }
});

$("month").addEventListener("change", refresh);

async function init() {
  // local date (toISOString alone is UTC and can show "tomorrow" late at night)
  const now = new Date();
  const today = new Date(now.getTime() - now.getTimezoneOffset() * 60000).toISOString().slice(0, 10);
  $("date").value = today;
  $("month").value = today.slice(0, 7);
  const cats = await api("/api/categories");
  $("category").replaceChildren(...cats.map((c) => {
    const o = el("option", "", LABELS[c] ?? c);
    o.value = c;
    return o;
  }));
  refresh();
}

init();
