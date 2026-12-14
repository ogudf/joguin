// Carrega o jogo compilado para WebAssembly (gerado por "make wasm").
import createGame from './wasm/trilhos.mjs';

const canvas = document.getElementById('canvas');
canvas.addEventListener('contextmenu', (e) => e.preventDefault());
canvas.focus();

createGame({ canvas }).catch((e) => console.error(e));
