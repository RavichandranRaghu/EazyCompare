// Website of Eazy Compare. SPDX-License-Identifier: GPL-2.0-or-later

// Light and dark theme picture: the slider moves the line between them
const themes = document.getElementById('themes');
const slider = themes.querySelector('input');
const move = () => {
	const at = slider.value / 100 * themes.clientWidth;
	themes.style.setProperty('--at', at + 'px');
	themes.style.setProperty('--part', 1);
};
slider.addEventListener('input', move);
addEventListener('resize', move);
move();

const calm = matchMedia('(prefers-reduced-motion: reduce)');

// Slide once from the light to the dark theme, so that people see that the picture moves
function showSlider(entries, observer) {
	if (!entries[0].isIntersecting) return;
	observer.disconnect();
	const end = Number(slider.value), start = performance.now() + 500, time = 1500;
	let stopped = false;
	for (const event of ['pointerdown', 'keydown', 'input']) slider.addEventListener(event, () => { stopped = true; }, { once: true });
	const step = now => {
		if (stopped) return;
		const part = Math.min(Math.max((now - start) / time, 0), 1);
		slider.value = 96 + (end - 96) * (1 - (1 - part) ** 3);
		move();
		if (part < 1) requestAnimationFrame(step);
	};
	requestAnimationFrame(step);
}
if (!calm.matches) new IntersectionObserver(showSlider, { threshold: .25 }).observe(themes);

// Live demo. A side that does not have the line is null; the text between * is the changed part.
const lines = [
	['[shop]', '[shop]'],
	['name=Leaf Tea', 'name=Leaf Tea'],
	['tax=*5*', 'tax=*12*'],
	['currency=INR', 'currency=INR'],
	['*delivery=free*', null],
	['theme=*light*', 'theme=*dark*'],
	['language=en', 'language=en'],
];
const rows = document.getElementById('demo-rows');
const demo = rows.parentElement;
const plain = text => text.replaceAll('*', '');
const arrow = '<svg viewBox="0 0 20 20" fill="currentColor" aria-hidden="true"><path d="M3 8h7V4.500a.6.6 0 0 1 1-.45l6 5.500a.6.6 0 0 1 0 .9l-6 5.500a.6.6 0 0 1-1-.45V12H3a.8.8 0 0 1-.8-.8V8.800A.8.8 0 0 1 3 8Z"/></svg>';

function fill(cell, text) {
	cell.classList.toggle('none', text === null);
	cell.replaceChildren(...(text ?? '').split('*').map((part, i) => {
		if (i % 2 === 0) return part;
		const mark = document.createElement('mark');
		mark.textContent = part;
		return mark;
	}));
}

function count() {
	const left = rows.querySelectorAll('.differs').length;
	document.getElementById('demo-status').textContent =
		left === 0 ? 'Both sides are the same.' : left === 1 ? '1 difference left' : left + ' differences';
	demo.classList.toggle('done', left === 0);
}

async function copy(row, texts, from) {
	if (row.busy) return;
	row.busy = true;
	for (const other of rows.children) other.classList.add('touched');
	const cells = row.querySelectorAll('.cell');
	const text = texts[from];
	if (!calm.matches) {
		if (text === null) {
			await cells[1 - from].animate({ opacity: [1, 0] }, 250).finished;
		} else {
			// A copy of the text flies to the other side
			const start = cells[from].getBoundingClientRect(), end = cells[1 - from].getBoundingClientRect();
			const flying = cells[from].cloneNode(true);
			flying.setAttribute('aria-hidden', 'true');
			Object.assign(flying.style, { position: 'absolute', left: cells[from].offsetLeft + 'px', top: cells[from].offsetTop + 'px', width: start.width + 'px', height: start.height + 'px' });
			row.append(flying);
			await flying.animate({ transform: ['none', `translateX(${end.left - start.left}px)`] }, { duration: 420, easing: 'cubic-bezier(.3, .7, .2, 1)' }).finished;
			flying.remove();
		}
	}
	// The next button gets the focus, because this row loses its arrows
	const hadFocus = row.contains(document.activeElement);
	if (text === null) {
		if (!calm.matches) await row.animate({ height: [row.offsetHeight + 'px', 0] }, { duration: 200, easing: 'ease-out' }).finished;
		row.remove();
	} else {
		fill(cells[1 - from], text);
		row.classList.remove('differs');
		row.querySelector('.copy').replaceChildren();
	}
	count();
	if (hadFocus) (rows.querySelector('button') ?? document.getElementById('demo-again')).focus({ preventScroll: true });
}

