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

// Point the links at the files of the newest version. Without an answer they still open the page of the newest version.
async function findDownloads() {
	const answer = await fetch('https://api.github.com/repos/RavichandranRaghu/EazyCompare/releases/latest');
	if (!answer.ok) return;
	const release = await answer.json();
	const find = end => release.assets.find(asset => asset.name.endsWith(end));
	for (const link of document.querySelectorAll('[data-file]')) {
		const file = find(link.dataset.file);
		if (file) link.href = file.browser_download_url;
	}
	let kind = 'x64';
	const data = await navigator.userAgentData?.getHighEntropyValues?.(['architecture']).catch(() => null);
	if (data?.architecture === 'arm') kind = 'arm64';
	const file = find(kind + '-Setup.exe');
	const isWindows = /Windows/.test(navigator.userAgent);
	if (!file) return;
	if (isWindows) document.getElementById('download').href = file.browser_download_url;
	const version = release.tag_name.replace(/^eazy-v/, '');
	document.getElementById('version').textContent =
		`Version ${version}, ${Math.round(file.size / 1048576)} MB, for Windows 10 and 11. No administrator rights needed.`;
}
findDownloads().catch(() => {});
