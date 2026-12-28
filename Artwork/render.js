// Makes the pictures of the program in Src/res from the drawings in icons.js and app-icon.js.
// Use: node Artwork/render.js [path of Chrome or Edge]
// SPDX-License-Identifier: GPL-2.0-or-later
const fs = require('fs'), os = require('os'), path = require('path'), { execFileSync } = require('child_process');
const { names, svg, l, r, o, colors: { T, A, R, W, P } } = require('./icons.js');
const appIcon = require('./app-icon.js');
execFileSync(process.execPath, [path.join(__dirname, 'icons.js')], { stdio: 'inherit' });
const browser = process.argv[2] || [process.env.ProgramFiles + '/Google/Chrome/Application/chrome.exe', process.env['ProgramFiles(x86)'] + '/Microsoft/Edge/Application/msedge.exe'].find(p => fs.existsSync(p));
const res = path.join(__dirname, '../Src/res');

// The marks beside the lines of a text: current line, 2 stops, bookmarks with and without a number, wrapped line
const digit = n => o(8, 8, 6.6, T) + `<text x="8" y="11.6" font-family="Segoe UI" font-size="10" font-weight="600" text-anchor="middle" fill="${W}">${n}</text>`;
const marks = [l('M2.8 8H13M9.2 4.2 13 8 9.2 11.8', A, 2), o(8, 8, 6.6, R) + l('M5 8H11', W, 1.8), ...['1', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', ''].map(digit), o(8, 8, 5.9, W, R, 1.4) + l('M5 8H11', R, 1.6), l('M4 3V7.4A2 2 0 0 0 6 9.4H12.4M9.8 6.8 12.4 9.4 9.8 12', P, 1.6)];

const jobs = [];
for (const dark of [false, true]) for (const size of [16, 20, 24, 32, 48]) jobs.push({ file: `EazyIcons${dark ? 'Dark' : ''}${size}.png`, size, svgs: names.map(n => svg(n, dark, size)) });
jobs.push({ file: 'mg_icons.png', size: 48, svgs: marks.map(m => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="48" height="48">${m}</svg>`) });
const icons = { MergeDoc: 'type-text', MergeDir: 'type-folder', MergeProject: 'workspace', rotate2: 'reload' };
for (const [file, name] of Object.entries(icons)) for (const size of [16, 20, 24, 32, 48, 256]) jobs.push({ file, size, ico: true, svgs: [svg(name, false, size)] });
// The program icon has small sizes without compression, for programs that cannot read PNG in an icon
for (const size of [16, 20, 24, 32, 40, 48, 64, 80, 96, 128, 256]) jobs.push({ file: 'Merge', size, ico: true, raw: size <= 48, svgs: [appIcon(size)] });
jobs.push({ file: 'LogoImages/EazyCompareLogo.png', size: 150, svgs: [appIcon(150)] }, { file: 'LogoImages/EazyCompareLogoSmall.png', size: 70, svgs: [appIcon(70)] });

// The browser draws each strip and writes it into the page as text
const html = `<!DOCTYPE html><body><script>const jobs=${JSON.stringify(jobs.map(j => [j.size, j.svgs, !!j.raw]))};(async()=>{const out=[];for(const [size,svgs,raw] of jobs){const c=document.createElement('canvas');c.width=size*svgs.length;c.height=size;const g=c.getContext('2d');for(let i=0;i<svgs.length;i++){const m=new Image();m.src='data:image/svg+xml,'+encodeURIComponent(svgs[i]);await m.decode();g.drawImage(m,i*size,0,size,size)}out.push(raw?btoa(String.fromCharCode(...g.getImageData(0,0,size,size).data)):c.toDataURL('image/png').split(',')[1])}document.body.textContent='['+out.join(' ')+']'})()</script></body>`;
const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'icons-'));
const pageFile = path.join(temp, 'page.html');
fs.writeFileSync(pageFile, html);
const dom = execFileSync(browser, ['--headless=new', '--disable-gpu', '--force-device-scale-factor=1', '--virtual-time-budget=60000', `--user-data-dir=${path.join(temp, 'profile')}`, '--dump-dom', 'file:///' + pageFile.replace(/\\/g, '/')], { maxBuffer: 1 << 28, stdio: ['ignore', 'pipe', 'ignore'] }).toString();
const found = dom.match(/<body>\[([A-Za-z0-9+/= ]+)\]/);
if (!found) throw new Error('The browser did not draw the icons');
const pngs = found[1].split(' ').map(t => Buffer.from(t, 'base64'));
if (pngs.length !== jobs.length) throw new Error('Pictures are missing');
// The picture of an icon without compression: from the lowest row up, blue first, then an empty mask
const toBitmap = (rgba, size) => {
	const head = Buffer.alloc(40), pixels = Buffer.alloc(size * size * 4), mask = Buffer.alloc(Math.ceil(size / 32) * 4 * size);
	head.writeUInt32LE(40, 0); head.writeInt32LE(size, 4); head.writeInt32LE(size * 2, 8); head.writeUInt16LE(1, 12); head.writeUInt16LE(32, 14); head.writeUInt32LE(pixels.length + mask.length, 20);
	for (let y = 0; y < size; y++) for (let x = 0; x < size; x++) {
		const from = (y * size + x) * 4, to = ((size - 1 - y) * size + x) * 4;
		pixels[to] = rgba[from + 2]; pixels[to + 1] = rgba[from + 1]; pixels[to + 2] = rgba[from]; pixels[to + 3] = rgba[from + 3];
	}
	return Buffer.concat([head, pixels, mask]);
};
const frames = {};jobs.forEach((job, i) => job.ico ? (frames[job.file] ??= []).push([job.size, job.raw ? toBitmap(pngs[i], job.size) : pngs[i]]) : fs.writeFileSync(path.join(res, job.file), pngs[i]));
for (const [file, list] of Object.entries(frames)) {
	const head = Buffer.alloc(6 + 16 * list.length);
	head.writeUInt16LE(1, 2); head.writeUInt16LE(list.length, 4);
	let offset = head.length;
	list.forEach(([size, png], i) => {
		const p = 6 + 16 * i;
		head[p] = head[p + 1] = size & 255; head.writeUInt16LE(1, p + 4); head.writeUInt16LE(32, p + 6);
		head.writeUInt32LE(png.length, p + 8); head.writeUInt32LE(offset, p + 12);
		offset += png.length;
	});
	fs.writeFileSync(path.join(res, file + '.ico'), Buffer.concat([head, ...list.map(e => e[1])]));
}
fs.rmSync(temp, { recursive: true, force: true, maxRetries: 5, retryDelay: 200 });
console.log(`Made ${jobs.filter(j => !j.ico).length + Object.keys(frames).length} files in Src/res`);