function startDemo() {
	rows.replaceChildren(...lines.map((texts, i) => {
		const row = document.createElement('div');
		row.className = 'row';
		row.innerHTML = '<div class="cell"></div><div class="copy"></div><div class="cell"></div>';
		row.querySelectorAll('.cell').forEach((cell, side) => fill(cell, texts[side]));
		if (texts[0] !== texts[1]) {
			row.classList.add('differs');
			for (const from of [0, 1]) {
				const button = document.createElement('button');
				button.type = 'button';
				button.className = from === 0 ? 'right' : 'left';
				button.innerHTML = from === 0 ? arrow : arrow.replace('<path', '<path transform="matrix(-1 0 0 1 20 0)"');
				const side = from === 0 ? 'right' : 'left';
				const text = texts[from] === null ? `Remove "${plain(texts[1 - from])}" from the ${side} side` : `Copy "${plain(texts[from])}" to the ${side} side`;
				button.setAttribute('aria-label', text);
				button.title = text;
				button.addEventListener('click', () => copy(row, texts, from));
				row.querySelector('.copy').append(button);
			}
		}
		return row;
	}));
	rows.querySelector('button').classList.add('hint-arrow');
	count();
}
document.getElementById('demo-again').addEventListener('click', startDemo);
startDemo();
document.getElementById('try').hidden = false;

// The installer that fits this PC. Without an answer it is the one for most PCs.
async function findInstaller(release) {
	const data = await navigator.userAgentData?.getHighEntropyValues?.(['architecture']).catch(() => null);
	const end = (data?.architecture === 'arm' ? 'arm64' : 'x64') + '-Setup.exe';
	return release.assets.find(asset => asset.name.endsWith(end));
}
const isWindows = /Windows/.test(navigator.userAgent);

// Point the links at the files of the newest version. Without an answer they still open the page of the newest version.
async function findDownloads() {
	const answer = await fetch('https://api.github.com/repos/storiesopen/EazyCompare/releases/latest');
	if (!answer.ok) return;
	const release = await answer.json();
	const find = end => release.assets.find(asset => asset.name.endsWith(end));
	for (const link of document.querySelectorAll('[data-file]')) {
		const file = find(link.dataset.file);
		if (file) link.href = file.browser_download_url;
	}
	const file = await findInstaller(release);
	if (!file) return;
	if (isWindows) document.getElementById('download').href = file.browser_download_url;
	const version = release.tag_name.replace(/^eazy-v/, '');
	document.getElementById('version').textContent =
		`Version ${version}, ${Math.round(file.size / 1048576)} MB, for Windows 10 and 11. No administrator rights needed.`;
}
findDownloads().catch(() => {});

// Offer a beta only while it is newer than the newest finished version
async function findBeta() {
	const answer = await fetch('https://api.github.com/repos/storiesopen/EazyCompare/releases?per_page=30');
	if (!answer.ok) return;
	const numbers = release => {
		const parts = /^eazy-v(\d+)\.(\d+)\.(\d+)(?:-beta\.(\d+))?$/.exec(release.tag_name);
		return parts && [+parts[1], +parts[2], +parts[3], parts[4] ? +parts[4] : Infinity];
	};
	const isNewer = (a, b) => { const i = a.findIndex((part, index) => part !== b[index]); return i >= 0 && a[i] > b[i]; };
	let newest = null;
	for (const release of await answer.json()) {
		const version = numbers(release);
		if (version && (!newest || isNewer(version, newest.version))) newest = { version, release };
	}
	if (!newest || newest.version[3] === Infinity) return;
	const file = await findInstaller(newest.release);
	document.getElementById('beta-page').href = newest.release.html_url;
	document.getElementById('beta-download').href = isWindows && file ? file.browser_download_url : newest.release.html_url;
	for (const text of document.querySelectorAll('[data-beta-version]')) text.textContent = newest.release.tag_name.replace(/^eazy-v/, '');
	for (const part of document.querySelectorAll('[data-beta]')) part.hidden = false;
}
findBeta().catch(() => {});
