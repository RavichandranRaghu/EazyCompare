// Eazy Compare icon source. Every icon is an original drawing on a 16 x 16 grid.
// "node Artwork/icons.js" writes Artwork/icons/*.svg. "node Artwork/render.js" also makes the pictures of the program.
// SPDX-License-Identifier: GPL-2.0-or-later
const fs = require('fs'), path = require('path');
// Teal, amber, slate, red, green, blue, gray and their light fills
const T = '#17808E', A = '#F4A236', S = '#52626F', R = '#D94848', G = '#3A9A57', B = '#3B70D2', M = '#A3B0BA', L = '#D3ECEF', AL = '#FFE0AC', W = '#FFFFFF';
const P = '#8296A3', F = '#FBC767', FB = '#E59E38'; // edge of a page, front and back of a folder
const l = (d, c = S, w = 1.25) => `<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" stroke-linecap="round" stroke-linejoin="round"/>`;
const f = (d, c, s, w = 1) => `<path d="${d}" fill="${c}"${s ? ` stroke="${s}" stroke-width="${w}" stroke-linejoin="round"` : ''}/>`;
const r = (x, y, w, h, c, s, rx = 1, sw = 1) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${rx}" fill="${c}"${s ? ` stroke="${s}" stroke-width="${sw}"` : ''}/>`;
const o = (x, y, q, c, s, w = 1) => `<circle cx="${x}" cy="${y}" r="${q}" fill="${c}"${s ? ` stroke="${s}" stroke-width="${w}"` : ''}/>`;
const page = (inner) => f('M4.8 1.5H9.3L12.9 5.1V13.2A1.3 1.3 0 0 1 11.6 14.5H4.8A1.3 1.3 0 0 1 3.5 13.2V2.8A1.3 1.3 0 0 1 4.8 1.5Z', W, P) + f('M9.3 1.5V4.2A.9 .9 0 0 0 10.2 5.1H12.9Z', L, P, .9) + inner;
const right = (c = A) => f('M2.4 6.7H8.1V4L13.4 8 8.1 12V9.3H2.4Z', c, c, 1.3), left = (c = A) => f('M13.6 6.7H7.9V4L2.6 8 7.9 12V9.3H13.6Z', c, c, 1.3);
const smallR = f('M2.2 4.5H6.8V2.4L11.2 5.5 6.8 8.6V6.5H2.2Z', A, A, 1.1), smallL = f('M13.8 4.5H9.2V2.4L4.8 5.5 9.2 8.6V6.5H13.8Z', A, A, 1.1);
const down = l('M8 2.2V9.6M4.8 6.6 8 9.8 11.2 6.6', T, 1.6), up = l('M8 13.8V6.4M4.8 9.4 8 6.2 11.2 9.4', T, 1.6);
const bar = y => r(2.5, y, 11, 1.9, A, '', .95);
const card = r(2.5, 5, 11, 8.5, L, T, 1.6) + l('M4.6 2.7H11.4', T) + l('M5.2 8H10.8M5.2 10.6H8.6', S, 1.1);
const folder = f('M1.5 4.3A1.3 1.3 0 0 1 2.8 3H5.8A1.2 1.2 0 0 1 6.7 3.4L7.8 4.6H13.2A1.3 1.3 0 0 1 14.5 5.9V12A1.3 1.3 0 0 1 13.2 13.3H2.8A1.3 1.3 0 0 1 1.5 12Z', FB) + r(1.5, 6.1, 13, 7.2, F, '', 1.3);
const disk = f('M3.6 2H11.2L14 4.8V12.4A1.6 1.6 0 0 1 12.4 14H3.6A1.6 1.6 0 0 1 2 12.4V3.6A1.6 1.6 0 0 1 3.6 2Z', T) + r(5, 2, 5, 3.6, L, '', .6) + r(4.4, 8.4, 7.2, 5.6, W, '', .9);
const lens = o(6.8, 6.8, 4.5, L, T, 1.3) + l('M10.2 10.2 13.7 13.7', T, 1.8);
const ribbon = c => f('M5.6 1.8H10.4A1.1 1.1 0 0 1 11.5 2.9V13.8L8 11.2 4.5 13.8V2.9A1.1 1.1 0 0 1 5.6 1.8Z', c, T);
const box = (...on) => [1.6, 6.3, 11].map((x, i) => on.includes(i) ? r(x - .5, 3, 4.4, 10, A, '', 1.3) : r(x, 3.5, 3.4, 9, W, P, 1)).join('');
const grid = (...on) => [[2, 2.5], [8.8, 2.5], [2, 8.9], [8.8, 8.9]].map(([x, y], i) => r(x, y, 5.2, 4.6, on.includes(i) ? A : W, on.includes(i) ? A : P, 1.1)).join('');
const windows = inner => r(1.8, 2.5, 12.4, 11, W, P, 1.6) + inner;
const badge = (c, inner) => o(8, 8, 6.3, c) + inner;
const funnel = f('M2.6 2.8H13.4L9.6 7.8V12.9L6.4 11.3V7.8Z', L, T, 1.25);
const smallFunnel = f('M1.8 2H9.6L6.9 5.6V9.2L4.5 8V5.6Z', L, T, 1.15);
const sync = l('M3 5.6H12.4M9.8 3 12.5 5.6 9.8 8.2', T, 1.5) + l('M13 10.8H3.6M6.2 8.4 3.5 10.8 6.2 13.4', A, 1.5);
const I = {
 'home': f('M3.6 7.2V12.4A1.1 1.1 0 0 0 4.7 13.5H11.3A1.1 1.1 0 0 0 12.4 12.4V7.2L8 3.2Z', L) + l('M3.6 8V12.4A1.1 1.1 0 0 0 4.7 13.5H11.3A1.1 1.1 0 0 0 12.4 12.4V8M1.8 7.7 8 2.4 14.2 7.7', T) + r(6.6, 9.4, 2.8, 4.1, A, '', .8),
 'sessions': r(4.7, 2.5, 8.8, 7.4, W, T, 1.6) + r(2.5, 5.3, 8.8, 8, L, T, 1.6) + l('M4.8 8.1H9M4.8 10.5H7.4', S, 1.1),
 'show-all': l('M8 2.8V13.2M3.5 5.4 12.5 10.6M12.5 5.4 3.5 10.6', S, 1.4),
 'diffs': l('M2.8 5.8H13.2M2.8 10.2H13.2', R, 1.5) + l('M10.3 2.6 5.7 13.4', R, 1.4),
 'same': l('M3 5.9H13M3 10.1H13', S, 1.5),
 'context': l('M3 3H13M3 13H13', M) + r(2, 5.8, 12, 4.4, R, '', 1.3),
 'minor': l('M2.6 6.4C4.2 3.9 6.2 4.4 8 5.7S11.8 7 13.4 4.7M2.6 11.3C4.2 8.8 6.2 9.3 8 10.6S11.8 11.9 13.4 9.6', B, 1.5),
 'rules': l('M1.8 3.9 3 5.1 5.2 2.7M1.8 8.6 3 9.8 5.2 7.4', G) + l('M7.8 4H14M7.8 8.2H9.4') + f('M8 9.8H14.4L12.2 12.4V14.6L10.2 13.6V12.4Z', T, T, .8),
 'format': page(l('M5.7 11.9 7.6 7 9.5 11.9M6.4 10.4H8.8', T, 1.15) + o(10.9, 11.4, .8, A)),
 'copy-right': right(), 'copy-left': left(),
 'next-section': down + bar(12), 'prev-section': up + bar(2.1),
 'swap': sync,
 'reload': l('M13 8A5 5 0 1 1 11.3 4.2M11.6 1.8V4.6H8.8', T, 1.5),
 'open': folder, 'save': disk, 'new': page(o(11.6, 11.8, 3, G) + l('M11.6 10.3V13.3M10.1 11.8H13.1', W, 1.1)),
 'undo': l('M3.2 6.3H9.7A3.5 3.5 0 0 1 9.7 13.3H6.6M6 3.4 3.1 6.3 6 9.2', T, 1.5),
 'redo': l('M12.8 6.3H6.3A3.5 3.5 0 0 0 6.3 13.3H9.4M10 3.4 12.9 6.3 10 9.2', T, 1.5),
 'select-diff': l('M3 3.6H13M3 12.4H13', M) + r(3, 6, 7, 4, '#FBD9D9', R) + l('M12.6 6V10', S, 1.2),
 'next-conflict': down + o(8, 13, 1.5, R), 'prev-conflict': up + o(8, 3, 1.5, R),
 'first-section': l('M4.8 9.6 8 6.4 11.2 9.6M4.8 13.4 8 10.2 11.2 13.4', T, 1.5) + bar(2.1),
 'current-section': bar(7.05) + l('M6 2.6 8 4.6 10 2.6M6 13.4 8 11.4 10 13.4', T, 1.4),
 'last-section': l('M4.8 2.6 8 5.8 11.2 2.6M4.8 6.4 8 9.6 11.2 6.4', T, 1.5) + bar(12),
 'copy-right-next': smallR + l('M10.4 9.8V14M8.4 12.1 10.4 14.1 12.4 12.1', T, 1.3), 'copy-left-next': smallL + l('M5.6 9.8V14M3.6 12.1 5.6 14.1 7.6 12.1', T, 1.3),
 'all-right': l('M3.4 3.6 7.6 8 3.4 12.4M8.4 3.6 12.6 8 8.4 12.4', A, 2), 'all-left': l('M12.6 3.6 8.4 8 12.6 12.4M7.6 3.6 3.4 8 7.6 12.4', A, 2),
 'auto-merge': l('M3.4 2.5C3.4 7 8 6.4 8 10.4M12.6 2.5C12.6 7 8 6.4 8 10.4', T, 1.4) + l('M8 9.8V13.4M5.7 11.3 8 13.6 10.3 11.3', A, 1.6),
 'first-file': page(l('M8.2 8V12.4M6.2 9.8 8.2 7.8 10.2 9.8M5.7 6.4H8', T, 1.15)), 'prev-file': page(l('M8.2 7V12.2M6 9.1 8.2 6.9 10.4 9.1', T)),
 'next-file': page(l('M8.2 6.6V11.8M6 9.7 8.2 11.9 10.4 9.7', T)), 'last-file': page(l('M8.2 6V10.4M6.2 8.6 8.2 10.6 10.2 8.6M5.7 12.4H10.7', T, 1.15)),
 'options': l('M2.5 4H13.5M2.5 8H13.5M2.5 12H13.5', M) + o(10.4, 4, 1.8, A) + o(5.4, 8, 1.8, T) + o(9.4, 12, 1.8, A),
 'recompare': l('M13.3 8A5.3 5.3 0 1 1 11.6 4.1M11.9 1.6V4.4H9.1', T, 1.4) + l('M6 7H10M6 9.3H10', S, 1.2),
 'choose-1': box(0), 'choose-2': box(1), 'choose-3': box(2),
 'cut': l('M4.9 2.4 9.9 10.4M11.1 2.4 6.1 10.4', S) + o(4.9, 11.9, 1.8, W, T, 1.25) + o(11.1, 11.9, 1.8, W, T, 1.25),
 'copy-text': r(2.5, 2.3, 7.4, 8.8, W, T, 1.4) + r(5.8, 4.9, 7.4, 8.8, L, T, 1.4) + l('M7.9 8.1H11M7.9 10.5H11', S, 1),
 'paste': r(2.9, 2.8, 10.2, 11.4, F, FB, 1.5) + r(5.1, 5.8, 5.8, 6.4, W, '', .8) + r(5.4, 1.6, 5.2, 2.6, S, '', 1) + l('M6.6 8H9.4M6.6 10H8.4', M, 1),
 'delete': l('M4 4 12 12M12 4 4 12', R, 1.7),
 'select-all': r(2.5, 2.5, 11, 11, L, T, 1.6) + l('M5.2 5.7H10.8M5.2 8H10.8M5.2 10.3H10.8', S, 1.1),
 'find': lens, 'replace': l('M2.4 8 4.6 2.6 6.8 8M3.2 6.2H6', S, 1.2) + l('M9.2 4.6H11.2A1.6 1.6 0 0 1 12.8 6.2V7.8M11.2 6.4 12.8 8 14.4 6.4', T, 1.2) + r(8.6, 10, 5.2, 3.8, A, '', 1.1),
 'goto': l('M2.8 3H8.6M2.8 6.3H5.6M2.8 9.7H5.6M2.8 13H8.6', M) + l('M7.8 8H13.4M11 5.5 13.5 8 11 10.5', T, 1.5),
 'bookmark': ribbon(T), 'next-bookmark': ribbon(L) + l('M8 4.2V8.4M6.3 6.8 8 8.5 9.7 6.8', T, 1.2), 'prev-bookmark': ribbon(L) + l('M8 8.6V4.4M6.3 6 8 4.3 9.7 6', T, 1.2), 'clear-bookmarks': ribbon(L) + l('M6.5 4.9 9.5 7.9M9.5 4.9 6.5 7.9', R, 1.3),
 'zoom-in': lens + l('M5 6.8H8.6M6.8 5V8.6', T, 1.2), 'zoom-out': lens + l('M5 6.8H8.6', T, 1.2),
 'print': r(4.4, 1.9, 7.2, 4.6, W, P, .9) + r(1.8, 5.2, 12.4, 6, T, '', 1.5) + r(4.4, 8.8, 7.2, 5.3, W, P, .9) + l('M6.3 10.8H9.7M6.3 12.4H8.5', M, .9) + o(12.3, 7.1, .6, W),
 'report': page(r(5.6, 9.6, 1.5, 2.9, T, '', .4) + r(7.6, 7.2, 1.5, 5.3, A, '', .4) + r(9.6, 8.6, 1.5, 3.9, R, '', .4)),
 'info': o(8, 8, 6.3, B) + l('M8 7.5V11.2', W, 1.5) + o(8, 4.9, .95, W), 'help': o(8, 8, 6.3, T) + l('M6 6.3A2 2 0 1 1 8.7 8.1C8.1 8.4 8 8.7 8 9.3', W, 1.4) + o(8, 11.6, .9, W),
 'exit': l('M7 2.7H4.3A1.3 1.3 0 0 0 3 4V12A1.3 1.3 0 0 0 4.3 13.3H7', S) + l('M6.8 8H13M10.6 5.6 13.1 8 10.6 10.4', R, 1.5),
 'explorer': windows(l('M1.8 5.2H14.2', P, 1)) + f('M4.4 7.5A.6 .6 0 0 1 5 6.9H6.6L7.6 7.9H11A.7 .7 0 0 1 11.7 8.6V10.9A.7 .7 0 0 1 11 11.6H5.1A.7 .7 0 0 1 4.4 10.9Z', A),
 'open-with': page(l('M5.7 9.8H10.4M8.4 7.6 10.6 9.8 8.4 12', A, 1.5)),
 'save-as': disk + f('M8.8 14.6 9.3 12.3 13.2 8.4 15 10.2 11.1 14.1Z', A, W, .8),
 'align': l('M2.5 4H6.2M2.5 8H5.2M2.5 12H6.2M9.8 4H13.5M10.8 8H13.5M9.8 12H13.5', S) + l('M7.2 8H8.8', A, 2), 'isolate': l('M3 3H13M3 13H13', M) + r(2.3, 5.5, 11.4, 5, L, T, 1.4) + l('M5.2 8H10.8', T),
 'indent-more': l('M3 3H13M8 6.3H13M8 9.7H13M3 13H13', S) + l('M3 6 5 8 3 10', T, 1.4), 'indent-less': l('M3 3H13M8 6.3H13M8 9.7H13M3 13H13', S) + l('M5 6 3 8 5 10', T, 1.4),
 'line-right': l('M2.8 8H13M9.4 4.4 13 8 9.4 11.6', T, 1.6), 'line-left': l('M13.2 8H3M6.6 4.4 3 8 6.6 11.6', T, 1.6),
 'session-save': card + r(9, 9, 6, 6, T, W, 1.2, .8) + r(10.7, 9.4, 2.6, 1.8, L, '', .3), 'lock': l('M5.3 7V5.1A2.7 2.7 0 0 1 10.7 5.1V7', S, 1.4) + r(3.3, 6.8, 9.4, 7.2, A, '', 1.7) + o(8, 10.2, 1.1, W) + l('M8 10.4V11.8', W, 1),
 'workspace': windows(r(3.8, 4.6, 3.6, 6.8, T, '', .8) + r(8.7, 4.6, 3.5, 2.9, A, '', .8) + r(8.7, 8.7, 3.5, 2.7, M, '', .8)), 'close': l('M4.4 4.4 11.6 11.6M11.6 4.4 4.4 11.6', S, 1.4),
 'type-text': page(l('M5.7 7.4H10.7M5.7 9.6H10.7M5.7 11.8H8.7', T, 1)), 'type-folder': folder,
 'type-table': r(2, 2.8, 12, 10.6, W, P, 1.5) + f('M2 5.9V4.3A1.5 1.5 0 0 1 3.5 2.8H12.5A1.5 1.5 0 0 1 14 4.3V5.9Z', T) + l('M6 6V13.2M10 6V13.2M2.3 9.6H13.7', P, .9), 'type-hex': page(o(7, 9.6, 1.5, 'none', T, 1.1) + l('M9.6 8.6 10.7 7.8V11.4', T, 1.1)),
 'type-picture': r(2, 2.8, 12, 10.6, L, P, 1.6) + o(5.6, 6.2, 1.3, A) + f('M2.6 12.2 6.1 8.6 8.3 10.7 10.8 7.7 13.4 10.8V11.9A1 1 0 0 1 12.4 12.9H3.4Z', G), 'type-webpage': o(8, 8, 6, L, T, 1.1) + l('M2.3 8H13.7M8 2.2C5 5 5 11 8 13.8M8 2.2C11 5 11 11 8 13.8', T, 1),
 'type-archive': r(2.4, 2.6, 11.2, 11, F, '', 1.7) + l('M8 3V4.2M8 5.6V6.8', S, 1.3) + r(6.6, 8, 2.8, 3.2, W, S, 1), 'type-registry': r(2, 8.8, 5, 5, T, '', 1.2) + r(9, 8.8, 5, 5, A, '', 1.2) + r(5.5, 2.4, 5, 5, M, '', 1.2),
 'type-version': page(l('M5.7 7.4 7.3 11.8 8.9 7.4', T, 1.2) + o(10.8, 11.5, .8, A)), 'type-media': page(l('M7.4 11.2V7.6L10.7 6.9V10.4', T, 1.1) + o(6.4, 11.3, 1.1, T) + o(9.7, 10.6, 1.1, T)),
 'merge': r(1.8, 2.2, 4.8, 4.6, T, '', 1.2) + r(9.4, 2.2, 4.8, 4.6, A, '', 1.2) + l('M4.2 7V8.2A.8 .8 0 0 0 5 9H11A.8 .8 0 0 0 11.8 8.2V7M8 9V10', P, 1.1) + r(5.6, 10, 4.8, 4.2, S, '', 1.2), 'patch': page(l('M8.2 6.6V9.6M6.7 8.1H9.7', G, 1.2) + l('M6.7 11.9H9.7', R, 1.2)),
 'filters': funnel, 'columns': r(2, 2.8, 12, 10.6, W, P, 1.6) + r(6, 2.8, 4, 10.6, A, '', .3), 'plugins': f('M3.6 5.2H5.6A1.9 1.9 0 1 1 9 5.2H11A1 1 0 0 1 12 6.2V8A1.9 1.9 0 1 1 12 11.4V13.2A1 1 0 0 1 11 14.2H3.6A1 1 0 0 1 2.6 13.2V6.2A1 1 0 0 1 3.6 5.2Z', T),
 'font': l('M2.4 12.8 5.8 3.4 9.2 12.8M3.7 9.5H7.9', S, 1.4) + l('M11 8.4C12.4 7.4 13.8 8 13.8 9.5V12.8M13.8 10.4C12 10.2 10.8 10.9 10.9 11.8 11.1 13.2 13.2 13 13.8 11.8', T, 1.15),
 'state-diff': badge(R, l('M5.4 6.6H10.6M5.4 9.4H10.6M9.4 4.6 6.6 11.4', W, 1.2)), 'state-same': badge(G, l('M5.2 8.2 7.2 10.2 10.9 6', W, 1.5)), 'state-left': badge(T, l('M10.8 8H5.4M7.6 5.6 5.2 8 7.6 10.4', W, 1.4)), 'state-right': badge(T, l('M5.2 8H10.6M8.4 5.6 10.8 8 8.4 10.4', W, 1.4)), 'state-minor': badge(B, l('M4.6 7C6 5.4 7 6 8 6.8S10 8 11.4 6.4M4.6 10C6 8.4 7 9 8 9.8S10 11 11.4 9.4', W, 1.1)), 'state-error': badge(A, l('M8 4.7V8.6', W, 1.6) + o(8, 11.1, .95, W)),
 'cascade': r(2, 2.4, 8, 6.4, W, P, 1.3) + r(4, 5, 8, 6.4, W, P, 1.3) + r(6, 7.6, 8, 6.2, L, T, 1.3), 'tile-horizontal': r(2, 2.4, 12, 4.8, L, T, 1.3) + r(2, 8.8, 12, 4.8, W, P, 1.3), 'tile-vertical': r(2, 2.6, 5.2, 10.8, L, T, 1.3) + r(8.8, 2.6, 5.2, 10.8, W, P, 1.3),
 'next-pane': windows(l('M8 2.8V4.6M8 11.4V13.2', P, 1) + l('M4.2 8H11.6M9.6 5.9 11.7 8 9.6 10.1', T, 1.4)), 'choose-both': box(0, 2), 'choose-all': box(0, 1, 2),
 'compare-left': grid(0, 2), 'compare-right': grid(1, 3), 'compare-down': grid(0, 3), 'compare-up': grid(1, 2),
 'move-right': f('M7 6.7H9V4L14 8 9 12V9.3H7Z', A, A, 1.2) + l('M4.6 6.6V9.4M2.2 6.6V9.4', A, 1.5), 'move-left': f('M9 6.7H7V4L2 8 7 12V9.3H9Z', A, A, 1.2) + l('M11.4 6.6V9.4M13.8 6.6V9.4', A, 1.5),
 'collapsed': l('M6.2 4.4 9.8 8 6.2 11.6', P, 1.3), 'expanded': l('M4.4 6.2 8 9.8 11.6 6.2', P, 1.3), 'folder-up': l('M12.6 13V8.6A2 2 0 0 0 10.6 6.6H4M6.9 3.4 3.7 6.6 6.9 9.8', T, 1.5),
 'file-filter': smallFunnel + r(8.6, 7.2, 5.6, 6.8, W, P, 1.1) + l('M10.2 9.6H12.6M10.2 11.6H12.6', T, 1), 'line-filter': smallFunnel + l('M9.6 8.2H14M2.4 11H14M2.4 13.6H10', S, 1.2), 'text-filter': smallFunnel + l('M8 13.6 10 8.6 12 13.6M8.8 12H11.2', S, 1.1) + o(13.8, 13.2, .8, A),
 'update': l('M8 2.4V9.2M5 6.4 8 9.4 11 6.4', T, 1.5) + l('M2.8 10.6V12.2A1.4 1.4 0 0 0 4.2 13.6H11.8A1.4 1.4 0 0 0 13.2 12.2V10.6', S), 'folder-sync': folder + l('M4.4 8.4H10.6M9.2 7 10.7 8.4 9.2 9.8', W, 1.1) + l('M11.4 11.2H5.4M6.8 9.9 5.3 11.2 6.8 12.6', T, 1.1),
};
// Lighter colors for dark windows
const darkColors = { [T]: '#4FC3D1', [S]: '#BCC8D0', [R]: '#FF7F7F', [G]: '#6FCB88', [B]: '#7FAEFF', [L]: '#214B52', [M]: '#7C8993', [W]: '#2B3136', [P]: '#8D9DA8', [AL]: '#5B4522', '#FBD9D9': '#5A2E30' };
const svg = (name, dark, size) => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="${size}" height="${size}">${dark ? I[name].replace(/#[0-9A-F]{6}/g, c => darkColors[c] || c) : I[name]}</svg>`;
module.exports = { names: Object.keys(I), svg, l, f, r, o, colors: { T, A, S, R, W, P, L } };
if (require.main === module) {
	const dir = path.join(__dirname, 'icons');
	fs.mkdirSync(dir, { recursive: true });
	const title = n => n.replace(/-/g, ' ').replace(/^./, c => c.toUpperCase());
	for (const n in I) fs.writeFileSync(path.join(dir, n + '.svg'), `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="16" height="16">\n  <title>${title(n)}</title>\n  ${I[n]}\n</svg>\n`);
	// EazyIcons.h uses this order
	fs.writeFileSync(path.join(__dirname, 'icon-order.txt'), Object.keys(I).join('\n') + '\n');
	console.log(Object.keys(I).length + ' icons');
}
