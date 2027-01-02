"use strict";
const form = document.querySelector("form");
const wins = [...document.querySelectorAll(".win")];
const count = form.elements.numops, count2 = document.getElementById("numops2");
count2.innerHTML = count.innerHTML;

function showWindow(win) {
  const op = win.querySelector(".op").value;
  const src = win.querySelector('[name^="src_"]');
  win.querySelector(".in").hidden = !!src && src.value === "previous";
  win.querySelectorAll("[data-op]").forEach(d => { d.hidden = d.dataset.op !== op; });
  const ids = op === "NoOp" ? ["NoOp", "web"] : [op, "web", "NoOp"];
  win.querySelector(".help").innerHTML = ids.map(id => {
    const h = document.getElementById("help_" + id);
    return h ? h.innerHTML : "";
  }).join("<hr>");
  win.querySelector(".help").scrollTop = 0;
}
function showCount(n) {
  count.value = count2.value = n;
  wins.forEach((w, i) => { w.hidden = i >= n; });
  document.querySelectorAll(".sep").forEach((s, i) => { s.hidden = i >= n - 1; });
}
wins.forEach(w => {
  const list = w.querySelector(".op");
  if (list.selectedIndex < 0) list.value = "NoOp";
  w.addEventListener("change", () => showWindow(w));
  showWindow(w);
});
count.addEventListener("change", () => showCount(+count.value));
count2.addEventListener("change", () => showCount(+count2.value));
showCount(+count.value);

form.addEventListener("submit", async event => {
  event.preventDefault();
  const data = new URLSearchParams(new FormData(form));
  data.set("json", "1");
  const shown = wins.slice(0, +count.value);
  const busy = on => {
    form.querySelectorAll("button").forEach(b => { b.disabled = on; });
    shown.forEach(w => { w.querySelector(".busy").hidden = !on; });
  };
  busy(true);
  shown.forEach(w => { w.querySelector(".out").textContent = ""; });
  const seen = new Promise(done => setTimeout(done, 1500)); // keep the dragons visible
  try {
    const reply = await (await fetch(form.action, { method: "POST", body: data })).json();
    await seen;
    // The server escapes all program output; only its own links are markup.
    reply.steps.forEach(([n, text]) => { wins[n - 1].querySelector(".out").innerHTML = text; });
    if (reply.error) shown[Math.min(reply.steps.length, shown.length - 1)].querySelector(".out").textContent = reply.error;
  } catch (e) {
    await seen;
    shown[0].querySelector(".out").textContent = "The server did not return a result. Check the Apache error log.";
  }
  busy(false);
});

// Visit counter: stays hidden where the server has none.
fetch(new URL("lrlcount.cgi", form.action), { method: "POST" })
  .then(r => (r.ok ? r.json() : Promise.reject()))
  .then(visits => {
    const line = document.getElementById("hits");
    line.textContent = "Visits: " + Number(visits.count) + " since " + visits.since + ".";
    line.hidden = false;
  })
  .catch(() => {});

document.querySelectorAll("a.popup").forEach(a => a.addEventListener("click", event => {
  event.preventDefault();
  window.open(a.href, a.target, "popup,noopener,width=1100,height=800");
}));
