// NexAccess - painel web Firebase Realtime Database
// 1) Preencha firebaseConfig com os dados do seu app Web.
// 2) Ative Authentication > Sign-in method > Email/Password.
// 3) O usuário administrador deve existir no Firebase Authentication.

import { initializeApp } from "https://www.gstatic.com/firebasejs/10.12.2/firebase-app.js";
import { getAuth, onAuthStateChanged, signInWithEmailAndPassword, signOut } from "https://www.gstatic.com/firebasejs/10.12.2/firebase-auth.js";
import { getDatabase, ref, onValue, set, remove } from "https://www.gstatic.com/firebasejs/10.12.2/firebase-database.js";

const firebaseConfig = {
  apiKey: "AIzaSyC6XTiUbNIHbcPgZjgcXNdFPVvnZ2vcvTE",
  authDomain: "rfidsystem-d54f9.firebaseapp.com",
  databaseURL: "https://rfidsystem-d54f9-default-rtdb.firebaseio.com",
  projectId: "rfidsystem-d54f9",
  storageBucket: "rfidsystem-d54f9.firebasestorage.app",
  messagingSenderId: "381580317056",
  appId: "1:381580317056:web:603c0dbf04f58923f43165"
};

const app = initializeApp(firebaseConfig);
const auth = getAuth(app);
const db = getDatabase(app);

let users = {};
let states = {};
let events = {};
let editingUid = null;
let unsubscribe = [];

const $ = id => document.getElementById(id);
const esc = value => String(value ?? "").replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmtDate = value => {
  if (!value) return "—";
  const d = typeof value === "number" ? new Date(value * 1000) : new Date(String(value).replace(" ", "T"));
  return isNaN(d) ? String(value) : d.toLocaleString("pt-BR");
};
const duration = seconds => {
  if (seconds === undefined || seconds === null || seconds === "") return "—";
  const n = Math.max(0, Number(seconds));
  return `${Math.floor(n/3600)}h ${Math.floor((n%3600)/60)}min`;
};
const toast = message => {
  $("toast").textContent = message;
  $("toast").classList.add("show");
  setTimeout(() => $("toast").classList.remove("show"), 2600);
};

$("today").textContent = new Date().toLocaleDateString("pt-BR", {weekday:"short", day:"2-digit", month:"short", year:"numeric"});
$("connectionStatus").textContent = "Aguardando login";

function showPage(page) {
  document.querySelectorAll(".page").forEach(el => el.classList.add("hidden"));
  $(`${page}Page`).classList.remove("hidden");
  document.querySelectorAll(".nav-link").forEach(el => el.classList.toggle("active", el.dataset.page === page));
  $("pageTitle").textContent = ({dashboard:"Dashboard",usuarios:"Usuários",historico:"Histórico"})[page];
}
document.querySelectorAll(".nav-link").forEach(btn => btn.addEventListener("click", () => showPage(btn.dataset.page)));
document.querySelectorAll("[data-go]").forEach(btn => btn.addEventListener("click", () => showPage(btn.dataset.go)));

function listenData() {
  unsubscribe.forEach(fn => fn());
  unsubscribe = [];
  const listeners = [
    ["usuarios", value => { users = value || {}; renderUsers(); renderDashboard(); }],
    ["estadoAcesso", value => { states = value || {}; renderDashboard(); }],
    ["acessos", value => { events = value || {}; renderHistory(); renderDashboard(); }]
  ];
  listeners.forEach(([path, callback]) => {
    const stop = onValue(ref(db, path), snap => {
      callback(snap.val());
      $("connectionStatus").textContent = "Online";
    }, err => {
      $("connectionStatus").textContent = "Erro de leitura";
      toast(`Erro em /${path}: ${err.message}`);
    });
    unsubscribe.push(stop);
  });
}

function renderDashboard() {
  const userList = Object.values(users);
  const eventList = Object.entries(events).map(([key, value]) => ({key,...value})).sort((a,b)=>(b.timestamp||0)-(a.timestamp||0));
  $("totalUsers").textContent = userList.length;
  $("activeUsers").textContent = userList.filter(u => u.ativo === true).length;
  $("insideUsers").textContent = Object.values(states).filter(s => s && s.dentro === true).length;
  $("totalEvents").textContent = eventList.length;
  const recent = eventList.slice(0,6);
  $("recentRows").innerHTML = recent.length ? recent.map(eventRow).join("") : '<tr><td colspan="5" class="empty">Nenhuma movimentação registrada.</td></tr>';
}

function renderUsers() {
  const q = $("userSearch").value.trim().toLowerCase();
  const list = Object.entries(users).filter(([uid,u]) => `${uid} ${u.nome||""}`.toLowerCase().includes(q)).sort((a,b)=>(a[1].nome||"").localeCompare(b[1].nome||""));
  $("userCount").textContent = `${list.length} usuário(s)`;
  $("userRows").innerHTML = list.length ? list.map(([uid,u]) => `
    <tr><td>${esc(u.nome || "Sem nome")}</td><td><code>${esc(uid)}</code></td>
    <td><span class="pill ${u.ativo===true?'green':'red'}">${u.ativo===true?'Ativo':'Inativo'}</span></td>
    <td><button class="action-btn" data-edit="${esc(uid)}">Editar</button><button class="action-btn danger" data-delete="${esc(uid)}">Excluir</button></td></tr>`).join("") : '<tr><td colspan="4" class="empty">Nenhum usuário encontrado.</td></tr>';
  document.querySelectorAll("[data-edit]").forEach(b => b.addEventListener("click", () => openUserModal(b.dataset.edit)));
  document.querySelectorAll("[data-delete]").forEach(b => b.addEventListener("click", () => deleteUser(b.dataset.delete)));
}

