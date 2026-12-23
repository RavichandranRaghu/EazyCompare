// Eazy Compare icon source. Every icon is an original drawing on a 16 x 16 grid.
// Run "node Artwork/icons.js" to write Artwork/icons/*.svg and the sprite page.
// SPDX-License-Identifier: GPL-2.0-or-later
const fs = require('fs'), path = require('path');
const T = '#1B7F8C', A = '#F2A33A', AD = '#9A5F0B', S = '#3C4A57', R = '#C62828', G = '#2E7D32', L = '#D9F0F1', W = '#FFFFFF';
const l = (d, c = S, w = 1.4) => `<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" stroke-linecap="round" stroke-linejoin="round"/>`;
const f = (d, c, s, w = 1) => `<path d="${d}" fill="${c}"${s ? ` stroke="${s}" stroke-width="${w}" stroke-linejoin="round"` : ''}/>`;
const r = (x, y, w, h, c, s, rx = 0) => `<rect x="${x}" y="${y}" width="${w}" height="${h}"${rx ? ` rx="${rx}"` : ''} fill="${c}"${s ? ` stroke="${s}"` : ''}/>`;
const o = (x, y, q, c, s, w = 1) => `<circle cx="${x}" cy="${y}" r="${q}" fill="${c}"${s ? ` stroke="${s}" stroke-width="${w}"` : ''}/>`;
const page = (inner, c = T) => f('M3.5 1.5H9.8L12.5 4.2V14.5H3.5Z', W, c) + l('M9.6 1.7V4.4H12.3', c, 1) + inner;
const right = (c = A, s = AD) => f('M2 6H8V2.8L14.3 8 8 13.2V10H2Z', c, s), left = (c = A, s = AD) => f('M14 6H8V2.8L1.7 8 8 13.2V10H14Z', c, s);
const smallR = (c = A, s = AD) => f('M2 4H7.5V1.8L12 5.6 7.5 9.4V7.2H2Z', c, s), smallL = (c = A, s = AD) => f('M14 4H8.5V1.8L4 5.6 8.5 9.4V7.2H14Z', c, s);
const down = l('M8 2V9.4M4.6 6.4 8 9.8 11.4 6.4', T, 2), up = l('M8 14V6.6M4.6 9.6 8 6.2 11.4 9.6', T, 2);
const card = r(2.5, 4.5, 11, 8.5, L, T, 1.2) + l('M4.8 2.4H11.2', T) + l('M5 7.5H11M5 10H9', S, 1.1);
const folder = f('M1.5 3.5H6L7.5 5.2H14.5V13.2H1.5Z', '#F7C46C', AD);
const disk = f('M2 2.5H11.8L14 4.7V13.8H2Z', T) + r(4.6, 2.5, 6, 3.8, W) + r(4.2, 8.6, 7.6, 5.2, L);
const lens = o(6.6, 6.6, 4, L, T, 1.6) + l('M9.7 9.7 13.8 13.8', S, 2);
const ribbon = c => f('M4.5 1.8H11.5V14L8 11 4.5 14Z', c, S);
const box = (n) => [1.5, 6, 10.5].map((x, i) => r(x, 4, 4, 8, i === n ? A : W, i === n ? AD : S)).join('');
const badge = (c, inner) => o(8, 8, 6, c) + inner;
const I = {
 'home': f('M3.5 7.5V13.5H12.5V7.5', L, T) + l('M1.5 8 8 2.3 14.5 8', T, 1.6) + r(6.5, 9.5, 3, 4, A),
 'sessions': r(4.5, 2.5, 9, 7, W, T, 1) + r(2.5, 5.5, 9, 8, L, T, 1) + l('M4.6 8.3H9.4M4.6 10.8H7.8', S, 1.2),
 'show-all': l('M8 2.6V13.4M3.3 5.3 12.7 10.7M12.7 5.3 3.3 10.7', S, 1.8),
 'diffs': l('M2.5 5.5H13.5M2.5 10.5H13.5', R, 2) + l('M10.5 2 5.5 14', R, 1.6),
 'same': l('M3 5.7H13M3 10.3H13', S, 2),
 'context': l('M2.5 3H13.5M2.5 13H13.5', '#9AA5AF', 1.4) + r(1.8, 6.2, 12.4, 3.6, R, '', .6) + l('M2.5 4.8H9M2.5 11.3H9', '#9AA5AF', 1),
 'minor': l('M2.3 6.3C4 3.6 6 4.2 8 5.6S12 7.2 13.7 4.6M2.3 11.4C4 8.7 6 9.3 8 10.7S12 12.3 13.7 9.7', '#1F4FA8', 1.7),
 'rules': l('M1.6 3.6 2.9 4.9 5.2 2.4M1.6 8.1 2.9 9.4 5.2 6.9', G) + l('M7.5 3.7H14.3M7.5 8.2H10') + f('M7 9.8H15L12.2 12.6V15L9.8 13.8V12.6Z', T),
 'format': page(l('M5.4 11.5 7.2 6.5 9 11.5M6 10H8.4', S, 1.2) + o(10.4, 10.3, 1.1, A)),
 'copy-right': right(), 'copy-left': left(),
 'next-section': down + r(2.5, 12, 11, 2.4, A, '', .6), 'prev-section': up + r(2.5, 1.6, 11, 2.4, A, '', .6),
 'swap': l('M2.5 5.4H12.6M9.8 2.6 12.8 5.4 9.8 8.2', T, 1.8) + l('M13.5 11H3.4M6.2 8.6 3.2 11 6.2 13.6', A, 1.8),
 'reload': l('M13.2 8A5.2 5.2 0 1 1 11.4 4.1', T, 1.9) + f('M13.6 1.4V5.9H9.1Z', T),
 'open': folder, 'save': disk, 'new': page(o(11.5, 11.5, 3.2, G) + l('M11.5 9.9V13.1M9.9 11.5H13.1', W, 1.2)),
 'undo': l('M3 6.5H10A3.6 3.6 0 0 1 10 13.4H6.5', T, 1.8) + l('M5.8 3.4 2.7 6.5 5.8 9.6', T, 1.8),
 'redo': l('M13 6.5H6A3.6 3.6 0 0 0 6 13.4H9.5', T, 1.8) + l('M10.2 3.4 13.3 6.5 10.2 9.6', T, 1.8),
 'select-diff': l('M2 4H14M2 12H14', '#9AA5AF') + r(4.5, 6, 6, 4, '#FFE2E0', R) + l('M12.6 6V10', S, 1.2),
 'next-conflict': down + f('M8 11.2 10 13 8 14.8 6 13Z', R), 'prev-conflict': up + f('M8 1.2 10 3 8 4.8 6 3Z', R),
 'first-section': l('M4.6 9.4 8 6 11.4 9.4M4.6 13.4 8 10 11.4 13.4', T, 1.8) + r(2.5, 1.8, 11, 2.2, A, '', .6),
 'current-section': r(2.5, 6.6, 11, 2.8, A, '', .6) + l('M8 1.8V4.4M6.2 3 8 4.8 9.8 3M8 14.2V11.6M6.2 13 8 11.2 9.8 13', T),
 'last-section': l('M4.6 2.6 8 6 11.4 2.6M4.6 6.6 8 10 11.4 6.6', T, 1.8) + r(2.5, 12, 11, 2.2, A, '', .6),
 'copy-right-next': smallR() + l('M10.5 10V14M8.4 12.2 10.5 14.3 12.6 12.2', T, 1.5), 'copy-left-next': smallL() + l('M5.5 10V14M3.4 12.2 5.5 14.3 7.6 12.2', T, 1.5),
 'all-right': f('M1.5 3H6.5L10 8 6.5 13H1.5L5 8Z', A, AD) + f('M7.8 3H9.5L14.5 8 9.5 13H7.8L11.3 8Z', A, AD), 'all-left': f('M14.5 3H9.5L6 8 9.5 13H14.5L11 8Z', A, AD) + f('M8.2 3H6.5L1.5 8 6.5 13H8.2L4.7 8Z', A, AD),
 'auto-merge': l('M3 2.5C3 7 8 6 8 10.5M13 2.5C13 7 8 6 8 10.5V12', T, 1.7) + l('M5.6 11.4 8 14 10.4 11.4', A, 1.8),
 'first-file': page(l('M8 7V12M6 9 8 7 10 9M5.8 5.6H10.2', T, 1.2)), 'prev-file': page(l('M8 6.6V12M5.8 8.8 8 6.6 10.2 8.8', T)),
 'next-file': page(l('M8 6V11.6M5.8 9.4 8 11.6 10.2 9.4', T)), 'last-file': page(l('M8 5.8V11M6 9 8 11 10 9M5.8 12.6H10.2', T, 1.2)),
 'options': l('M2.5 4.5H13.5M2.5 8.3H13.5M2.5 12H13.5', S) + o(10.5, 4.5, 1.8, A, AD) + o(5.5, 8.3, 1.8, L, T) + o(9.5, 12, 1.8, A, AD),
 'recompare': l('M13.6 8A5.6 5.6 0 1 1 11.8 3.9', T, 1.6) + f('M14 1.2V5.4H9.8Z', T) + l('M5.8 7H10.2M5.8 9.4H10.2', S),
 'choose-1': box(0), 'choose-2': box(1), 'choose-3': box(2),
 'cut': l('M4.6 2 9.8 10.4M11.4 2 6.2 10.4', S) + o(4.8, 12, 1.9, W, T, 1.4) + o(11.2, 12, 1.9, W, T, 1.4),
 'copy-text': r(2.5, 2.5, 7.5, 9, W, T, .8) + r(6, 5, 7.5, 9, L, T, .8) + l('M8 8H11.6M8 10.6H11.6', S, 1.1),
 'paste': r(2.8, 3, 10.4, 11.2, '#F7C46C', AD, 1) + r(5.5, 1.6, 5, 2.8, S, '', .6) + r(5, 6, 6, 6.4, W, S),
 'delete': l('M3.8 3.8 12.2 12.2M12.2 3.8 3.8 12.2', R, 2.1),
 'select-all': r(2.5, 2.5, 11, 11, L, T) + l('M4.8 5.6H11.2M4.8 8H11.2M4.8 10.4H11.2', S, 1.2),
 'find': lens, 'replace': l('M3 11.5 5 5 7 11.5M3.7 9.3H6.3', S, 1.3) + l('M8.6 4H12.4V8M10.8 6.6 12.4 8.3 14 6.6', T, 1.3) + r(9.2, 10, 5, 4, A, AD),
 'goto': l('M3 3H9M3 6.2H6.5M3 9.5H6.5M3 12.7H9', '#9AA5AF') + l('M8 7.9H13.6M11.2 5.5 13.8 7.9 11.2 10.3', T, 1.7),
 'bookmark': ribbon(T), 'next-bookmark': ribbon(L) + l('M8 4V8.4M6.3 6.9 8 8.6 9.7 6.9', T), 'prev-bookmark': ribbon(L) + l('M8 8.4V4M6.3 5.5 8 3.8 9.7 5.5', T), 'clear-bookmarks': ribbon(L) + l('M6.2 4.6 9.8 8.2M9.8 4.6 6.2 8.2', R),
 'zoom-in': lens + l('M4.8 6.6H8.4M6.6 4.8V8.4', S, 1.2), 'zoom-out': lens + l('M4.8 6.6H8.4', S, 1.2),
 'print': r(4, 1.8, 8, 4, W, S) + r(1.8, 5.8, 12.4, 5.4, T, '', 1) + r(4, 9, 8, 5.2, W, S) + l('M5.8 11.4H10.2', S, 1),
 'report': page(r(5.3, 9.4, 1.6, 3, T) + r(7.4, 7.2, 1.6, 5.2, A) + r(9.5, 8.4, 1.6, 4, R)),
 'info': o(8, 8, 6.2, '#1F4FA8') + l('M8 7.4V11.4', W, 1.8) + o(8, 4.8, 1.1, W), 'help': o(8, 8, 6.2, T) + l('M6 6.2A2 2 0 1 1 8.6 8.1C8 8.4 8 8.8 8 9.4', W, 1.6) + o(8, 11.8, 1, W),
 'exit': l('M7 2.5H3V13.5H7', S, 1.6) + l('M6.5 8H13.4M10.8 5.4 13.6 8 10.8 10.6', R, 1.8),
 'explorer': r(1.8, 2.5, 12.4, 11, W, S, .8) + r(1.8, 2.5, 12.4, 2.4, T) + f('M4 7H7L8 8H12V12H4Z', '#F7C46C', AD, .8),
 'open-with': page(l('M5.4 9.5H10.4M8.4 7.4 10.6 9.5 8.4 11.6', A, 1.7)),
 'save-as': disk + f('M9.2 14.6 9.8 12 13.6 8.2 15.4 10 11.6 13.8Z', A, AD, .8),
 'align': l('M2 4H6.5M2 8H6.5M2 12H6.5M9.5 4H14M9.5 8H14M9.5 12H14', S) + l('M6.8 8H9.2', A, 2.2), 'isolate': l('M2.5 3H13.5M2.5 13H13.5', '#9AA5AF') + r(2.5, 5.5, 11, 5, 'none', T, 1) + l('M5 8H11', A, 1.8),
 'indent-more': l('M2.5 3H13.5M7.5 6.4H13.5M7.5 9.7H13.5M2.5 13H13.5') + l('M2.6 6.2 4.8 8 2.6 9.9', T, 1.6), 'indent-less': l('M2.5 3H13.5M7.5 6.4H13.5M7.5 9.7H13.5M2.5 13H13.5') + l('M4.8 6.2 2.6 8 4.8 9.9', T, 1.6),
 'line-right': l('M2.5 8H12.5M9 4.4 12.8 8 9 11.6', T, 2), 'line-left': l('M13.5 8H3.5M7 4.4 3.2 8 7 11.6', T, 2),
 'session-save': card + r(9, 9, 6, 6, T, W, .8) + r(10.6, 9.4, 2.8, 2, W), 'lock': r(3.2, 7, 9.6, 7, A, AD, 1) + l('M5.2 7V5A2.8 2.8 0 0 1 10.8 5V7', S, 1.6) + o(8, 10.4, 1.2, S),
 'workspace': r(1.8, 2.5, 12.4, 11, W, S, .8) + r(3.4, 4.2, 4, 7.6, L, T) + r(8.8, 4.2, 3.9, 3.2, '#FCE3BD', AD) + r(8.8, 8.8, 3.9, 3, L, T), 'close': l('M4.2 4.2 11.8 11.8M11.8 4.2 4.2 11.8', S, 1.8),
 'type-text': page(l('M5.4 7H10.6M5.4 9.3H10.6M5.4 11.6H8.6', S, 1.1)), 'type-folder': folder,
 'type-table': r(2, 3, 12, 10.5, W, T) + r(2, 3, 12, 3, L, T) + l('M6 3V13.5M10 3V13.5M2 9.7H14', T, 1), 'type-hex': page(l('M5.6 7V12M8 7H10.2V9.4H8V12H10.4', S, 1.1)),
 'type-picture': r(2, 3, 12, 10.5, L, T, .8) + o(5.4, 6.2, 1.3, A) + f('M2.6 12.8 6.4 8.8 8.4 10.8 10.8 7.6 13.4 12.8Z', G), 'type-webpage': o(8, 8, 6, L, T, 1.2) + l('M2.2 8H13.8M8 2.2C5 5 5 11 8 13.8M8 2.2C11 5 11 11 8 13.8', T, 1),
 'type-archive': r(2.5, 3, 11, 11, '#F7C46C', AD, .8) + l('M8 3.4V5M8 6.4V8', S, 1.6) + r(6.4, 8.6, 3.2, 3.2, W, S), 'type-registry': r(2, 8.6, 5, 5, L, T) + r(9, 8.6, 5, 5, A, AD) + r(5.5, 2.2, 5, 5, L, T),
 'type-version': page(l('M5.3 6.8 7 11.8 8.7 6.8', T, 1.4) + o(10.4, 11.4, .9, A)), 'type-media': page(l('M7 11V6.8L10.6 6V10.2', S, 1.2) + o(6, 11.2, 1.3, T) + o(9.6, 10.4, 1.3, T)),
 'merge': r(1.5, 2, 5, 5, L, T) + r(9.5, 2, 5, 5, '#FCE3BD', AD) + r(5.5, 10, 5, 4.4, W, S) + l('M4 7.4V8.6H12V7.4', S, 1.2), 'patch': page(l('M8 6V9.4M6.3 7.7H9.7', G) + l('M6.3 11.8H9.7', R)),
 'filters': f('M1.8 2.8H14.2L9.7 8.2V13.8L6.3 12V8.2Z', L, T, 1.3), 'columns': r(2, 3, 12, 10.5, W, T) + r(6, 3, 4, 10.5, A, AD), 'plugins': r(2.5, 6, 8, 8, L, T, .8) + o(6.5, 5, 1.9, L, T) + o(11.5, 10, 1.9, A, AD),
 'font': l('M2.4 13 6 3 9.6 13M3.7 9.6H8.3', S, 1.6) + l('M11 8.4C12.5 7.4 14 8 14 9.6V13M14 10.4C12 10.2 10.8 11 11 12 11.3 13.4 13.4 13.2 14 12', T, 1.2),
 'state-diff': badge(R, l('M5.4 6.6H10.6M5.4 9.4H10.6M9.4 4.6 6.6 11.4', W, 1.3)), 'state-same': badge(G, l('M5.3 6.6H10.7M5.3 9.4H10.7', W, 1.5)), 'state-left': badge(T, l('M10.8 8H5.4M7.6 5.6 5.2 8 7.6 10.4', W, 1.5)), 'state-right': badge(T, l('M5.2 8H10.6M8.4 5.6 10.8 8 8.4 10.4', W, 1.5)), 'state-minor': badge('#1F4FA8', l('M4.6 7C6 5.4 7 6 8 6.8S10 8 11.4 6.4M4.6 10C6 8.4 7 9 8 9.8S10 11 11.4 9.4', W, 1.2)), 'state-error': badge(A, l('M8 4.6V8.6', W, 1.8) + o(8, 11, 1, W)),
};
const dir = path.join(__dirname, 'icons'); fs.mkdirSync(dir, { recursive: true });
const title = n => n.replace(/-/g, ' ').replace(/^./, c => c.toUpperCase());
for (const n in I) fs.writeFileSync(path.join(dir, n + '.svg'), `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="16" height="16">\n  <title>${title(n)}</title>\n  ${I[n]}\n</svg>\n`);
// The toolbar uses the first icons, in this order (see ToolbarButtons.cpp)
const names = Object.keys(I); fs.writeFileSync(path.join(__dirname, 'icon-order.txt'), names.join('\n') + '\n');
// "node Artwork/icons.js <folder> dark" writes the strips for dark windows with lighter colors
const darkColors = { '#1B7F8C': '#55C7D4', '#3C4A57': '#C6D0D8', '#C62828': '#FF7B7B', '#2E7D32': '#74CF79', '#D9F0F1': '#1F4A50', '#9A5F0B': '#FFCB7D', '#1F4FA8': '#7FAEFF', '#9AA5AF': '#7C8891', '#FFFFFF': '#2B3136', '#F7C46C': '#C98F35' };
if (process.argv[3] === 'dark') for (const n in I) I[n] = I[n].replace(/#[0-9A-F]{6}/g, c => darkColors[c] || c);
if (process.argv[2]) for (const px of [16, 20, 24, 32, 48]) fs.writeFileSync(path.join(process.argv[2], `strip${px}.html`), `<!DOCTYPE html><style>*{margin:0;padding:0}html,body{background:transparent;overflow:hidden}div{display:flex}svg{display:block;flex:none}</style><div>${names.map(n => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="${px}" height="${px}">${I[n]}</svg>`).join('')}</div>`);
console.log(names.length + ' icons');
