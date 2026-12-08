import { database } from "./firebaseConfig.js";
import {
  ref, onValue, push, query, limitToLast, orderByChild, serverTimestamp
} from "https://www.gstatic.com/firebasejs/10.12.2/firebase-database.js";

const sensoresRef = ref(database, "sensores");
const historicoRef = ref(database, "historico");
const statusRef = ref(database, ".info/connected");

const $ = (id) => document.getElementById(id);
let primeiroSnapshot = true;
let estadosAnteriores = { parada1: null, parada2: null };
let eventos = [];

const formatDate = (value) => {
  if (!value) return "—";
  const date = typeof value === "number" ? new Date(value) : new Date(value);
  return Number.isNaN(date.getTime()) ? "—" : date.toLocaleString("pt-BR");
};

function setConnection(connected) {
  $("connectionDot").classList.toggle("online", connected);
  $("connectionDot").classList.toggle("offline", !connected);
  $("connectionText").textContent = connected ? "Conectado ao Firebase" : "Sem conexão com Firebase";
}

onValue(statusRef, (snapshot) => setConnection(snapshot.val() === true));

function renderSensor(key, value, updatedAt) {
  const number = key === "parada1" ? "1" : "2";
  const detected = value === true || value === 1 || value === "DETECTADO";
  const card = $("card" + number);
  card.classList.toggle("detected", detected);
  $("state" + number).textContent = detected ? "TREM DETECTADO" : "LIVRE";
  $("desc" + number).textContent = detected
    ? "O sensor identificou a presença do trem nesta parada."
    : "Nenhuma presença identificada neste sensor.";
  $("time" + number).textContent = formatDate(updatedAt);
}

function normalizeSensor(data, key) {
  // Aceita booleano direto ou objeto { detectado: true, atualizadoEm: 123 }.
  const item = data?.[key];
  if (item && typeof item === "object") {
    return { value: item.detectado ?? item.estado ?? false, updatedAt: item.atualizadoEm ?? data.atualizadoEm };
  }
  return { value: item ?? false, updatedAt: data?.[key + "AtualizadoEm"] ?? data?.atualizadoEm };
}

async function recordChange(sensor, detected) {
  try {
    await push(historicoRef, {
      sensor,
      gpio: sensor === "parada1" ? 25 : 27,
      estado: detected ? "DETECTADO" : "LIVRE",
      detectado: detected,
      criadoEm: serverTimestamp()
    });
  } catch (error) {
    console.error("Não foi possível gravar o evento:", error);
  }
}

onValue(sensoresRef, async (snapshot) => {
  const data = snapshot.val() || {};
  const s1 = normalizeSensor(data, "parada1");
  const s2 = normalizeSensor(data, "parada2");

  renderSensor("parada1", s1.value, s1.updatedAt);
  renderSensor("parada2", s2.value, s2.updatedAt);

  const current = {
    parada1: s1.value === true || s1.value === 1 || s1.value === "DETECTADO",
    parada2: s2.value === true || s2.value === 1 || s2.value === "DETECTADO"
  };

  // A primeira leitura estabelece a referência inicial e evita criar eventos falsos ao abrir a página.
  if (!primeiroSnapshot) {
    for (const key of ["parada1", "parada2"]) {
      if (current[key] !== estadosAnteriores[key]) await recordChange(key, current[key]);
    }
  }
  estadosAnteriores = current;
  primeiroSnapshot = false;
});

onValue(query(historicoRef, orderByChild("criadoEm"), limitToLast(250)), (snapshot) => {
  eventos = [];
  snapshot.forEach((child) => eventos.push({ id: child.key, ...child.val() }));
  eventos.sort((a, b) => (Number(b.criadoEm) || 0) - (Number(a.criadoEm) || 0));
  renderHistory();
  renderStats();
});

function eventMarkup(event) {
  const detected = event.detectado === true || event.estado === "DETECTADO";
  const sensorName = event.sensor === "parada1" ? "Parada 1" : "Parada 2";
  return `<article class="event-row">
    <span class="event-indicator ${detected ? "is-detected" : "is-free"}"></span>
    <div class="event-main"><strong>${sensorName}</strong><span>${detected ? "Trem detectado" : "Sensor livre"} · GPIO ${event.gpio ?? (event.sensor === "parada1" ? 25 : 27)}</span></div>
    <time>${formatDate(event.criadoEm)}</time>
  </article>`;
}

function renderHistory() {
  const html = eventos.length ? eventos.map(eventMarkup).join("") : '<p class="empty">Nenhum evento registrado ainda.</p>';
  $("historyList").innerHTML = html;
  $("recentList").innerHTML = eventos.slice(0, 5).map(eventMarkup).join("") || '<p class="empty">Nenhum evento registrado ainda.</p>';
  $("historyCount").textContent = `${eventos.length} eventos`;
}

function renderStats() {
  $("totalEvents").textContent = eventos.length;
  $("total1").textContent = eventos.filter(e => e.sensor === "parada1" && (e.detectado === true || e.estado === "DETECTADO")).length;
  $("total2").textContent = eventos.filter(e => e.sensor === "parada2" && (e.detectado === true || e.estado === "DETECTADO")).length;
  $("lastEvent").textContent = eventos.length ? formatDate(eventos[0].criadoEm) : "—";
}

function showView(view) {
  document.querySelectorAll(".view").forEach(el => el.classList.add("hidden"));
  $(view + "View").classList.remove("hidden");
  document.querySelectorAll(".nav-button").forEach(btn => btn.classList.toggle("active", btn.dataset.view === view));
}
document.querySelectorAll("[data-view]").forEach(btn => btn.addEventListener("click", () => showView(btn.dataset.view)));