function eventRow(e, full=false) {
  const type = String(e.tipo || (e.status==="negado"?"negado":"registro")).toLowerCase();
  const label = type==="entrada"?"Entrada":type==="saida"?"Saída":type==="negado"?"Negado":type;
  const cls = type==="entrada"?"blue":type==="saida"?"green":"red";
  const date = e.dataHora || (e.timestamp ? fmtDate(e.timestamp) : "—");
  const time = e.permanenciaSegundos != null ? duration(e.permanenciaSegundos) : "—";
  if (full) return `<tr><td>${esc(e.nome||"Desconhecido")}</td><td><code>${esc(e.uid||"—")}</code></td><td><span class="pill ${cls}">${esc(label)}</span></td><td>${esc(date)}</td><td>${time}</td><td>${esc(e.status||"—")}</td></tr>`;
  return `<tr><td>${esc(e.nome||"Desconhecido")}</td><td><code>${esc(e.uid||"—")}</code></td><td><span class="pill ${cls}">${esc(label)}</span></td><td>${esc(date)}</td><td>${time}</td></tr>`;
}

function renderHistory() {
  const q = $("historySearch").value.trim().toLowerCase();
  const type = $("typeFilter").value;
  const date = $("dateFilter").value;
  const list = Object.entries(events).map(([key,value])=>({key,...value})).filter(e => {
    const searchMatch = `${e.nome||""} ${e.uid||""}`.toLowerCase().includes(q);
    const eventType = String(e.tipo || (e.status==="negado"?"negado":"")).toLowerCase();
    const typeMatch = !type || eventType === type;
    const eventDate = String(e.dataHora || "").slice(0,10);
    const dateMatch = !date || eventDate === date;
    return searchMatch && typeMatch && dateMatch;
  }).sort((a,b)=>(b.timestamp||0)-(a.timestamp||0));
  $("historyRows").innerHTML = list.length ? list.map(e=>eventRow(e,true)).join("") : '<tr><td colspan="6" class="empty">Nenhum registro encontrado.</td></tr>';
}
$("userSearch").addEventListener("input", renderUsers);
["historySearch","typeFilter","dateFilter"].forEach(id => $(id).addEventListener("input", renderHistory));

function openUserModal(uid=null) {
  editingUid = uid;
  $("userForm").reset();
  $("userFormError").textContent = "";
  $("modalTitle").textContent = uid ? "Editar usuário" : "Novo usuário";
  $("userName").value = uid ? users[uid]?.nome || "" : "";
  $("userUid").value = uid || "";
  $("userUid").disabled = !!uid;
  $("userActive").value = uid ? String(users[uid]?.ativo === true) : "true";
  $("userModal").classList.remove("hidden");
}
function closeUserModal() { $("userModal").classList.add("hidden"); }
$("newUserBtn").addEventListener("click",()=>openUserModal());
$("closeModal").addEventListener("click",closeUserModal);
$("cancelModal").addEventListener("click",closeUserModal);

$("userForm").addEventListener("submit", async e => {
  e.preventDefault();
  const nome = $("userName").value.trim();
  const uid = (editingUid || $("userUid").value.trim()).replace(/\s+/g,"").toUpperCase();
  const ativo = $("userActive").value === "true";
  if (!/^[A-F0-9]{4,32}$/.test(uid)) {
    $("userFormError").textContent = "UID inválido. Use de 4 a 32 caracteres hexadecimais (0-9 e A-F).";
    return;
  }
  try {
    await set(ref(db, `usuarios/${uid}`), {nome, ativo});
    closeUserModal();
    toast(editingUid ? "Usuário atualizado!" : "Usuário cadastrado!");
  } catch(err) {
    $("userFormError").textContent = err.message;
  }
});

async function deleteUser(uid) {
  if (!confirm(`Excluir o cadastro de ${users[uid]?.nome || uid}? O histórico não será apagado.`)) return;
  try {
    await remove(ref(db, `usuarios/${uid}`));
    toast("Cadastro excluído. O histórico foi preservado.");
  } catch(err) { toast(`Erro: ${err.message}`); }
}

$("loginForm").addEventListener("submit", async e => {
  e.preventDefault(); $("loginError").textContent = "";
  try { await signInWithEmailAndPassword(auth,$("loginEmail").value,$("loginPassword").value); }
  catch(err) { $("loginError").textContent = "Não foi possível entrar. Verifique e-mail e senha."; }
});
$("logoutBtn").addEventListener("click",()=>signOut(auth));

onAuthStateChanged(auth, user => {
  if (user) {
    $("loginView").classList.add("hidden");
    $("appView").classList.remove("hidden");
    $("logoutBtn").classList.remove("hidden");
    listenData();
  } else {
    unsubscribe.forEach(fn=>fn()); unsubscribe=[];
    $("appView").classList.add("hidden");
    $("loginView").classList.remove("hidden");
    $("logoutBtn").classList.add("hidden");
    $("connectionStatus").textContent = "Desconectado";
  }
});
