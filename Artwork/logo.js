// Eazy Compare logo: two leaves that meet, like two versions of one file.
// Run "node Artwork/logo.js" to write Artwork/logo.svg. "node Artwork/logo.js <folder>" also writes one SVG
// for each icon size.
// Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
// SPDX-License-Identifier: GPL-2.0-or-later
const fs = require('fs'), path = require('path');
const LEFT = 'M32 61C7 55-1 30 5 4C29 9 43 33 32 61Z', RIGHT = 'M32 61C57 55 65 30 59 4C35 9 21 33 32 61Z';

const gradient = (id, from, to) =>
	`<linearGradient id="${id}" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="${from}"/><stop offset="1" stop-color="${to}"/></linearGradient>`;

// "id" keeps the names unique when several logos are on one page
function logo(size, id = '') {
	return `<svg xmlns="http://www.w3.org/2000/svg" width="${size}" height="${size}" viewBox="0 0 64 64"><defs>` +
		gradient('teal' + id, '#1FA7A8', '#0E6F7C') + gradient('orange' + id, '#FFB84D', '#F08A24') +
		`<clipPath id="left${id}"><path d="${LEFT}"/></clipPath></defs>` +
		`<path d="${LEFT}" fill="url(#teal${id})"/><path d="${RIGHT}" fill="url(#orange${id})"/>` +
		`<path d="${RIGHT}" fill="#0B5660" clip-path="url(#left${id})"/></svg>\n`;
}

fs.writeFileSync(path.join(__dirname, 'logo.svg'), logo(256));
if (process.argv[2])
	for (const size of [16, 20, 24, 32, 40, 48, 64, 70, 80, 96, 128, 150, 256])
		fs.writeFileSync(path.join(process.argv[2], `logo-${size}.svg`), logo(size, size));
