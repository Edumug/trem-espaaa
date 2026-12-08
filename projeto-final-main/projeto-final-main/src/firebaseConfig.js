import { initializeApp } from "https://www.gstatic.com/firebasejs/10.12.2/firebase-app.js";
import { getDatabase } from "https://www.gstatic.com/firebasejs/10.12.2/firebase-database.js";

const firebaseConfig = {
  apiKey: "AIzaSyC7xPocXD14A96TJV0scibyy3SBc8MV3wg",
  authDomain: "senai-23-10-2026.firebaseapp.com",
  databaseURL: "https://senai-23-10-2026-default-rtdb.firebaseio.com",
  projectId: "senai-23-10-2026",
  storageBucket: "senai-23-10-2026.firebasestorage.app",
  messagingSenderId: "7259727164",
  appId: "1:7259727164:web:db704b31f03c5935c0ea39",
  measurementId: "G-WX5SF93N3F"
};

const app = initializeApp(firebaseConfig);
export const database = getDatabase(app);
